#include "InteractionController.hpp"
#include "CadViewWidget.hpp"
#include "CommandSystem.hpp"
#include "DocumentManager.hpp"
#include <QMainWindow>

#include "CommandRegistry.hpp"
#include <memory>

#include <QMouseEvent>
#include <QKeyEvent>
#include <QDebug>
#include <cmath> // std::isfinite
#include <QTimer>
#include "../Include/SelectionFilter.hpp"
#include <TopoDS_Face.hxx>

// OCCT Headers
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>
#include <gp_Dir.hxx>
#include <gp_Ax2.hxx>
#include <gp_Pln.hxx>
#include <AIS_Shape.hxx>
#include <AIS_InteractiveContext.hxx>
#include <V3d_View.hxx>
#include <Quantity_Color.hxx>
#include <Precision.hxx>
#include <Standard_Failure.hxx>

// 几何投影算法
#include <GeomAPI_ProjectPointOnSurf.hxx>
#include <Geom_Plane.hxx>

// 建模算法
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include "MainWindow.hpp"

// 必要的本地类型头：MainWindow / SnapTool



InteractionController::InteractionController(CommandSystem& cmdSys, CadViewWidget* view, QObject* parent)
    : QObject(parent)
    , m_cmdSystem(cmdSys)
    , m_view(view)
    , m_isInteracting(false)
    , m_interactionStep(0)
{
    if (!m_view) {
        throw std::runtime_error("InteractionController: View cannot be null");
    }

    // 初始化节流定时器（未启动）
    m_previewUpdateTimer = new QTimer(this);
    m_previewUpdateTimer->setInterval(40); // 40ms 节流（约 25 FPS）
    m_previewUpdateTimer->setTimerType(Qt::PreciseTimer);
    connect(m_previewUpdateTimer, &QTimer::timeout, this, &InteractionController::onPreviewTimerTimeout);

    // 新增筛选器
    m_snapTool = nullptr;
    if (auto mw = qobject_cast<QMainWindow*>(m_view->parentWidget())) {
        // 有 MainWindow 声明并已包含头，dynamic_cast 可用
        auto realMw = dynamic_cast<MainWindow*>(mw);
        if (realMw) {
            m_snapTool = realMw->snapTool();
            if (m_snapTool && m_view && !m_view->getView().IsNull()) {
                // SnapTool::setViewContext 接受原始指针（签名为 (V3d_View*, AIS_InteractiveContext*)）
                m_snapTool->setViewContext(m_view->getView().get(), m_view->getContext().get());
            }
        }
    }

    // --- 注册 CommandSystem 的 post-execute hook（简化、安全的实现）
    try {
        auto hook = std::make_shared<std::function<void(const Handle(TDocStd_Document)&)>>(
            [this](const Handle(TDocStd_Document)& doc) {
                try {
                    // 先清理可能的 preview
                    this->clearPreview();

                    // 获取当前视图上下文
                    Handle(AIS_InteractiveContext) ctx;
                    if (this->m_view) ctx = this->m_view->getContext();

                    // 若有文档与上下文，则通过 CommandRegistry 创建命令实例（shared_ptr<ICommand>）
                    if (!doc.IsNull() && !ctx.IsNull()) {
                        auto cmd = CommandRegistry::instance().createCommandInstance("SyncDocumentToAIS");
                        if (cmd) {
                            // 若是具体类型，则设置 AIS 上下文（非必须，但有用）
                            if (auto sync = std::dynamic_pointer_cast<SyncDocumentToAISCommand>(cmd)) {
                                sync->setContext(ctx);
                            }
                            // 使用 CommandSystem 执行该命令实例，避免再次触发 post-hook（suppress）
                            CommandSystem::instance().executeCommandInstance(cmd, /*triggerPostHook=*/false);
                        }
                        else {
                            // fallback: 直接使用临时 SyncDocumentToAISCommand（当 registry 未注册时）
                            SyncDocumentToAISCommand tmp(ctx, SyncDocumentToAISCommand::SyncCallback{});
                            tmp.bindDocument(doc);
                            tmp.execute();
                        }
                    } else {
                        // 若缺任一项，仍尝试刷新 viewer
                        if (this->m_view) {
                            auto c = this->m_view->getContext();
                            if (!c.IsNull()) c->UpdateCurrentViewer();
                        }
                    }
                }
                catch (const std::exception& e) {
                    qWarning("PostExecuteHook error: %s", e.what());
                }
                catch (...) {
                    qWarning("PostExecuteHook unknown error");
                }
            }
        );
        CommandSystem::instance().setPostExecuteHook(hook);
    }
    catch (...) {
        qWarning("Failed to register post-execute hook for scene update.");
    }
}

