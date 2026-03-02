#include "CadViewWidget.hpp"
#include "OcctWindow.hpp"

// OCCT Headers
#include <Aspect_GradientFillMethod.hxx>
#include <Quantity_Color.hxx>
#include <AIS_Trihedron.hxx>
#include <AIS_ListOfInteractive.hxx>
#include <Graphic3d_TransformPers.hxx>
#include <Prs3d_Drawer.hxx>
#include <Prs3d_DatumAspect.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <TopoDS_Compound.hxx>
#include <BRep_Builder.hxx>
#include <TopoDS_Edge.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>

// Qt Headers
#include <QCursor>
#include <QPixmap>
#include <QDebug>
#include <QPainter>
#include <QShowEvent>
#include <QResizeEvent>
#include <QPaintEvent>
#include <QFocusEvent>
#include <QEnterEvent>

#include <type_traits>
#include <utility>

namespace {
    static QCursor s_defaultCursor;
    static QCursor s_panCursor;
    static QCursor s_rotateCursor;
    static QCursor s_zoomCursor;
    static bool s_cursorsInitialized = false;
}

CadViewWidget::CadViewWidget(QWidget* parent)
    : QWidget(parent)
    , myIsInitialized(false)
    , myCurrentMode(CurrentAction3d::Nothing)
    , _devPx(1.0)
{
    // 🔥 关键设置：完全接管绘制，禁止 Qt 的双缓冲和背景绘制
    setAttribute(Qt::WA_PaintOnScreen);       // 直接绘制到屏幕缓冲区 (OCCT 必需)
    setAttribute(Qt::WA_NoSystemBackground);  // 禁止 Qt 绘制默认背景
    setAttribute(Qt::WA_OpaquePaintEvent);    // 告诉 Qt 我们会覆盖所有像素
    setBackgroundRole(QPalette::NoRole);      // 无背景角色
    setAutoFillBackground(false);             // 禁止自动填充背景

    // 设置初始样式，防止未初始化前的白色闪烁
    setStyleSheet("background-color: black;");

    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);

    initCursors();
}

CadViewWidget::~CadViewWidget() = default;

void CadViewWidget::init(const Handle(AIS_InteractiveContext)& context) {
    if (myIsInitialized || context.IsNull()) return;

    myContext = context;

    // 1. 确保当前 QWidget 有 native window (winId 会强制创建)
    // 注意：不要在构造函数里做，要在 init 里做，此时父窗口已存在
    (void)this->winId();

    // 2. 创建 OcctWindow 并绑定到 V3d_View
    myOcctWindow = new OcctWindow(this);

    // 3. 创建 View
    myV3dView = myContext->CurrentViewer()->CreateView();
    myV3dView->SetWindow(myOcctWindow);

    // 4. 确保窗口映射
    if (!myOcctWindow->IsMapped()) {
        myOcctWindow->Map();
    }

    // 5. 缓存 DPI
    _devPx = static_cast<double>(devicePixelRatio());

    // 6. 设置背景 (黑灰渐变)
    myV3dView->SetBgGradientColors(
        Quantity_Color(Quantity_NOC_BLACK),
        Quantity_Color(Quantity_NOC_GRAY),
        Aspect_GFM_VER
    );

    // 7. 调整大小
    if (width() > 0 && height() > 0) {
        myV3dView->MustBeResized();
    }

    // 8. 创建并配置 ViewCube
    myViewCube = new AIS_ViewCube();
    myViewCube->SetBoxTransparency(0.5);

    Handle(Prs3d_Drawer) drawer = myViewCube->Attributes();
    Handle(Prs3d_DatumAspect) datumAspect = new Prs3d_DatumAspect();

    datumAspect->ShadingAspect(Prs3d_DP_XAxis)->SetColor(Quantity_NOC_RED);
    datumAspect->ShadingAspect(Prs3d_DP_YAxis)->SetColor(Quantity_NOC_GREEN);
    datumAspect->ShadingAspect(Prs3d_DP_ZAxis)->SetColor(Quantity_NOC_BLUE);

    datumAspect->TextAspect(Prs3d_DP_XAxis)->SetColor(Quantity_NOC_RED);
    datumAspect->TextAspect(Prs3d_DP_YAxis)->SetColor(Quantity_NOC_GREEN);
    datumAspect->TextAspect(Prs3d_DP_ZAxis)->SetColor(Quantity_NOC_BLUE);

    drawer->SetDatumAspect(datumAspect);

    myViewCube->SetTransformPersistence(new Graphic3d_TransformPers(
        Graphic3d_TMF_TriedronPers,
        Aspect_TOTP_RIGHT_UPPER,
        Graphic3d_Vec2i(static_cast<Standard_Integer>(60.0 * _devPx),
            static_cast<Standard_Integer>(60.0 * _devPx))
    ));

    // 显示 ViewCube (延迟刷新，等待统一绘制)
    myContext->Display(myViewCube, Standard_False);

    // 9. 创建 RubberBand
    myRubberBand = new AIS_RubberBand();
    myRubberBand->SetLineType(Aspect_TOL_DASH);
    myRubberBand->SetLineColor(Quantity_NOC_WHITE);

    myIsInitialized = true;

    // ========================================================================
    // 🔥 核心修复：立即强制绘制第一帧
    // 此时窗口已创建且映射，GL 上下文就绪，直接绘制可避免白屏/黑屏
    // ========================================================================
    if (width() > 0 && height() > 0) {
        myV3dView->MustBeResized();
    }

    // 立即刷新场景（包含 ViewCube）
    myContext->UpdateCurrentViewer();

    qDebug() << "CadViewWidget: Initial frame drawn immediately.";
}

