// LinearBoxTool.cpp
#include "LinearBoxTool.h"
#include "View.h"
#include "CommandSystem.hpp"
#include "CreateBoxCommand.hpp"
#include "Params.hpp"
#include "MyCADApplication.hpp"

#include <memory>
#include <algorithm>
#include <cmath>
#include <QString>
#include <QCursor>
#include <QMessageBox>
#include <QDebug>

#include <Standard_Failure.hxx>      // 捕获 OCCT 异常
#include <Standard_DomainError.hxx>  // 可选：更具体的域错误类型

#include <BRepPrimAPI_MakeBox.hxx>
#include <GeomAPI_ProjectPointOnSurf.hxx>
#include <Geom_Plane.hxx>
#include <TopoDS_Shape.hxx>
#include <AIS_Shape.hxx>
#include <Quantity_Color.hxx>
#include <Prs3d_ShadingAspect.hxx>
#include <QKeyEvent>
#include <QMouseEvent>

LinearBoxTool::LinearBoxTool(View* view, CommandSystem* cmdSystem, QObject* parent)
    : QObject(parent),
      m_view(view),
      m_cmdSystem(cmdSystem),
      m_state(State::Inactive),
      m_previewShape(nullptr)
{
}

LinearBoxTool::~LinearBoxTool()
{
    clearPreview();
}

void LinearBoxTool::activate()
{
    if (!m_view) return;
    m_state = State::WaitingPoint1;
    emit statusMessage("Click first point to start box");
    m_view->setFocus();
}

void LinearBoxTool::deactivate()
{
    cancelTool();
    m_state = State::Inactive;
}

void LinearBoxTool::onMousePressed(QMouseEvent* event)
{
    if (!event || !m_view) return;
    if (event->button() != Qt::LeftButton) return;

    if (m_state == State::Inactive) {
        return;
    }

    gp_Pnt picked = pickPoint(event->pos());

    if (m_state == State::WaitingPoint1) {
        m_point1 = picked;
        m_state = State::WaitingPoint2;
        emit statusMessage("First point set. Move mouse and click to set second point. Press Enter to finish or Esc to cancel.");
    }
    else if (m_state == State::WaitingPoint2) {
        m_point2 = picked;
        createFinalBox(m_point1, m_point2);
        clearPreview();
        finish();
    }
}

void LinearBoxTool::onMouseMove(QMouseEvent* event)
{
    if (!event || !m_view) return;
    if (m_state != State::WaitingPoint2) return;

    gp_Pnt curr = pickPoint(event->pos());
    updatePreview(m_point1, curr);
}

void LinearBoxTool::onKeyPressed(QKeyEvent* event)
{
    if (!event) return;
    if (event->key() == Qt::Key_Escape) {
        cancelTool();
        return;
    }
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        if (m_state == State::WaitingPoint2) {
            QPoint cursorPos = m_view->mapFromGlobal(QCursor::pos());
            m_point2 = pickPoint(cursorPos);
            createFinalBox(m_point1, m_point2);
            clearPreview();
            finish();
        } else {
            emit statusMessage("No second point set.");
        }
    }
}