InteractionController::~InteractionController() {
    clearPreview();
    if (m_previewUpdateTimer) {
        m_previewUpdateTimer->stop();
    }
}

// 定时器回调：统一刷新当前 preview（在 UI 线程）
void InteractionController::onPreviewTimerTimeout() {
    if (!m_view) return;
    auto ctx = m_view->getContext();
    if (!ctx.IsNull()) {
        ctx->UpdateCurrentViewer();
    }
}

void InteractionController::startInteractiveCommand(const std::string& cmdName) {
    m_currentInteractiveCommand = cmdName;
    m_isInteracting = true;
    m_interactionStep = 0;
    m_interactiveParams.clear();
    clearPreview();

    if (cmdName == "CreateBox") {
        startBoxInteraction();
    }
    else if (cmdName == "CreatePipe") {
        startPipeInteraction();
    }
    else {
        emit statusMessage(QString("Unknown interactive command: %1").arg(QString::fromStdString(cmdName)));
        m_isInteracting = false;
        return;
    }

    if (m_view) m_view->setFocus();
}

void InteractionController::executeCommand(const std::string& cmdName, const Params& params) {
    // 1. 执行具体命令 (如 CreateBox)
    bool success = m_cmdSystem.executeCommand(cmdName, params);

    if (success) {
        emit statusMessage(QString("Command '%1' executed.").arg(QString::fromStdString(cmdName)));
        emit commandFinished();
    }
    else {
        emit statusMessage(QString("Failed to execute '%1'.").arg(QString::fromStdString(cmdName)));
    }
}

// 事件处理与交互逻辑（保持原 controllers 实现）
// onViewMousePressed / onViewMouseMoved / onViewMouseReleased / onViewKeyPressed
void InteractionController::onViewMousePressed(QMouseEvent* event) {
    if (!m_isInteracting || event->button() != Qt::LeftButton) {
        if (!m_isInteracting && event->button() == Qt::LeftButton) {
            updateSelection(event->pos());
        }
        return;
    }

    gp_Pnt worldPoint;
    if (m_interactionStep == 0) {
        worldPoint = pickPoint(event->pos());
    } else {
        worldPoint = pickPoint(event->pos(), m_startPoint);
    }

    handleMousePressedForCurrentCommand(worldPoint);
}

void InteractionController::onViewMouseMoved(QMouseEvent* event) {
    emit coordinateUpdated(calculateWorldCoordinates(event->pos()));

    if (!m_isInteracting) return;

    gp_Pnt worldPoint;
    if (m_interactionStep == 0) {
        worldPoint = pickPoint(event->pos());
    }
    else {
        worldPoint = pickPoint(event->pos(), m_startPoint);
    }

    handleMouseMovedForCurrentCommand(worldPoint);

    if (m_snapTool) {
        int mx = static_cast<int>(event->pos().x() * m_view->devicePixelRatio());
        int my = static_cast<int>(event->pos().y() * m_view->devicePixelRatio());
        // 使用已包含的 SnapTool.hpp 中的类型
        SnapResult snapRes = m_snapTool->snap(mx, my);
        if (snapRes.found) {
            // SnapResult::hint 在当前实现中为 QString，直接使用最简单健壮的转换
            QString hintStr = snapRes.hint;
            emit statusMessage(QString("Snap: %1").arg(hintStr));
            if (m_view) {
                Quantity_Color color;
                switch (snapRes.type) {
                    case SnapType::Endpoint: color = Quantity_Color(1.0, 0.0, 0.0, Quantity_TOC_RGB); break;
                    case SnapType::Midpoint: color = Quantity_Color(1.0, 0.65, 0.0, Quantity_TOC_RGB); break;
                    case SnapType::Center: color = Quantity_Color(0.0, 0.0, 1.0, Quantity_TOC_RGB); break;
                    case SnapType::Intersection: color = Quantity_Color(1.0, 0.0, 1.0, Quantity_TOC_RGB); break;
                    case SnapType::Perpendicular: color = Quantity_Color(0.0, 1.0, 1.0, Quantity_TOC_RGB); break;
                    case SnapType::Nearest: color = Quantity_Color(0.0, 1.0, 0.0, Quantity_TOC_RGB); break;
                    case SnapType::Vertex: color = Quantity_Color(1.0, 0.0, 0.0, Quantity_TOC_RGB); break;
                    case SnapType::Edge: color = Quantity_Color(1.0, 0.5, 0.0, Quantity_TOC_RGB); break;
                    case SnapType::Face: color = Quantity_Color(0.2, 0.6, 1.0, Quantity_TOC_RGB); break;
                    case SnapType::Solid: color = Quantity_Color(0.6, 0.2, 0.8, Quantity_TOC_RGB); break;
                    default: color = Quantity_Color(0.0, 1.0, 0.0, Quantity_TOC_RGB); break;
                }

                bool useMarker = (snapRes.type == SnapType::Endpoint || snapRes.type == SnapType::Nearest ||
                                  snapRes.type == SnapType::Vertex || snapRes.type == SnapType::Edge ||
                                  snapRes.type == SnapType::Face);
                int sx = static_cast<int>(event->pos().x() * m_view->devicePixelRatio());
                int sy = static_cast<int>(event->pos().y() * m_view->devicePixelRatio());
                if (useMarker) {
                    m_view->highlightTemporaryMarker(snapRes.point3d, sx, sy, color);
                }
                else if (!snapRes.shape.IsNull()) {
                    m_view->highlightTemporaryShape(snapRes.shape, color);
                }
            }
        }
        else {
            emit statusMessage("");
            if (m_view) m_view->clearTemporaryHighlight();
        }
    }
}