void CadViewWidget::removeAllUserObjects() {
    if (myContext.IsNull()) return;

    AIS_ListOfInteractive displayed;
    myContext->DisplayedObjects(displayed);

    std::vector<Handle(AIS_InteractiveObject)> toRemove;

    for (AIS_ListOfInteractive::Iterator it(displayed); it.More(); it.Next()) {
        Handle(AIS_InteractiveObject) obj = it.Value();
        if (obj.IsNull()) continue;
        if (!Handle(AIS_ViewCube)::DownCast(obj).IsNull()) continue;
        if (obj == myRubberBand) continue;
        if (!Handle(AIS_Trihedron)::DownCast(obj).IsNull()) continue;
        toRemove.push_back(obj);
    }

    for (const auto& obj : toRemove) {
        myContext->Remove(obj, Standard_False);
    }

    myContext->UpdateCurrentViewer();
}

void CadViewWidget::ensureViewCubeVisible() {
    if (myContext.IsNull() || myViewCube.IsNull()) return;

    if (!myContext->IsDisplayed(myViewCube)) {
        myContext->Display(myViewCube, Standard_False);
        myContext->UpdateCurrentViewer();
    }
}

void CadViewWidget::fitAll() {
    if (!myV3dView.IsNull()) {
        myV3dView->FitAll();
        myV3dView->Redraw();
    }
}

void CadViewWidget::redraw() {
    update(); // 触发 paintEvent
}

// Highlight a TopoDS_Shape temporarily (used for snapping visualization)
void CadViewWidget::highlightTemporaryShape(const TopoDS_Shape& shape, const Quantity_Color& color) {
    if (myContext.IsNull()) return;

    if (shape.IsNull()) {
        if (!myTempHighlight.IsNull()) {
            myContext->Remove(myTempHighlight, Standard_False);
            myTempHighlight.Nullify();
            myContext->UpdateCurrentViewer();
        }
        return;
    }

    // Reuse existing AIS_Shape if possible to avoid allocations
    if (myTempHighlight.IsNull()) {
        myTempHighlight = new AIS_Shape(shape);
        myTempHighlight->SetColor(color);
        myTempHighlight->SetWidth(2.0);
        myTempHighlight->SetDisplayMode(AIS_Shaded);
        myContext->Display(myTempHighlight, Standard_False);
    }
    else {
        myTempHighlight->Set(shape);
        myTempHighlight->SetColor(color);
        myTempHighlight->SetWidth(2.0);
        myTempHighlight->SetDisplayMode(AIS_Shaded);
        myContext->Redisplay(myTempHighlight, Standard_False);
    }
    myContext->UpdateCurrentViewer();
}