gp_Pnt LinearBoxTool::pickPoint(const QPoint& screenPos)
{
    if (!m_view) return gp_Pnt();

    double dpr = static_cast<double>(m_view->devicePixelRatio());
    int sx = static_cast<int>(dpr * screenPos.x());
    int sy = static_cast<int>(dpr * screenPos.y());

    double x = 0.0, y = 0.0, z = 0.0;
    // Convert 可能不会抛异常，但结果可能非法，检查后再用
    m_view->getView()->Convert(sx, sy, x, y, z);
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) {
        qWarning() << "pickPoint: Convert produced non-finite coordinates";
        return gp_Pnt();
    }
    gp_Pnt worldPnt(x, y, z);

    double xEye = 0.0, yEye = 0.0, zEye = 0.0;
    double xAt = 0.0, yAt = 0.0, zAt = 0.0;
    m_view->getView()->Eye(xEye, yEye, zEye);
    m_view->getView()->At(xAt, yAt, zAt);
    gp_Pnt eyePoint(xEye, yEye, zEye);
    gp_Pnt atPoint(xAt, yAt, zAt);

    // 保护：当 Eye 与 At 重合或非常接近时，不直接用零向量构造 gp_Dir
    gp_Vec vecEA(eyePoint, atPoint);
    gp_Dir eyeDir;
    const double kEps = 1e-9;
    if (vecEA.Magnitude() < kEps || !std::isfinite(vecEA.Magnitude())) {
        qWarning() << "pickPoint: Eye and At are coincident or invalid, using fallback direction";
        // 采用稳定的后备方向（视需要可调整为其它方向或从视图获取）
        eyeDir = gp_Dir(0.0, 0.0, 1.0);
    } else {
        eyeDir = gp_Dir(vecEA);
    }

    try {
        gp_Pln plnAt(atPoint, eyeDir);
        Handle(Geom_Plane) geoPlane = new Geom_Plane(plnAt);

        GeomAPI_ProjectPointOnSurf project(worldPnt, geoPlane);
        gp_Pnt nearest = project.NearestPoint();
        if (!std::isfinite(nearest.X()) || !std::isfinite(nearest.Y()) || !std::isfinite(nearest.Z())) {
            qWarning() << "pickPoint: project produced non-finite nearest point";
            return worldPnt;
        }
        return nearest;
    }
    catch (const Standard_Failure& ex) {
        QString msg = QString::fromLocal8Bit(ex.GetMessageString());
        qWarning() << "pickPoint: OCCT exception during projection:" << msg;
        // 出错时退回原始 world 点，避免抛出未捕获异常
        return worldPnt;
    }
    catch (const std::exception& ex) {
        qWarning() << "pickPoint: std::exception during projection:" << ex.what();
        return worldPnt;
    }
}

void LinearBoxTool::updatePreview(const gp_Pnt& p1, const gp_Pnt& p2)
{
    if (!m_view) return;

    if (!m_previewShape.IsNull()) {
        m_view->getContext()->Remove(m_previewShape, Standard_False);
        m_previewShape.Nullify();
    }

    double minX = std::min(p1.X(), p2.X());
    double minY = std::min(p1.Y(), p2.Y());
    double minZ = std::min(p1.Z(), p2.Z());
    double dx = std::abs(p2.X() - p1.X());
    double dy = std::abs(p2.Y() - p1.Y());
    double dz = std::abs(p2.Z() - p1.Z());

    // 防护：确保数值有限
    if (!std::isfinite(dx) || !std::isfinite(dy) || !std::isfinite(dz)) {
        qWarning() << "updatePreview: non-finite dimension";
        return;
    }

    if (dx < 1e-6 && dy < 1e-6 && dz < 1e-6) {
        m_view->getContext()->UpdateCurrentViewer();
        return;
    }

    // 保护性尝试创建盒子，捕获 OCCT 异常以避免崩溃
    TopoDS_Shape box;
    try {
        // 再次确保尺寸不是负的（理论上不可能，因为使用 abs），并且大于微小阈值
        const double minSize = 1e-12;
        if (dx <= minSize || dy <= minSize || dz <= minSize) {
            qWarning() << "updatePreview: dimension too small after checks, skip preview";
            m_view->getContext()->UpdateCurrentViewer();
            return;
        }

        BRepPrimAPI_MakeBox maker(gp_Pnt(minX, minY, minZ), dx, dy, dz);
        box = maker.Shape();
    }
    catch (const Standard_Failure& ex) {
        QString msg = QString::fromLocal8Bit(ex.GetMessageString());
        qWarning() << "updatePreview: BRepPrimAPI_MakeBox failed:" << msg;
        return;
    }
    catch (...) {
        qWarning() << "updatePreview: unknown exception during MakeBox";
        return;
    }

    m_previewShape = new AIS_Shape(box);
    m_previewShape->SetColor(Quantity_Color(Quantity_NOC_CORNFLOWERBLUE));
    m_previewShape->SetTransparency(0.6);

    m_view->getContext()->Display(m_previewShape, Standard_False);
    m_view->getContext()->UpdateCurrentViewer();
}

