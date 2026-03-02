#include "MainWindow.hpp"
#include "CadViewWidget.hpp"
#include "InteractionController.hpp"
#include "CommandSystem.hpp"
#include "CommandRegistry.hpp"
#include "DocumentManager.hpp"
#include "Params.hpp"
#include "CommandActionBuilder.hpp"
#include "CommandInitializer.hpp"
#include "../Include/SnapTool.hpp"

#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QLabel>
#include <QApplication>
#include <QDebug>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QMessageBox>
#include <TopExp_Explorer.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <AIS_Shape.hxx>
#include <SelectMgr_EntityOwner.hxx>
#include <SelectMgr_SelectableObject.hxx>
#if defined(STDSELECT_BREPOWNER_FOUND)
#include <StdSelect_BRepOwner.hxx>
#endif

// OCCT 初始化相关头文件
#include <V3d_Viewer.hxx>
#include <OpenGl_GraphicDriver.hxx>
#include <AIS_InteractiveContext.hxx>
#include <Aspect_DisplayConnection.hxx>
#include <Quantity_Color.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>
#include <GeomAPI_ProjectPointOnSurf.hxx>
#include <GeomLProp_SLProps.hxx>
#include <Precision.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <BRep_Tool.hxx>

MainWindow::MainWindow(QWidget* parent) :
    QMainWindow(parent),
    _devPx(devicePixelRatio()) // 确保名字与头文件一致 (_devPx 或 m_devPx)
{
    setWindowTitle("MyCAD - OpenCASCADE Project");
    resize(1280, 800);
    setWindowIcon(QIcon(":/icons/icons/cad.png"));

    // 🔥 关键：检查初始化是否成功
    if (!initWidgets()) {
        qCritical() << "MainWindow initialization failed!";
        // 可以选择关闭程序或弹出错误框
        // close(); 
        return;
    }

    initStatusBar();
    // 初始化 Snap 工具栏并添加到状态栏（确保位于右下角）
    initSnapStatusBar();

    initConnections();

    initMenuAndToolbars();
}

MainWindow::~MainWindow() = default;

// ============================================================================
// 主初始化流程 (调度器)
// ============================================================================
bool MainWindow::initWidgets() {
    initDocument();

    // OCCT 初始化失败则直接返回 false
    if (!initOcctCore()) {
        return false;
    }

    init3DView();
    initInteractionController();

    // 校验核心控件是否初始化成功
    if (!m_viewWidget || !m_controller) {
        qCritical() << "Critical components (View or Controller) failed to initialize.";
        return false;
    }

    return true;
}

// ============================================================================
// 子步骤实现细节
// ============================================================================

void MainWindow::initDocument() {
    auto& app = DocumentManager::instance();
    if (app.activeDocument().IsNull()) {
        app.createNewDocument();
    }
}

bool MainWindow::initOcctCore() {
    // 1. 初始化图形驱动
    if (m_graphicDriver.IsNull()) {
        try {
            Handle(Aspect_DisplayConnection) connection = new Aspect_DisplayConnection();
            m_graphicDriver = new OpenGl_GraphicDriver(connection);
            if (m_graphicDriver.IsNull()) {
                qCritical() << "Failed to create GraphicDriver!";
                return false;
            }
        }
        catch (...) {
            qCritical() << "Exception during GraphicDriver creation!";
            return false;
        }
    }

    // 2. 初始化 Viewer
    if (m_viewer.IsNull()) {
        m_viewer = new V3d_Viewer(m_graphicDriver);
        m_viewer->SetDefaultViewProj(V3d_XposYnegZpos);

        // 🔥 关键修改：将默认背景色改为黑色 (Quantity_NOC_BLACK)
        // 防止首次绘制时被白色清除缓冲区覆盖，与 CadViewWidget 中的渐变底色保持一致
        m_viewer->SetDefaultBackgroundColor(Quantity_NOC_BLACK);

        m_viewer->SetDefaultLights();
        m_viewer->SetLightOn();
    }

    // 3. 初始化上下文
    if (m_context.IsNull()) {
        m_context = new AIS_InteractiveContext(m_viewer);
        if (m_context.IsNull()) {
            qCritical() << "Failed to create AIS_InteractiveContext!";
            return false;
        }
    }

    return true;
}