void InteractionController::onViewMouseReleased(QMouseEvent* event) { Q_UNUSED(event); }

void InteractionController::onViewKeyPressed(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape && m_isInteracting) {
        clearPreview();
        m_isInteracting = false;
        m_currentInteractiveCommand.clear();
        m_interactionStep = 0;
        emit statusMessage("Command cancelled.");
    }
}

void InteractionController::handleMousePressedForCurrentCommand(const gp_Pnt& point) {
    if (m_currentInteractiveCommand == "CreateBox") {
        if (m_interactionStep == 0) {
            m_startPoint = point;
            m_interactionStep = 1;
            emit statusMessage("Click to define the opposite corner of the box.");
        }
        else {
            finishBoxInteraction(point);
        }
    }
    else if (m_currentInteractiveCommand == "CreatePipe") {
        if (m_interactionStep == 0) {
            m_startPoint = point;
            m_interactionStep = 1;
            emit statusMessage("Move mouse to define length, click to finish pipe.");
        }
        else {
            finishPipeInteraction(point);
        }
    }
}

void InteractionController::handleMouseMovedForCurrentCommand(const gp_Pnt& point) {
    if (m_interactionStep != 1) return;
    if (m_currentInteractiveCommand == "CreateBox") updateBoxPreview(point);
    else if (m_currentInteractiveCommand == "CreatePipe") updatePipePreview(point);
}

// pickPoint / screenToPoint / calculateWorldCoordinates / updateSelection / preview helpers
gp_Pnt InteractionController::pickPoint(const QPoint& screenPos, const gp_Pnt& refPoint) {
    if (!m_view || m_view->getView().IsNull()) return gp_Pnt(0, 0, 0);

    double dpr = static_cast<double>(m_view->devicePixelRatio());
    int sx = static_cast<int>(dpr * screenPos.x());
    int sy = static_cast<int>(dpr * screenPos.y());

    double x, y, z;
    m_view->getView()->Convert(sx, sy, x, y, z);

    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) {
        return gp_Pnt(0, 0, 0);
    }
    gp_Pnt mousePnt(x, y, z);

    double xEye, yEye, zEye, xAt, yAt, zAt;
    m_view->getView()->Eye(xEye, yEye, zEye);
    m_view->getView()->At(xAt, yAt, zAt);
    gp_Pnt eyePnt(xEye, yEye, zEye);
    gp_Pnt atPnt(xAt, yAt, zAt);

    gp_Vec viewVec(eyePnt, atPnt);
    gp_Dir viewDir;

    if (viewVec.Magnitude() < Precision::Confusion()) {
        viewDir = gp_Dir(0, 0, 1);
    }
    else {
        viewDir = gp_Dir(viewVec);
    }

    try {
        gp_Pln constructionPlane(refPoint, viewDir);
        Handle(Geom_Plane) geomPlane = new Geom_Plane(constructionPlane);

        GeomAPI_ProjectPointOnSurf projector(mousePnt, geomPlane);

        if (projector.NbPoints() > 0) {
            gp_Pnt projected = projector.NearestPoint();
            if (std::isfinite(projected.X()) && std::isfinite(projected.Y()) && std::isfinite(projected.Z())) {
                return projected;
            }
        }
        return mousePnt;
    }
    catch (const Standard_Failure& e) {
        qWarning() << "pickPoint projection failed:" << e.GetMessageString();
        return mousePnt;
    }
}

