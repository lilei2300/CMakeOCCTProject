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


MainWindow::MainWindow(QWidget* parent) :
	QMainWindow(parent), 
	_devPx(devicePixelRatio())
{
	initOCCTView();//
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


//创建动作和菜单栏
void MainWindow::initMenuToolbar()
{
	//1.设置窗体属性
	setWindowTitle("LILEI-OCCWindow");
	setWindowIcon(QIcon(":/icons/icons/cad.png"));

	
	//2.创建操作
	act_hideAll = new QAction(QIcon(":/icons/icons/hideAll.png"), "hideAll", this);
	act_hide = new QAction(QIcon(":/icons/icons/hide.png"), "hide", this);
	act_fitAll = new QAction(QIcon(":/icons/icons/view-fullscreen.svg"), "fitAll", this);
	act_axo = new QAction(QIcon(":/icons/icons/view-axonometric.svg"), "axo", this);
	act_top = new QAction(QIcon(":/icons/icons/view-top.svg"), "top", this);
	act_buttom = new QAction(QIcon(":/icons/icons/view-bottom.svg"), "buttom", this);
	act_left = new QAction(QIcon(":/icons/icons/view-left.svg"), "left", this);
	act_right = new QAction(QIcon(":/icons/icons/view-right.svg"), "right", this);
	act_front = new QAction(QIcon(":/icons/icons/view-front.svg"), "front", this);
	act_back = new QAction(QIcon(":/icons/icons/view-rear.svg"), "back", this);
	act_shade = new QAction(QIcon(":/icons/icons/DrawStyleShaded.svg"), "shade", this);
	act_wireframe = new QAction(QIcon(":/icons/icons/DrawStyleWireFrame.svg"), "wireframe", this);
	act_axis = new QAction(QIcon(":/icons/icons/axis.png"), "axis", this);
	act_test = new QAction(QIcon(":/icons/icons/utilities-terminal.svg"), "test", this);

	//3.创建菜单栏，并将操作添加到菜单栏
	tb_view = new QToolBar(this);
	//tb_view->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
	addToolBar(tb_view);
	tb_view->addActions({ act_hideAll,act_hide,act_fitAll,act_axo,
	act_top,act_buttom,act_left,act_right,act_front,act_back });
	tb_view->addSeparator();
	tb_view->addActions({ act_shade,act_wireframe,act_axis,act_test });

	tb_style = new QToolBar(this);
	addToolBar(tb_style);
	addToolBarBreak();

	act_color = new QAction(QIcon(":/icons/icons/colors.svg") , "color" , this);
	act_material = new QAction(QIcon(":/icons/icons/Material.svg") , "material" , this);

	actgp_selectMode = new QActionGroup(this);
	actgp_selectMode->setExclusionPolicy(QActionGroup::ExclusionPolicy::ExclusiveOptional);
	act_selectVertex = new QAction(QIcon(":/icons/icons/vertex-selection.svg") , "selectVertex" , this);
	act_selectVertex->setCheckable(true);
	act_selectEdge = new QAction(QIcon(":/icons/icons/edge-selection.svg") , "selectEdge" , this);
	act_selectEdge->setCheckable(true);
	act_selectFace = new QAction(QIcon(":/icons/icons/face-selection.svg") , "selectFace" , this);
	act_selectFace->setCheckable(true);

	tb_style->addActions({ act_color,act_material});
	tb_style->addSeparator();
	tb_style->addActions({ act_selectVertex, act_selectEdge, act_selectFace });

	stb = new QStatusBar(this);
	this->setStatusBar(stb);
	lb_positionInfo = new QLabel(this);
	stb->addWidget(lb_positionInfo);
}


//将各个动作与槽函数连接
void MainWindow::initSignals()
{
	connect(act_hideAll , &QAction::triggered , view_occt , &View::removeAll);
	connect(act_hide , &QAction::triggered , view_occt , &View::remove);
	connect(act_fitAll , &QAction::triggered , view_occt , &View::fitAll);
	connect(act_axo , &QAction::triggered , view_occt , &View::setAxo);
	connect(act_top , &QAction::triggered , view_occt , &View::setTop);
	connect(act_buttom , &QAction::triggered , view_occt , &View::setBottom);
	connect(act_left , &QAction::triggered , view_occt , &View::setLeft);
	connect(act_right , &QAction::triggered , view_occt , &View::setRight);
	connect(act_front , &QAction::triggered , view_occt , &View::setFront);
	connect(act_back , &QAction::triggered , view_occt , &View::setBack);

	connect(act_shade , &QAction::triggered , view_occt , &View::setShading);
	connect(act_wireframe , &QAction::triggered , view_occt , &View::setWireframe);
	connect(act_axis , &QAction::triggered , view_occt , &View::setAxis);
	connect(act_test , &QAction::triggered , this , &MainWindow::test);

	connect(act_selectVertex , &QAction::triggered , this , &MainWindow::setSelectMode);
	connect(act_selectEdge , &QAction::triggered , this , &MainWindow::setSelectMode);
	connect(act_selectFace , &QAction::triggered , this , &MainWindow::setSelectMode);
}





//待删除
void MainWindow::GlobalWireframe()
{
	// 获取上下文的默认 Drawer
	Handle(Prs3d_Drawer) defaultDrawer = myContext->DefaultDrawer();
	defaultDrawer->SetFaceBoundaryDraw(true);
	defaultDrawer->SetFaceBoundaryAspect(
		new Prs3d_LineAspect(Quantity_NOC_WHITE, Aspect_TOL_SOLID, 1.0)
	);

}



//测试代码，创建一个立方体并显示
void MainWindow::test()
{
	//// 启用边界边绘制
//Handle(Prs3d_Drawer) drawer = aisBox->Attributes();
//drawer->SetFaceBoundaryDraw(true);
//drawer->SetFaceBoundaryAspect(
//	new Prs3d_LineAspect(Quantity_NOC_BLACK, Aspect_TOL_SOLID, 2.0)
//);

	//创建立方体

	//// 创建形状
	//TopoDS_Shape box = BRepPrimAPI_MakeBox(100, 200, 300);

	//// 创建 AIS 对象
	//Handle(AIS_Shape) aisBox = new AIS_Shape(box);

	//// 设置着色模式
	//aisBox->SetDisplayMode(AIS_Shaded);


	//// 显示
	//myContext->Display(aisBox, Standard_True);

	////创建圆柱体
	//TopoDS_Shape cylinder= BRepPrimAPI_MakeCylinder(50, 100).Shape();
	//// 创建 AIS 对象
	//Handle(AIS_Shape) aisBox = new AIS_Shape(cylinder);
	//// 设置着色模式
	//aisBox->SetDisplayMode(AIS_Shaded);
	//// 显示
	//myContext->Display(aisBox, Standard_True);

	////创建圆锥
	//TopoDS_Shape cone = BRepPrimAPI_MakeCone(50, 0, 100).Shape();
	//// 创建 AIS 对象
	//Handle(AIS_Shape) aisBox = new AIS_Shape(cone);
	//// 设置着色模式
	//aisBox->SetDisplayMode(AIS_Shaded);
	//// 显示
	//myContext->Display(aisBox, Standard_True);

	////创建球体
	//TopoDS_Shape sphere = BRepPrimAPI_MakeSphere(200).Shape();
	//// 创建 AIS 对象
	//Handle(AIS_Shape) aisBox = new AIS_Shape(sphere);

	//// 显示
	//myContext->Display(aisBox, Standard_True);
	//myContext->SetDisplayMode(aisBox, AIS_Shaded, Standard_True);

	////创建圆环
	//TopoDS_Shape torus = BRepPrimAPI_MakeTorus(100, 30).Shape();
	//// 创建 AIS 对象
	//Handle(AIS_Shape) aisBox = new AIS_Shape(torus);
	//// 设置着色模式
	//aisBox->SetDisplayMode(AIS_Shaded);
	//// 显示
	//myContext->Display(aisBox, Standard_True);

	//// 1. 创建楔形体
	//TopoDS_Shape wedge = BRepPrimAPI_MakeWedge(100.0, 60.0, 80.0, 20.0, 10.0, 40.0,20).Shape();

	//// 2. 检查是否有效
	//if (wedge.IsNull()) {
	//	// 错误处理
	//	return;
	//}

	//// 3. 创建 AIS 对象
	//Handle(AIS_Shape) aisWedge = new AIS_Shape(wedge);

	//// 4. 设置颜色（可选）
	//aisWedge->SetColor(Quantity_NOC_ORANGE);
	//// 设置着色模式
	//aisWedge->SetDisplayMode(AIS_Shaded);

	//// 5. 以着色模式显示
	//myContext->Display(aisWedge, Standard_True);


	//创建旋转体
	// 1. 定义轮廓点（在 Y-Z 平面，X=0）
	gp_Pnt p1(0, 0, 0);
	gp_Pnt p2(0, 50, 0);
	gp_Pnt p3(0, 60, 20);
	gp_Pnt p4(0, 50, 40);
	gp_Pnt p5(0, 0, 40);

	// 2. 创建边（Edges）
	TopoDS_Edge e1 = BRepBuilderAPI_MakeEdge(p1, p2);
	TopoDS_Edge e2 = BRepBuilderAPI_MakeEdge(p2, p3);
	TopoDS_Edge e3 = BRepBuilderAPI_MakeEdge(p3, p4);
	TopoDS_Edge e4 = BRepBuilderAPI_MakeEdge(p4, p5);
	TopoDS_Edge e5 = BRepBuilderAPI_MakeEdge(p5, p1); // 闭合

	// 3. 组合成 Wire
	BRepBuilderAPI_MakeWire mkWire;
	mkWire.Add(e1); mkWire.Add(e2); mkWire.Add(e3); mkWire.Add(e4); mkWire.Add(e5);
	TopoDS_Wire profile = mkWire.Wire();

	// 4. 定义旋转轴：绕 Z 轴（通过原点）
	gp_Ax1 axis(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));

	// 5. 创建旋转体（默认 2π 弧度 = 360°）
	TopoDS_Shape revolShape = BRepPrimAPI_MakeRevol(profile, axis).Shape();

	// 6. 检查是否成功
	if (revolShape.IsNull()) {
		// 错误处理
		return;
	}

	// 7. 显示（着色模式）
	Handle(AIS_Shape) aisRevol = new AIS_Shape(revolShape);
	aisRevol->SetColor(Quantity_NOC_SKYBLUE);
	aisRevol->SetDisplayMode(AIS_Shaded);
	myContext->Display(aisRevol, AIS_Shaded);





}

