#include "MainWindow.h"
#include <GeomAPI_ProjectPointOnSurf.hxx>
#include <Geom_Plane.hxx>
#include <BRepMesh_IncrementalMesh.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepPrimAPI_MakeCone.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>
#include <BRepPrimAPI_MakeTorus.hxx>
#include <BRepPrimAPI_MakeWedge.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepPrimAPI_MakeRevol.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <Params.hpp>
#include <CommandRegistry.hpp>
#include "ICommand.hpp"
#include "CreateBoxCommand.hpp"
#include <CommandsRegistrar.hpp>
#include <warning.h>
#include <QMessageBox>
#include <QKeySequence>
#include <vector>
#include <QString>

MainWindow::MainWindow(QWidget* parent) :
	QMainWindow(parent),
	_devPx(devicePixelRatio())
{
	// 显式注册所有命令（避免静态初始化顺序问题）
	RegisterAllCommands();

	initOCCTView();

	initMenuToolbar();

	initSignals();
}

MainWindow::~MainWindow()
{
}


//OCCT 3D 视图在 Qt 中的初始化
void MainWindow::initOCCTView()
{
	myViewer = Viewer(V3d_XposYnegZpos);
	myContext = new AIS_InteractiveContext(myViewer);
	view_occt = new View(myContext, this);
	view_occt->installEventFilter(this);
	setCentralWidget(view_occt);
}


// 创建动作和菜单栏（现在只按序调用三个独立步骤）
void MainWindow::initMenuToolbar()
{
	setupWindowProperties();

	auto actions = buildCommandActions();

	populateToolbarWithActions(actions);

	// 以下保留或重建原有选择工具条/状态栏
	tb_style = new QToolBar(this);
	addToolBar(tb_style);
	addToolBarBreak();
	actgp_selectMode = new QActionGroup(this);
	actgp_selectMode->setExclusionPolicy(QActionGroup::ExclusionPolicy::ExclusiveOptional);
	act_selectVertex = new QAction(QIcon(":/icons/icons/vertex-selection.svg") , "selectVertex" , this);
	act_selectVertex->setCheckable(true);
	act_selectEdge = new QAction(QIcon(":/icons/icons/edge-selection.svg") , "selectEdge" , this);
	act_selectEdge->setCheckable(true);
	act_selectFace = new QAction(QIcon(":/icons/icons/face-selection.svg") , "selectFace" , this);
	act_selectFace->setCheckable(true);

	tb_style->addSeparator();
	tb_style->addActions({ act_selectVertex, act_selectEdge, act_selectFace });

	stb = new QStatusBar(this);
	this->setStatusBar(stb);
	lb_positionInfo = new QLabel(this);
	stb->addWidget(lb_positionInfo);
}


// 将各个动作与槽函数连接
void MainWindow::initSignals()
{
	// 仅在 action 已创建时才连接，避免 null 指针导致崩溃
	if (act_test) {
		connect(act_test , &QAction::triggered , this , &MainWindow::test);
	}

	if (act_selectVertex) {
		connect(act_selectVertex , &QAction::triggered , this , &MainWindow::setSelectMode);
	}
	if (act_selectEdge) {
		connect(act_selectEdge , &QAction::triggered , this , &MainWindow::setSelectMode);
	}
	if (act_selectFace) {
		connect(act_selectFace , &QAction::triggered , this , &MainWindow::setSelectMode);
	}
}


// 待删除
void MainWindow::GlobalWireframe()
{
	// 获取上下文的默认 Drawer
	Handle(Prs3d_Drawer) defaultDrawer = myContext->DefaultDrawer();
	defaultDrawer->SetFaceBoundaryDraw(true);
	defaultDrawer->SetFaceBoundaryAspect(
		new Prs3d_LineAspect(Quantity_NOC_WHITE, Aspect_TOL_SOLID, 1.0)
	);
}