void MainWindow::init3DView() {
    if (m_context.IsNull()) {
        qCritical() << "Cannot init 3D View: Context is null!";
        return;
    }

    m_viewWidget = new CadViewWidget(this);
    setCentralWidget(m_viewWidget);
    m_viewWidget->init(m_context);
}

void MainWindow::initInteractionController() {
    if (!m_viewWidget) {
        qCritical() << "Cannot init Controller: ViewWidget is null!";
        return;
    }

    m_controller = std::make_unique<InteractionController>(
        CommandSystem::instance(),
        m_viewWidget,
        this
    );

    if (!m_controller) {
        qCritical() << "Failed to create InteractionController!";
    }
}

// ============================================================================
// 其他初始化函数
// ============================================================================

void MainWindow::initConnections() {
    if (!m_viewWidget || !m_controller) {
        qWarning() << "Skipping connections: View or Controller not initialized.";
        return;
    }

    connect(m_viewWidget, &CadViewWidget::mousePressed,
        m_controller.get(), &InteractionController::onViewMousePressed);
    connect(m_viewWidget, &CadViewWidget::mouseMoved,
        m_controller.get(), &InteractionController::onViewMouseMoved);
    connect(m_viewWidget, &CadViewWidget::mouseReleased,
        m_controller.get(), &InteractionController::onViewMouseReleased);
    connect(m_viewWidget, &CadViewWidget::keyPressed,
        m_controller.get(), &InteractionController::onViewKeyPressed);

    connect(m_controller.get(), &InteractionController::statusMessage,
        this, [this](const QString& msg) {
            if (m_statusBar) m_statusBar->showMessage(msg);
        });

    connect(m_controller.get(), &InteractionController::coordinateUpdated,
        this, [this](const QString& text) {
            if (m_coordLabel) m_coordLabel->setText(text);
        });

    // Also handle click selection here to display info and enable quick selection
    connect(m_viewWidget, &CadViewWidget::mousePressed, this, [this](QMouseEvent* event){
        if (!m_viewWidget) return;
        auto ctx = m_viewWidget->getContext();
        auto view = m_viewWidget->getView();
        if (ctx.IsNull() || view.IsNull()) return;

        int sx = static_cast<int>(event->pos().x() * m_viewWidget->getDevicePixelRatio());
        int sy = static_cast<int>(event->pos().y() * m_viewWidget->getDevicePixelRatio());

        ctx->MoveTo(sx, sy, view, Standard_False);

        // Diagnostic logs: dump detected/current objects to help debug why selection returns SOLID
        const TopoDS_Shape& detectedShape = ctx->DetectedCurrentShape();
        Handle(AIS_InteractiveObject) detectedObj = ctx->DetectedCurrentObject();
        Handle(SelectMgr_EntityOwner) detectedOwner = ctx->DetectedCurrentOwner();
        qDebug() << "[Selection Debug] DetectedCurrentShape isNull:" << detectedShape.IsNull()
                 << " type:" << (detectedShape.IsNull() ? -1 : detectedShape.ShapeType());
        qDebug() << "[Selection Debug] DetectedCurrentObject isNull:" << detectedObj.IsNull()
                 << " className:" << (detectedObj.IsNull() ? QString("null") : QString::fromUtf8(detectedObj->DynamicType()->Name()));
        qDebug() << "[Selection Debug] DetectedCurrentOwner isNull:" << detectedOwner.IsNull();

        // Try to extract sub-shape from detected owners (preferred)
        TopoDS_Shape ownerFace;
        ctx->InitDetected();
        while (ctx->MoreDetected()) {
            Handle(SelectMgr_EntityOwner) owner = ctx->DetectedCurrentOwner();
            ctx->NextDetected();
            if (owner.IsNull()) continue;
#if defined(STDSELECT_BREPOWNER_FOUND)
            // Try StdSelect_BRepOwner when available
            Handle(StdSelect_BRepOwner) brepOwner = Handle(StdSelect_BRepOwner)::DownCast(owner);
            if (!brepOwner.IsNull()) {
                TopoDS_Shape sub = brepOwner->Shape();
                if (!sub.IsNull() && sub.ShapeType() == TopAbs_FACE) {
                    ownerFace = sub;
                    break;
                }
            }
#endif
            // Fallback: try selectable->AIS downcast
            Handle(SelectMgr_SelectableObject) selObj = owner->Selectable();
            if (!selObj.IsNull()) {
                // try to downcast selectable object to AIS_Shape (presentation of a sub-shape)
                Handle(AIS_Shape) ownerAis = Handle(AIS_Shape)::DownCast(selObj);
                if (!ownerAis.IsNull()) {
                    TopoDS_Shape s = ownerAis->Shape();
                    if (!s.IsNull() && s.ShapeType() == TopAbs_FACE) {
                        ownerFace = s;
                        break;
                    }
                }
            }
        }

        // build info string
        auto shapeTypeName = [](const TopAbs_ShapeEnum t)->QString {
            switch (t) {
                case TopAbs_COMPOUND: return "COMPOUND";
                case TopAbs_COMPSOLID: return "COMPSOLID";
                case TopAbs_SOLID: return "SOLID";
                case TopAbs_SHELL: return "SHELL";
                case TopAbs_FACE: return "FACE";
                case TopAbs_WIRE: return "WIRE";
                case TopAbs_EDGE: return "EDGE";
                case TopAbs_VERTEX: return "VERTEX";
                case TopAbs_SHAPE: return "SHAPE";
                default: return "UNKNOWN";
            }
        };

        QString info;
        bool any = false;

        if (!ownerFace.IsNull() && ownerFace.ShapeType() == TopAbs_FACE) {
            info += QString("Owner FACE - Faces: 1\n");
            any = true;
            // compute area and normal
            try {
                GProp_GProps props;
                BRepGProp::SurfaceProperties(ownerFace, props);
                double area = props.Mass();
                gp_Pnt centroid = props.CentreOfMass();
                // project centroid onto surface to get UV
                Handle(Geom_Surface) gs = BRep_Tool::Surface(TopoDS::Face(ownerFace));
                if (!gs.IsNull()) {
                    GeomAPI_ProjectPointOnSurf proj(centroid, gs);
                    if (proj.NbPoints() > 0) {
                        Standard_Real u, v;
                        proj.Parameters(1, u, v);
                        GeomLProp_SLProps slp(gs, u, v, 1, Precision::Confusion());
                        if (slp.IsNormalDefined()) {
                            gp_Dir n = slp.Normal();
                            info += QString("Area: %1\nNormal: %2, %3, %4\n").arg(area, 0, 'f', 3).arg(n.X(), 0, 'f', 3).arg(n.Y(), 0, 'f', 3).arg(n.Z(), 0, 'f', 3);
                        } else {
                            info += QString("Area: %1\n").arg(area, 0, 'f', 3);
                        }
                    } else {
                        info += QString("Area: %1\n").arg(area, 0, 'f', 3);
                    }
                } else {
                    info += QString("Area: %1\n").arg(props.Mass(), 0, 'f', 3);
                }
            } catch (...) {
                // ignore calculation errors
            }
            if (m_viewWidget) m_viewWidget->highlightTemporaryShape(ownerFace, Quantity_Color(1.0, 0.0, 0.0, Quantity_TOC_RGB));
        }
        else {
            // If owner traversal didn't find a face, try DetectedCurrentShape()
            const TopoDS_Shape& detShape = ctx->DetectedCurrentShape();
            if (!detShape.IsNull() && detShape.ShapeType() == TopAbs_FACE) {
                info += QString("Detected FACE - Faces: 1\n");
                any = true;
                try {
                    GProp_GProps props;
                    BRepGProp::SurfaceProperties(detShape, props);
                    double area = props.Mass();
                    gp_Pnt centroid = props.CentreOfMass();
                    Handle(Geom_Surface) gs = BRep_Tool::Surface(TopoDS::Face(detShape));
                    if (!gs.IsNull()) {
                        GeomAPI_ProjectPointOnSurf proj(centroid, gs);
                        if (proj.NbPoints() > 0) {
                            Standard_Real u, v;
                            proj.Parameters(1, u, v);
                            GeomLProp_SLProps slp(gs, u, v, 1, Precision::Confusion());
                            if (slp.IsNormalDefined()) {
                                gp_Dir n = slp.Normal();
                                info += QString("Area: %1\nNormal: %2, %3, %4\n").arg(area, 0, 'f', 3).arg(n.X(), 0, 'f', 3).arg(n.Y(), 0, 'f', 3).arg(n.Z(), 0, 'f', 3);
                            } else {
                                info += QString("Area: %1\n").arg(area, 0, 'f', 3);
                            }
                        } else {
                            info += QString("Area: %1\n").arg(area, 0, 'f', 3);
                        }
                    } else {
                        info += QString("Area: %1\n").arg(props.Mass(), 0, 'f', 3);
                    }
                } catch (...) {}
                if (m_viewWidget) m_viewWidget->highlightTemporaryShape(detShape, Quantity_Color(1.0, 0.0, 0.0, Quantity_TOC_RGB));
            }
            else {
                // fallback: perform selection (may select whole AIS_Shape depending on selection mode)
                ctx->Select(Standard_True);
                ctx->UpdateCurrentViewer();

                ctx->InitSelected();
                while (ctx->MoreSelected()) {
                    Handle(AIS_InteractiveObject) obj = ctx->SelectedInteractive();
                    ctx->NextSelected();
                    if (obj.IsNull()) continue;
                    any = true;
                    Handle(AIS_Shape) ash = Handle(AIS_Shape)::DownCast(obj);
                    if (!ash.IsNull()) {
                        TopoDS_Shape s = ash->Shape();
                        TopAbs_ShapeEnum kind = s.ShapeType();
                        int faceCount = 0;
                        for (TopExp_Explorer ex(s, TopAbs_FACE); ex.More(); ex.Next()) ++faceCount;
                        info += QString("Selected AIS_Shape - Type: %1, Faces: %2\n").arg(shapeTypeName(kind)).arg(faceCount);
                    } else {
                        info += QString("Selected interactive object (non-AIS_Shape)\n");
                    }
                }
            }
        }

        if (any) {
            if (m_statusBar) {
                m_statusBar->showMessage(info, 5000);
            } else {
                qDebug() << "Selection Info:" << info;
            }
        }
    });
}