//void MainWindow::MakeCylinder()
//{
//	Handle(Geom_Circle) circle = GC_MakeCircle(gp_Ax2(), 50).Value();
//	TopoDS_Shape cylinder = BRepPrimAPI_MakeCylinder(circle, 100).Shape();
//	// 创建 AIS 对象
//	Handle(AIS_Shape) aisBox = new AIS_Shape(box);
//
//	// 设置着色模式
//	aisBox->SetDisplayMode(AIS_Shaded);
//	// 显示
//	myContext->Display(aisBox, Standard_True);
//}
//}vc 
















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

//重要：属于OCCT与Qt集成的关键代码
Handle(V3d_Viewer) MainWindow::Viewer(const V3d_TypeOfOrientation theViewProj)
{
	//声明图形驱动的静态句柄
	static Handle(Graphic3d_GraphicDriver) aGraphicDriver;
	if (aGraphicDriver.IsNull()) {
		Handle(Aspect_DisplayConnection) connection;
		aGraphicDriver = new OpenGl_GraphicDriver(connection, true); // true = use system buffer
	} 
	//创建查看器绑定图形驱动
	Handle(V3d_Viewer) aViewer = new V3d_Viewer(aGraphicDriver);
	aViewer->SetDefaultViewProj(theViewProj);
	//配置初始
	aViewer->SetDefaultBackgroundColor(Quantity_NOC_WHITE);
	aViewer->SetDefaultLights();
	aViewer->SetLightOn();


	//抗锯齿？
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


	// 同上
	//gp_Pnt2d ConvertedPointOnPlane = ProjLib::Project(plnAt , worldPnt);
	//gp_Pnt position1 = ElSLib::Value(ConvertedPointOnPlane.X() , ConvertedPointOnPlane.Y() , plnAt);
	//QString positionInfo1 = QString("Position: %0, %1, %2").arg(position1.X()).arg(position1.Y()).arg(position1.Z());

	//QString screenPntInfo = QString("Screen: %0, %1").arg(XScreen).arg(YScreen);
	//QString worldPntInfo = QString("World: %0, %1, %2").arg(x).arg(y).arg(z);
	//QString eyePntInfo = QString("Eye: %0, %1, %2").arg(xEye).arg(yEye).arg(zEye);
	//QString atPntInfo = QString("At: %0, %1, %2").arg(xAt).arg(yAt).arg(zAt);
	QString positionInfo = QString("WCS: %0, %1, %2").arg(position.X()).arg(position.Y()).arg(position.Z());
	//QString info = screenPntInfo + "  "  + positionInfo;
	lb_positionInfo->setText(positionInfo);
}


