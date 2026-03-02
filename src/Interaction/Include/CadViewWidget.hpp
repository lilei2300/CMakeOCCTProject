#pragma once

#include <QWidget>
#include <QMouseEvent>
#include <QResizeEvent>
#include <QPaintEvent>
#include <QCursor>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QShowEvent>
#include <QFocusEvent>
#include <QEvent>
#include <QEnterEvent>

// OCCT Headers
#include <AIS_InteractiveContext.hxx>
#include <V3d_View.hxx>
#include <AIS_ViewCube.hxx>
#include <AIS_RubberBand.hxx>
#include <AIS_Shape.hxx>
#include <TopoDS_Shape.hxx>
#include <Graphic3d_TransformPers.hxx>
#include <Prs3d_Drawer.hxx>
#include <Prs3d_DatumAspect.hxx>
#include <Quantity_Color.hxx>

class OcctWindow;

enum class CurrentAction3d {
    Nothing,
    DynamicPanning,
    DynamicRotation,
    DynamicZooming,
    WindowZooming,
    GlobalPanning,
    ObjectDetecting
};

class CadViewWidget : public QWidget {
    Q_OBJECT

public:
    explicit CadViewWidget(QWidget* parent = nullptr);
    ~CadViewWidget() override;

    void init(const Handle(AIS_InteractiveContext)& context);
    void fitAll();
    void redraw();

    // 只删除用户几何体，保留 ViewCube
    void removeAllUserObjects();
    // 确保 ViewCube 可见
    void ensureViewCubeVisible();

    // Temporary highlight for snap results
    void highlightTemporaryShape(const TopoDS_Shape& shape, const Quantity_Color& color);
    void clearTemporaryHighlight();
    // Draw a small sphere marker at a 3D point; screen pixel coordinates used to compute marker size
    void highlightTemporaryMarker(const gp_Pnt& worldPoint, int screenX_px, int screenY_px, const Quantity_Color& color);

    // 访问器
    Handle(AIS_InteractiveContext) getContext() const { return myContext; }
    Handle(V3d_View) getView() const { return myV3dView; }
    double getDevicePixelRatio() const { return static_cast<double>(devicePixelRatio()); }

signals:
    void mousePressed(QMouseEvent* event);
    void mouseMoved(QMouseEvent* event);
    void mouseReleased(QMouseEvent* event);
    void keyPressed(QKeyEvent* event);
    void wheelScrolled(QWheelEvent* event);

protected:
    void paintEvent(QPaintEvent*) override;
    void resizeEvent(QResizeEvent*) override;
    void showEvent(QShowEvent* event) override; // 新增：在 show 时做首次刷新
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

    // Added to handle focus/enter and disable Qt paint engine
    QPaintEngine* paintEngine() const override;
    void focusInEvent(QFocusEvent* event) override;
    void enterEvent(QEnterEvent* event) override;

private:
    void initCursors();
    void updateCursor(CurrentAction3d mode);

    bool myIsInitialized;
    CurrentAction3d myCurrentMode;
    QPoint myLastPos;
    double _devPx; // 用于高 DPI 适配

    Handle(AIS_InteractiveContext) myContext;
    Handle(V3d_View) myV3dView;
    OcctWindow* myOcctWindow = nullptr;

    // UI 装饰对象
    Handle(AIS_ViewCube) myViewCube;
    Handle(AIS_RubberBand) myRubberBand;
    Handle(AIS_Shape) myTempHighlight;
};