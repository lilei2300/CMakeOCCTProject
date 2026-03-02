#pragma once

#include <QMainWindow>
#include <memory>
#include <QAction>
#include <QMap>

// OCCT 核心类型 (必须包含，因为成员变量要用到)
#include <AIS_InteractiveContext.hxx>
#include <V3d_Viewer.hxx>
#include <OpenGl_GraphicDriver.hxx>

// 前向声明 (Qt 及自定义类)
class CadViewWidget;
class InteractionController;
class QStatusBar;
class QLabel;
class QToolBar;
class SnapTool; // forward declare

#include "SnapTool.hpp" // include for SnapType and SnapTool

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

    // expose snap tool to controller
    SnapTool* snapTool() const { return m_snapTool; }

private:
    // === 主初始化流程 ===
    // 修改：返回 bool 表示初始化是否成功
    bool initWidgets();

    // === 子步骤辅助函数 ===
    void initDocument();
    bool initOcctCore(); // 修改：返回 bool
    void init3DView();
    void initInteractionController();

    // === 其他初始化函数 ===
    void initConnections();
    void initMenuAndToolbars();
    void initStatusBar();

    // Snap UI helpers
    void initSnapStatusBar();
    void updateSnapActions();

    // === 成员变量 ===

    // 设备像素比
    double _devPx = 1.0; // 统一使用 _devPx 风格，或者改为 m_devPx

    // OCCT 核心对象 (提升为成员变量，以便在多个子函数间共享)
    Handle(Graphic3d_GraphicDriver) m_graphicDriver;
    Handle(V3d_Viewer) m_viewer;
    Handle(AIS_InteractiveContext) m_context;

    // 3D 交互感知控件
    CadViewWidget* m_viewWidget = nullptr;

    // 负责交互调度的控制器
    std::unique_ptr<InteractionController> m_controller;

    // 状态栏组件
    QStatusBar* m_statusBar = nullptr;
    QLabel* m_coordLabel = nullptr;
    QToolBar* m_snapBar = nullptr;

    // Snap tool and actions
    SnapTool* m_snapTool = nullptr;
    QMap<SnapType, QAction*> m_snapActions;
};