// 测试代码，创建一个立方体并显示
void MainWindow::test()
{
	Params params;
	params.set("dx", 100.0);
	params.set("dy", 200.0);
	params.set("dz", 300.0);

	// 调用后立即刷新视图并缩放到可见
	try {
		auto cmd = CommandRegistry::instance().createCommandInstance("CreateBox", params);
		if (!cmd) {
			QMessageBox::warning(this, "Error", "CreateBox command not found");
			return;
		}
		cmd->execute();
		Handle(AIS_Shape) aisBox = new AIS_Shape(cmd->resultShape());
		aisBox->SetDisplayMode(AIS_Shaded);
		myContext->Display(aisBox, Standard_True);
		// 强制更新并视口适配
		myContext->UpdateCurrentViewer();
		view_occt->getView()->FitAll();
	} catch (const std::exception& e) {
		QMessageBox::critical(this, "Command error", e.what());
	}
}


// 将选择行为切换逻辑保持不变
void MainWindow::setSelectMode()
{
	bool checkVertex = act_selectVertex->isChecked();
	bool checkEdge = act_selectEdge->isChecked();
	bool checkFace = act_selectFace->isChecked();

	myContext->Deactivate();
	if (checkVertex && !checkEdge && !checkFace)
	{
		myContext->Activate(AIS_Shape::SelectionMode(TopAbs_VERTEX));
	}
	else if (!checkVertex && checkEdge && !checkFace)
	{
		myContext->Activate(AIS_Shape::SelectionMode(TopAbs_EDGE));
	}
	else if (!checkVertex && !checkEdge && checkFace)
	{
		myContext->Activate(AIS_Shape::SelectionMode(TopAbs_FACE));
	}
	else if (checkVertex && checkEdge && !checkFace)
	{
		myContext->Activate(AIS_Shape::SelectionMode(TopAbs_VERTEX));
		myContext->Activate(AIS_Shape::SelectionMode(TopAbs_EDGE));
	}
	else if (checkVertex && !checkEdge && checkFace)
	{
		myContext->Activate(AIS_Shape::SelectionMode(TopAbs_VERTEX));
		myContext->Activate(AIS_Shape::SelectionMode(TopAbs_FACE));
	}
	else if (!checkVertex && checkEdge && checkFace)
	{
		myContext->Activate(AIS_Shape::SelectionMode(TopAbs_EDGE));
		myContext->Activate(AIS_Shape::SelectionMode(TopAbs_FACE));
	}
	else if (checkVertex && checkEdge && checkFace)
	{
		myContext->Activate(AIS_Shape::SelectionMode(TopAbs_VERTEX));
		myContext->Activate(AIS_Shape::SelectionMode(TopAbs_EDGE));
		myContext->Activate(AIS_Shape::SelectionMode(TopAbs_FACE));
	}
	else
	{
		myContext->Activate(0);
	}
}

bool MainWindow::eventFilter(QObject* watched , QEvent* event)
{
	if (event->type() == QEvent::MouseMove)
	{
		QMouseEvent* theEvent = static_cast<QMouseEvent*>(event);
		Qt::MouseButtons aMouseButtons = theEvent->buttons();
		myClickPos = { _devPx * theEvent->pos().x() , _devPx * theEvent->pos().y() };
		updateStatusBar(myClickPos);
	}

	return QMainWindow::eventFilter(watched , event);
}

// 重要：属于OCCT与Qt集成的关键代码
Handle(V3d_Viewer) MainWindow::Viewer(const V3d_TypeOfOrientation theViewProj)
{
	// 声明图形驱动的静态句柄
	static Handle(Graphic3d_GraphicDriver) aGraphicDriver;
	if (aGraphicDriver.IsNull()) {
		Handle(Aspect_DisplayConnection) connection;
		aGraphicDriver = new OpenGl_GraphicDriver(connection, true); // true = use system buffer
	}
	// 创建查看器绑定图形驱动
	Handle(V3d_Viewer) aViewer = new V3d_Viewer(aGraphicDriver);
	aViewer->SetDefaultViewProj(theViewProj);
	// 配置初始
	aViewer->SetDefaultBackgroundColor(Quantity_NOC_WHITE);
	aViewer->SetDefaultLights();
	aViewer->SetLightOn();
	return aViewer;
}