void CadViewWidget::clearTemporaryHighlight() {
    if (myContext.IsNull()) return;
    if (!myTempHighlight.IsNull()) {
        myContext->Remove(myTempHighlight, Standard_False);
        myTempHighlight.Nullify();
        myContext->UpdateCurrentViewer();
    }
}

// Draw a small sphere marker at the given 3D world point. Size is computed from screen pixel delta.
void CadViewWidget::highlightTemporaryMarker(const gp_Pnt& worldPoint, int screenX_px, int screenY_px, const Quantity_Color& color) {
    if (myContext.IsNull() || myV3dView.IsNull()) return;

    // compute a small radius in world units corresponding to 6 pixels
    const int px = 6;
    Standard_Real x0, y0, z0, x1, y1, z1;
    myV3dView->Convert(screenX_px, screenY_px, x0, y0, z0);
    myV3dView->Convert(screenX_px + px, screenY_px, x1, y1, z1);
    double radius = std::sqrt((x1 - x0)*(x1 - x0) + (y1 - y0)*(y1 - y0));

    if (radius <= 0.0) radius = 0.5;

    TopoDS_Shape sphere = BRepPrimAPI_MakeSphere(worldPoint, radius).Shape();

    if (myTempHighlight.IsNull()) {
        myTempHighlight = new AIS_Shape(sphere);
        myTempHighlight->SetColor(color);
        myTempHighlight->SetDisplayMode(AIS_Shaded);
        myTempHighlight->SetWidth(2.0);
        myContext->Display(myTempHighlight, Standard_False);
    }
    else {
        myTempHighlight->Set(sphere);
        myTempHighlight->SetColor(color);
        myTempHighlight->SetDisplayMode(AIS_Shaded);
        myTempHighlight->SetWidth(2.0);
        myContext->Redisplay(myTempHighlight, Standard_False);
    }
    myContext->UpdateCurrentViewer();
}

void CadViewWidget::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);

    if (!myV3dView.IsNull() && myIsInitialized) {
        // 只要 Qt 请求绘制（启动、暴露、移动等），就执行 OCCT 重绘
        myV3dView->Redraw();
    }
    else {
        // 如果还没初始化，手动填充黑色，避免白色背景
        QPainter painter(this);
        painter.fillRect(rect(), Qt::black);
    }
}

void CadViewWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    if (!myV3dView.IsNull()) {
        myV3dView->MustBeResized();
        myV3dView->Redraw();
    }
}

// 注意：不需要重写 showEvent，因为 paintEvent 会在窗口首次显示时自动调用
// 如果在 showEvent 里再画一次，可能会导致双重绘制或闪烁

void CadViewWidget::mousePressEvent(QMouseEvent* event) {
    myLastPos = event->pos();

    if (event->button() == Qt::MiddleButton) {
        myCurrentMode = CurrentAction3d::DynamicPanning;
    }
    else if (event->button() == Qt::RightButton && (event->modifiers() & Qt::ShiftModifier)) {
        myCurrentMode = CurrentAction3d::DynamicRotation;
        if (!myV3dView.IsNull()) {
            double x = event->pos().x() * devicePixelRatio();
            double y = event->pos().y() * devicePixelRatio();
            myV3dView->StartRotation(x, y);
        }
    }

    updateCursor(myCurrentMode);
    emit mousePressed(event);

    // 转发给 AIS 上下文用于检测
    if (!myContext.IsNull() && !myV3dView.IsNull()) {
        int x = static_cast<int>(event->pos().x() * devicePixelRatio());
        int y = static_cast<int>(event->pos().y() * devicePixelRatio());
        myContext->MoveTo(x, y, myV3dView, Standard_False);
    }
}