gp_Pnt InteractionController::pickPoint(const QPoint& screenPos) {
    if (!m_view || m_view->getView().IsNull()) return gp_Pnt(0, 0, 0);

    double xAt, yAt, zAt;
    m_view->getView()->At(xAt, yAt, zAt);
    gp_Pnt atPnt(xAt, yAt, zAt);

    return pickPoint(screenPos, atPnt);
}

void InteractionController::startBoxInteraction() {
    emit statusMessage("Create Box: Click to set the first corner.");
}

void InteractionController::updateBoxPreview(const gp_Pnt& p2) {
    const gp_Pnt& p1 = m_startPoint;

    double minX = std::min(p1.X(), p2.X());
    double minY = std::min(p1.Y(), p2.Y());
    double minZ = std::min(p1.Z(), p2.Z());

    double dx = std::abs(p2.X() - p1.X());
    double dy = std::abs(p2.Y() - p1.Y());
    double dz = std::abs(p2.Z() - p1.Z());

    if (dx < Precision::Confusion() && dy < Precision::Confusion() && dz < Precision::Confusion()) {
        clearPreview();
        return;
    }

    try {
        TopoDS_Shape previewShape = BRepPrimAPI_MakeBox(gp_Pnt(minX, minY, minZ), dx, dy, dz).Shape();
        displayPreviewShape(previewShape);
    }
    catch (const Standard_Failure& e) {
        qWarning() << "Preview Box creation failed:" << e.GetMessageString();
        clearPreview();
    }
}

void InteractionController::finishBoxInteraction(const gp_Pnt& p2) {
    const gp_Pnt& p1 = m_startPoint;

    double minX = std::min(p1.X(), p2.X());
    double minY = std::min(p1.Y(), p2.Y());
    double minZ = std::min(p1.Z(), p2.Z());

    double dx = std::abs(p2.X() - p1.X());
    double dy = std::abs(p2.Y() - p1.Y());
    double dz = std::abs(p2.Z() - p1.Z());

    if (dx < Precision::Confusion() || dy < Precision::Confusion() || dz < Precision::Confusion()) {
        emit statusMessage("Points too close. Box not created.");
        clearPreview();
        m_isInteracting = false;
        m_currentInteractiveCommand.clear();
        m_interactionStep = 0;
        return;
    }

    Params p;
    p.set("ox", minX);
    p.set("oy", minY);
    p.set("oz", minZ);
    p.set("dx", dx);
    p.set("dy", dy);
    p.set("dz", dz);

    clearPreview();
    m_isInteracting = false;
    m_currentInteractiveCommand.clear();
    m_interactionStep = 0;

    executeCommand("CreateBox", p);
}

void InteractionController::startPipeInteraction() {
    emit statusMessage("Create Pipe: Click to set base center.");
}

void InteractionController::updatePipePreview(const gp_Pnt& current) {
    gp_Vec vec(m_startPoint, current);
    double height = vec.Magnitude();

    if (height < Precision::Confusion()) {
        clearPreview();
        return;
    }

    try {
        gp_Dir dir(vec);
        gp_Ax2 axis(m_startPoint, dir);
        TopoDS_Shape previewShape = BRepPrimAPI_MakeCylinder(axis, 10.0, height).Shape();
        displayPreviewShape(previewShape);
    }
    catch (const Standard_Failure& e) {
        qWarning() << "Preview Pipe creation failed:" << e.GetMessageString();
        clearPreview();
    }
}