void MainWindow::updateStatusBar(const std::vector<double>& aNewPos)
{
	double XScreen = aNewPos[0];
	double YScreen = aNewPos[1];

	double x , y , z;
	view_occt->getView()->Convert(XScreen , YScreen , x , y , z);
	gp_Pnt worldPnt = gp_Pnt(x , y , z);

	double xEye , yEye , zEye , xAt , yAt , zAt;
	view_occt->getView()->Eye(xEye , yEye , zEye);
	view_occt->getView()->At(xAt , yAt , zAt);
	gp_Pnt eyePoint(xEye , yEye , zEye);
	gp_Pnt atPoint(xAt , yAt , zAt);

	gp_Dir eyeDir(gp_Vec(eyePoint , atPoint));
	gp_Pln plnAt = gp_Pln(atPoint , eyeDir);

	Handle(Geom_Plane) geoPlane = new Geom_Plane(plnAt);
	GeomAPI_ProjectPointOnSurf project(worldPnt , geoPlane);
	gp_Pnt position = project.NearestPoint();

	QString positionInfo = QString("WCS: %0, %1, %2").arg(position.X()).arg(position.Y()).arg(position.Z());
	lb_positionInfo->setText(positionInfo);
}



// 1) 窗口基础属性与工具栏创建（保持简洁）
void MainWindow::setupWindowProperties()
{
	setWindowTitle("LILEI-OCCWindow");
	setWindowIcon(QIcon(":/icons/icons/cad.png"));

	// 如果 tb_view 尚未创建，则创建
	if (!tb_view) {
		tb_view = new QToolBar(this);
		tb_view->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
		addToolBar(tb_view);
	}
	tb_view->addSeparator();

	// 创建一个用于测试的 action（确保 initSignals 的连接有对象）
	if (!act_test) {
		act_test = new QAction(QIcon(":/icons/icons/utilities-terminal.svg"), "test", this);
		tb_view->addAction(act_test);
	}
}

// 2) 从注册表构建 QAction 列表
//    每个 QAction 绑定创建/执行命令的通用 lambda（参数示例）
std::vector<QAction*> MainWindow::buildCommandActions()
{
	std::vector<QAction*> out;
	auto list = CommandRegistry::instance().listCommands();
	out.reserve(list.size());

	for (const auto& kv : list) {
		const std::string& cmdName = kv.first;
		const CommandMeta& meta = kv.second;
		QString text = QString::fromStdString(meta.displayName.empty() ? cmdName : meta.displayName);
		QAction* a = nullptr;
		if (!meta.iconPath.empty()) {
			a = new QAction(QIcon(QString::fromStdString(meta.iconPath)), text, this);
		} else {
			a = new QAction(text, this);
		}
		if (!meta.shortcut.empty()) {
			a->setShortcut(QKeySequence(QString::fromStdString(meta.shortcut)));
		}
		a->setCheckable(meta.checkable);
		a->setToolTip(QString::fromStdString(meta.tooltip));
		a->setProperty("cmdName", QString::fromStdString(cmdName));

		// 绑定通用触发行为
		connect(a, &QAction::triggered, this, [this, cmdName]() {
			Params params;
			// TODO: 用更好的方式为每个命令填充参数（参数对话框 / 命令描述）
			params.set("dx", 100.0);
			params.set("dy", 200.0);
			params.set("dz", 300.0);

			auto cmd = CommandRegistry::instance().createCommandInstance(cmdName, params);
			if (!cmd) {
				QMessageBox::warning(this, "Error", "Command not found: " + QString::fromStdString(cmdName));
				return;
			}
			try {
				cmd->execute();
				auto shape = cmd->resultShape();
				Handle(AIS_Shape) ais = new AIS_Shape(shape);
				ais->SetDisplayMode(AIS_Shaded);
				myContext->Display(ais, Standard_True);
				myContext->UpdateCurrentViewer();
				view_occt->getView()->FitAll();
			} catch (const std::exception& e) {
				QMessageBox::critical(this, "Command error", e.what());
			}
		});

		out.push_back(a);
	}

	return out;
}

// 3) 将 QAction 集合加入工具栏
void MainWindow::populateToolbarWithActions(const std::vector<QAction*>& actions)
{
	if (!tb_view) return;

	for (QAction* a : actions) {
		tb_view->addAction(a);
	}
}