void MainWindow::initMenuAndToolbars() {
    auto commands = CommandRegistry::instance().listCommands();

    if (commands.empty()) {
        qWarning() << "WARNING: No commands registered! Check CommandInitializer in main.cpp.";
        return;
    }

    qDebug() << "Building UI with" << commands.size() << "commands.";

    QToolBar* mainToolbar = addToolBar("Main Tools");
    mainToolbar->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    mainToolbar->setMovable(false);

    QList<QAction*> actions = CommandActionBuilder::createActions(
        commands,
        m_controller.get(),
        this
    );

    mainToolbar->addActions(actions);
}

void MainWindow::initStatusBar() {
    m_statusBar = new QStatusBar(this);
    setStatusBar(m_statusBar);

    m_coordLabel = new QLabel("WCS: 0.00, 0.00, 0.00", this);
    m_coordLabel->setMinimumWidth(200);
    m_statusBar->addWidget(m_coordLabel);
}


void MainWindow::initSnapStatusBar() {
    m_snapTool = new SnapTool();

    // Container to hold 2D and 3D groups side-by-side
    QWidget* snapWidget = new QWidget(this);
    QHBoxLayout* hlay = new QHBoxLayout(snapWidget);
    hlay->setContentsMargins(0,0,0,0);
    hlay->setSpacing(6);

    // 2D group (label + toolbar)
    QVBoxLayout* v2 = new QVBoxLayout();
    v2->setContentsMargins(0,0,0,0);
    v2->setSpacing(0);
    QLabel* lbl2 = new QLabel("2D", this);
    lbl2->setAlignment(Qt::AlignCenter);
    QToolBar* bar2d = new QToolBar("Snap2D", this);
    bar2d->setMovable(false);
    bar2d->setIconSize(QSize(16,16));
    bar2d->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);

    // 3D group (label + toolbar)
    QVBoxLayout* v3 = new QVBoxLayout();
    v3->setContentsMargins(0,0,0,0);
    v3->setSpacing(0);
    QLabel* lbl3 = new QLabel("3D", this);
    lbl3->setAlignment(Qt::AlignCenter);
    QToolBar* bar3d = new QToolBar("Snap3D", this);
    bar3d->setMovable(false);
    bar3d->setIconSize(QSize(16,16));
    bar3d->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);

    // 2D configs
    struct SnapConfig { SnapType type; QString name; QString icon; bool defaultOn; };
    std::vector<SnapConfig> configs2d = {
        {SnapType::Endpoint, "端点", ":/icons/snap_endpoint.svg", true},
        {SnapType::Midpoint, "中点", ":/icons/snap_midpoint.svg", true},
        {SnapType::Center, "圆心", ":/icons/snap_center.svg", true},
        {SnapType::Intersection, "交点", ":/icons/snap_intersection.svg", false},
        {SnapType::Perpendicular, "垂足", ":/icons/snap_perp.svg", false},
        {SnapType::Nearest, "最近点", ":/icons/snap_nearest.svg", false},
    };

    for (const auto& cfg : configs2d) {
        QAction* act = new QAction(cfg.name, this);
        act->setCheckable(true);
        act->setChecked(cfg.defaultOn);
        act->setIcon(QIcon(cfg.icon));
        act->setData(static_cast<int>(cfg.type));
        connect(act, &QAction::toggled, this, &MainWindow::updateSnapActions);
        bar2d->addAction(act);
        m_snapActions[cfg.type] = act;
    }

    // 3D configs
    std::vector<SnapConfig> configs3d = {
        {SnapType::Vertex, "Vertex", ":/icons/snap_vertex.svg", true},
        {SnapType::Edge, "Edge", ":/icons/snap_edge.svg", true},
        {SnapType::Face, "Face", ":/icons/snap_face.svg", true},
        {SnapType::Solid, "Solid", ":/icons/snap_solid.svg", false},
    };

    for (const auto& cfg : configs3d) {
        QAction* act = new QAction(cfg.name, this);
        act->setCheckable(true);
        act->setChecked(cfg.defaultOn);
        act->setIcon(QIcon(cfg.icon));
        act->setData(static_cast<int>(cfg.type));
        connect(act, &QAction::toggled, this, &MainWindow::updateSnapActions);
        bar3d->addAction(act);
        m_snapActions[cfg.type] = act;
    }

    v2->addWidget(lbl2);
    v2->addWidget(bar2d);
    v3->addWidget(lbl3);
    v3->addWidget(bar3d);

    hlay->addLayout(v2);
    hlay->addLayout(v3);

    // finally add to status bar right side
    statusBar()->addPermanentWidget(snapWidget);

    // 初始化 SnapTool 状态
    updateSnapActions();
}

void MainWindow::updateSnapActions() {
    std::vector<SnapType> enabled;
    for (auto it = m_snapActions.constBegin(); it != m_snapActions.constEnd(); ++it) {
        if (it.value() && it.value()->isChecked()) {
            enabled.push_back(it.key());
        }
    }
    if (m_snapTool) m_snapTool->setEnabledSnaps(enabled);
}