void InteractionController::finishPipeInteraction(const gp_Pnt& end) {
    gp_Vec vec(m_startPoint, end);
    double height = vec.Magnitude();

    if (height < Precision::Confusion()) {
        emit statusMessage("Distance too small.");
        clearPreview();
        m_isInteracting = false;
        m_currentInteractiveCommand.clear();
        m_interactionStep = 0;
        return;
    }

    Params p;
    p.set("cx", m_startPoint.X());
    p.set("cy", m_startPoint.Y());
    p.set("cz", m_startPoint.Z());
    p.set("ex", end.X());
    p.set("ey", end.Y());
    p.set("ez", end.Z());
    p.set("radius", 10.0);
    p.set("height", height);

    clearPreview();
    m_isInteracting = false;
    m_currentInteractiveCommand.clear();
    m_interactionStep = 0;

    executeCommand("CreatePipe", p);
}

void InteractionController::updateSelection(const QPoint& pos) {
    if (!m_view || m_view->getContext().IsNull()) return;
    double x = pos.x() * m_view->devicePixelRatio();
    double y = pos.y() * m_view->devicePixelRatio();
    auto ctx = m_view->getContext();
    ctx->MoveTo(x, y, m_view->getView(), Standard_False);

    if (m_view) m_view->clearTemporaryHighlight();

    V3d_View* rawView = nullptr;
    AIS_InteractiveContext* rawCtx = nullptr;
    if (!m_view->getView().IsNull()) rawView = m_view->getView().get();
    if (!ctx.IsNull()) rawCtx = ctx.get();

    if (rawView && rawCtx) {
        SelectionFilter filter(rawView, rawCtx);
        TopoDS_Face hitFace;
        if (filter.detectSubFace(static_cast<int>(x), static_cast<int>(y), hitFace, 6.0)) {
            qDebug() << "InteractionController: detected sub-face under cursor.";
            if (!m_tempSelectionAIS.IsNull()) {
                ctx->Remove(m_tempSelectionAIS, Standard_False);
                m_tempSelectionAIS.Nullify();
            }
            m_tempSelectionAIS = new AIS_Shape(hitFace);
            m_tempSelectionAIS->SetColor(Quantity_Color(1.0, 0.0, 0.0, Quantity_TOC_RGB));
            m_tempSelectionAIS->SetDisplayMode(AIS_Shaded);
            ctx->Display(m_tempSelectionAIS, Standard_False);
            ctx->UpdateCurrentViewer();
        }
        else {
            ctx->Select(Standard_True);
            ctx->UpdateCurrentViewer();
        }
    }
    else {
        ctx->Select(Standard_True);
        ctx->UpdateCurrentViewer();
    }
}

void InteractionController::clearPreview() {
    if (!m_view || m_view->getContext().IsNull()) return;
    auto ctx = m_view->getContext();
    if (!m_previewShape.IsNull()) {
        ctx->Remove(m_previewShape, Standard_False);
        m_previewShape.Nullify();
    }
    if (m_previewUpdateTimer && m_previewUpdateTimer->isActive()) {
        m_previewUpdateTimer->stop();
    }
    if (!ctx.IsNull()) {
        ctx->UpdateCurrentViewer();
    }
}

void InteractionController::displayPreviewShape(const TopoDS_Shape& shape) {
    if (!m_view || m_view->getContext().IsNull() || shape.IsNull()) return;
    auto ctx = m_view->getContext();

    if (m_previewShape.IsNull()) {
        m_previewShape = new AIS_Shape(shape);
        m_previewShape->SetDisplayMode(AIS_WireFrame);
        m_previewShape->SetColor(Quantity_Color(1.0, 1.0, 0.6, Quantity_TOC_RGB));
        m_previewShape->SetTransparency(0.6);
        m_previewShape->SetWidth(2.0);
        ctx->Display(m_previewShape, Standard_False);
    }
    else {
        m_previewShape->Set(shape);
        ctx->Redisplay(m_previewShape, Standard_False);
    }

    if (m_previewUpdateTimer && !m_previewUpdateTimer->isActive()) {
        m_previewUpdateTimer->start();
    }
}

// 将 calculateWorldCoordinates 的实现加入到 cpp 文件中
QString InteractionController::calculateWorldCoordinates(const QPoint& screenPos) {
    // 如果视图未初始化，返回空字符串
    if (!m_view) return QString();

    // 使用已有的 pickPoint 重载把屏幕坐标投影到世界坐标
    gp_Pnt p = pickPoint(screenPos);

    // 格式化为可读字符串，保留三位小数
    return QString("%1, %2, %3")
        .arg(p.X(), 0, 'f', 3)
        .arg(p.Y(), 0, 'f', 3)
        .arg(p.Z(), 0, 'f', 3);
}