void CadViewWidget::mouseMoveEvent(QMouseEvent* event) {
    emit mouseMoved(event);

    if (!myV3dView.IsNull()) {
        double dx = (event->pos().x() - myLastPos.x()) * devicePixelRatio();
        double dy = (event->pos().y() - myLastPos.y()) * devicePixelRatio();

        if (myCurrentMode == CurrentAction3d::DynamicPanning) {
            myV3dView->Pan(dx, -dy);
            myLastPos = event->pos();
        }
        else if (myCurrentMode == CurrentAction3d::DynamicRotation) {
            double x = event->pos().x() * devicePixelRatio();
            double y = event->pos().y() * devicePixelRatio();
            myV3dView->Rotation(x, y);
            myLastPos = event->pos();
        }
    }

    // 转发给 AIS 上下文用于高亮检测
    if (!myContext.IsNull() && !myV3dView.IsNull()) {
        int x = static_cast<int>(event->pos().x() * devicePixelRatio());
        int y = static_cast<int>(event->pos().y() * devicePixelRatio());
        myContext->MoveTo(x, y, myV3dView, Standard_False);
    }
}

void CadViewWidget::mouseReleaseEvent(QMouseEvent* event) {
    myCurrentMode = CurrentAction3d::Nothing;
    updateCursor(myCurrentMode);

    // 转发给 AIS 上下文用于选择
    if (!myContext.IsNull() && !myV3dView.IsNull()) {
        int x = static_cast<int>(event->pos().x() * devicePixelRatio());
        int y = static_cast<int>(event->pos().y() * devicePixelRatio());
        // 使用 MoveTo 更新检测位置，然后调用 Select(true) 以选中检测到的对象
        myContext->MoveTo(x, y, myV3dView, Standard_False);
        myContext->Select(Standard_True);
        myContext->UpdateCurrentViewer();
    }

    emit mouseReleased(event);
}

void CadViewWidget::keyPressEvent(QKeyEvent* event) {
    emit keyPressed(event);
    QWidget::keyPressEvent(event);
}

void CadViewWidget::wheelEvent(QWheelEvent* event) {
    if (!myV3dView.IsNull()) {
        double x = event->position().x() * devicePixelRatio();
        double y = event->position().y() * devicePixelRatio();
        myV3dView->StartZoomAtPoint(x, y);
        myV3dView->ZoomAtPoint(0, 0, event->angleDelta().y() / 8, 0);
    }
    emit wheelScrolled(event);
}

void CadViewWidget::initCursors() {
    if (s_cursorsInitialized) return;
    s_defaultCursor = QCursor(Qt::ArrowCursor);
    s_panCursor = QCursor(Qt::OpenHandCursor);
    s_rotateCursor = QCursor(Qt::SizeAllCursor);
    s_zoomCursor = QCursor(Qt::SizeVerCursor);
    s_cursorsInitialized = true;
    setCursor(s_defaultCursor);
}

void CadViewWidget::updateCursor(CurrentAction3d mode) {
    switch (mode) {
    case CurrentAction3d::Nothing:
        setCursor(s_defaultCursor);
        break;
    case CurrentAction3d::DynamicPanning:
        setCursor(s_panCursor);
        break;
    case CurrentAction3d::DynamicRotation:
        setCursor(s_rotateCursor);
        break;
    case CurrentAction3d::DynamicZooming:
        setCursor(s_zoomCursor);
        break;
    case CurrentAction3d::WindowZooming:
        setCursor(s_zoomCursor);
        break;
    default:
        setCursor(s_defaultCursor);
        break;
    }
}

void CadViewWidget::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    if (!myIsInitialized || myContext.IsNull() || myV3dView.IsNull()) return;

    myV3dView->MustBeResized();
    myContext->UpdateCurrentViewer();
    myV3dView->Redraw();
}

QPaintEngine* CadViewWidget::paintEngine() const {
    // 禁用 Qt 的绘制引擎，防止 Qt 在后台覆盖 OCCT 的原生窗口
    return nullptr;
}

void CadViewWidget::focusInEvent(QFocusEvent* event) {
    QWidget::focusInEvent(event);
    if (myIsInitialized && !myV3dView.IsNull()) {
        myV3dView->Redraw();
        myContext->UpdateCurrentViewer();
    }
}

void CadViewWidget::enterEvent(QEnterEvent* event) {
    QWidget::enterEvent(event);
    if (myIsInitialized && !myV3dView.IsNull()) {
        myV3dView->Redraw();
        myContext->UpdateCurrentViewer();
    }
}