void LinearBoxTool::createFinalBox(const gp_Pnt& p1, const gp_Pnt& p2)
{
    auto doc = MyCADApplication::instance().activeDocument();
    if (doc.IsNull()) {
        emit statusMessage("No active document. Cannot create box. Please create or open a document first.");
        if (m_view)
            QMessageBox::warning(m_view, "No Document", "No active OCAF document. Create or open a document before finalizing the box.");
        return;
    }

    double minX = std::min(p1.X(), p2.X());
    double minY = std::min(p1.Y(), p2.Y());
    double minZ = std::min(p1.Z(), p2.Z());
    double dx = std::abs(p2.X() - p1.X());
    double dy = std::abs(p2.Y() - p1.Y());
    double dz = std::abs(p2.Z() - p1.Z());

    // 校验数值有效性与最小尺寸
    if (!std::isfinite(dx) || !std::isfinite(dy) || !std::isfinite(dz)) {
        emit statusMessage("Invalid numeric values for box dimensions.");
        if (m_view) QMessageBox::critical(m_view, "Invalid Values", "Computed box dimensions are invalid (NaN/Inf).");
        return;
    }

    if (dx < 1e-3 || dy < 1e-3 || dz < 1e-3) {
        emit statusMessage("Points too close. Box not created.");
        if (m_view) QMessageBox::information(m_view, "Too Small", "Box dimensions are too small to create.");
        return;
    }

    try {
        Params params;
        params.set("dx", dx);
        params.set("dy", dy);
        params.set("dz", dz);
        params.set("ox", minX);
        params.set("oy", minY);
        params.set("oz", minZ);

        auto cmd = std::make_unique<CreateBoxCommand>();
        cmd->bindDocument(doc);
        cmd->setParams(params);

        if (!cmd->execute()) {
            emit statusMessage("CreateBox command failed.");
            if (m_view) QMessageBox::warning(m_view, "CreateBox Failed", "CreateBox command reported failure.");
            return;
        }

        TopoDS_Shape result = cmd->resultShape();
        if (result.IsNull()) {
            emit statusMessage("CreateBox returned empty shape.");
            if (m_view) QMessageBox::warning(m_view, "CreateBox Empty", "CreateBox produced an empty shape.");
            return;
        }

        Handle(AIS_Shape) aisShape = new AIS_Shape(result);
        aisShape->SetColor(Quantity_Color(Quantity_NOC_GOLDENROD));
        aisShape->SetTransparency(0.0);

        // 在显示前后分别记录上下文状态，便于判断哪一步移除了 viewcube
        if (m_view) {
            qDebug() << "LinearBoxTool: before Display()";
            m_view->dumpDisplayedObjects();
        }

        // 先不强制立即刷新（降低与 UI 装饰的竞态）
        m_view->getContext()->Display(aisShape, Standard_False);
        m_view->getContext()->UpdateCurrentViewer();

        if (m_view) {
            qDebug() << "LinearBoxTool: after Display()";
            m_view->dumpDisplayedObjects();
        }

        // 如果被移除则显式恢复 viewcube（保守做法）
        m_view->ensureViewCubeVisible();

        emit statusMessage("Box created.");
    }
    catch (const Standard_Failure& ex) {
        QString msg = QString::fromLocal8Bit(ex.GetMessageString());
        qWarning() << "OCCT exception:" << msg;
        emit statusMessage("OCCT error: " + msg);
        if (m_view) QMessageBox::critical(m_view, "OCCT Error", msg);
        return;
    }
    catch (const std::exception& ex) {
        emit statusMessage(QString("Exception: %1").arg(QString::fromLocal8Bit(ex.what()))); 
        if (m_view) QMessageBox::critical(m_view, "Error", QString::fromLocal8Bit(ex.what()));
        return;
    }
}

void LinearBoxTool::clearPreview()
{
    if (m_previewShape.IsNull() || !m_view) return;
    m_view->getContext()->Remove(m_previewShape, Standard_False);
    m_previewShape.Nullify();
    if (m_view) m_view->getContext()->UpdateCurrentViewer();
}

void LinearBoxTool::finish()
{
    m_state = State::Finished;
    emit commandFinished();
    m_state = State::Inactive;
}

void LinearBoxTool::cancelTool()
{
    clearPreview();
    m_state = State::Inactive;
    emit statusMessage("Box creation cancelled.");
    emit commandCancelled();
}