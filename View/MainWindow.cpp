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
	#include <CommandSystem.hpp>
	#include <warning.h>
	#include <QMessageBox>
	#include <QKeySequence>
	#include <vector>
	#include <QString>
	#include "CommandInitializer.hpp"
	#include "MyCADApplication.hpp"
	#include "SyncDocumentToAISCommand.hpp"
	#include <TNaming_NamedShape.hxx>
	#include <TDF_ChildIterator.hxx>
	#include <TDocStd_Document.hxx>
	#include <OpenGl_GraphicDriver.hxx>
	#include <Aspect_DisplayConnection.hxx>
	#include <TopExp_Explorer.hxx>
	#include <TopAbs_ShapeEnum.hxx>

	MainWindow::MainWindow(QWidget* parent) :
		QMainWindow(parent),
		_devPx(devicePixelRatio()), 
		m_interactiveTool(nullptr)
	{
		// 显式注册所有命令（避免静态初始化顺序问题）
		InitializeCommands();

		auto& app = MyCADApplication::instance();
		app.createNewDocument(); // ← 文档由 Application 管理

		// 先初始化视图与工具栏（保证 view_occt 已存在）
		initOCCTView();
		initMenuToolbar();

		// === 提前创建交互工具（必须在 initSignals 之前） ===
		m_interactiveTool = new LinearBoxTool(view_occt, &myCommandSystem, this);
		// 连接工具发出的状态/完成信号到主窗口
		connect(m_interactiveTool, &LinearBoxTool::statusMessage,
			this, &MainWindow::onToolStatusMessage);
		connect(m_interactiveTool, &LinearBoxTool::commandFinished,
			this, &MainWindow::onToolFinished);
		connect(m_interactiveTool, &LinearBoxTool::commandCancelled,
			this, &MainWindow::onToolFinished);
		// ====================

		// 现在初始化其余信号连接（会把 view_occt 的信号连接到已创建的交互工具）
		initSignals();
	}

	MainWindow::~MainWindow()
	{
	}


	// OCCT 3D 视图初始化
	void MainWindow::initOCCTView()
	{
		myViewer = Viewer(V3d_XposYnegZpos);
		myContext = new AIS_InteractiveContext(myViewer);
		view_occt = new View(myContext, this);
		view_occt->installEventFilter(this);
		setCentralWidget(view_occt);
	}

	// 菜单/工具条创建
	void MainWindow::initMenuToolbar()
	{
		setupWindowProperties();

		auto actions = buildCommandActions();
		populateToolbarWithActions(actions);

		// 选择工具条和状态栏
		tb_style = new QToolBar(this);
		addToolBar(tb_style);
		addToolBarBreak();
		actgp_selectMode = new QActionGroup(this);
		actgp_selectMode->setExclusionPolicy(QActionGroup::ExclusionPolicy::ExclusiveOptional);
		act_selectVertex = new QAction(QIcon(":/icons/icons/vertex-selection.svg"), "selectVertex", this);
		act_selectVertex->setCheckable(true);
		act_selectEdge = new QAction(QIcon(":/icons/icons/edge-selection.svg"), "selectEdge", this);
		act_selectEdge->setCheckable(true);
		act_selectFace = new QAction(QIcon(":/icons/icons/face-selection.svg"), "selectFace", this);
		act_selectFace->setCheckable(true);

		tb_style->addSeparator();
		tb_style->addActions({ act_selectVertex, act_selectEdge, act_selectFace });

		stb = new QStatusBar(this);
		setStatusBar(stb);
		lb_positionInfo = new QLabel(this);
		stb->addWidget(lb_positionInfo);
	}

	// 连接信号槽
	void MainWindow::initSignals()
	{
		if (act_selectVertex) {
			connect(act_selectVertex, &QAction::triggered, this, &MainWindow::setSelectMode);
		}
		if (act_selectEdge) {
			connect(act_selectEdge, &QAction::triggered, this, &MainWindow::setSelectMode);
		}
		if (act_selectFace) {
			connect(act_selectFace, &QAction::triggered, this, &MainWindow::setSelectMode);
		}

		// View 事件转发到交互工具
		if (view_occt && m_interactiveTool) {
			connect(view_occt, &View::mouseMoveSignal, m_interactiveTool, &LinearBoxTool::onMouseMove);
			connect(view_occt, &View::keyPressSignal, m_interactiveTool, &LinearBoxTool::onKeyPressed);
			connect(view_occt, &View::mousePressSignal, m_interactiveTool, &LinearBoxTool::onMousePressed);
		}
	}

	void MainWindow::setSelectMode()
	{
		bool checkVertex = act_selectVertex ? act_selectVertex->isChecked() : false;
		bool checkEdge = act_selectEdge ? act_selectEdge->isChecked() : false;
		bool checkFace = act_selectFace ? act_selectFace->isChecked() : false;

		if (myContext) myContext->Deactivate();

		if (checkVertex && !checkEdge && !checkFace) {
			myContext->Activate(AIS_Shape::SelectionMode(TopAbs_VERTEX));
		}
		else if (!checkVertex && checkEdge && !checkFace) {
			myContext->Activate(AIS_Shape::SelectionMode(TopAbs_EDGE));
		}
		else if (!checkVertex && !checkEdge && checkFace) {
			myContext->Activate(AIS_Shape::SelectionMode(TopAbs_FACE));
		}
		else if (checkVertex && checkEdge && !checkFace) {
			myContext->Activate(AIS_Shape::SelectionMode(TopAbs_VERTEX));
			myContext->Activate(AIS_Shape::SelectionMode(TopAbs_EDGE));
		}
		else if (checkVertex && !checkEdge && checkFace) {
			myContext->Activate(AIS_Shape::SelectionMode(TopAbs_VERTEX));
			myContext->Activate(AIS_Shape::SelectionMode(TopAbs_FACE));
		}
		else if (!checkVertex && checkEdge && checkFace) {
			myContext->Activate(AIS_Shape::SelectionMode(TopAbs_EDGE));
			myContext->Activate(AIS_Shape::SelectionMode(TopAbs_FACE));
		}
		else if (checkVertex && checkEdge && checkFace) {
			myContext->Activate(AIS_Shape::SelectionMode(TopAbs_VERTEX));
			myContext->Activate(AIS_Shape::SelectionMode(TopAbs_EDGE));
			myContext->Activate(AIS_Shape::SelectionMode(TopAbs_FACE));
		}
		else {
			if (myContext) myContext->Activate(0);
		}
	}

	bool MainWindow::eventFilter(QObject* watched, QEvent* event)
	{
		if (event->type() == QEvent::MouseMove) {
			QMouseEvent* theEvent = static_cast<QMouseEvent*>(event);
			myClickPos = { _devPx * theEvent->pos().x(), _devPx * theEvent->pos().y() };
			updateStatusBar(myClickPos);
		}
		else if (event->type() == QEvent::MouseButtonPress) {
			QMouseEvent* theEvent = static_cast<QMouseEvent*>(event);
			if (theEvent->button() == Qt::LeftButton) {
				// Perform AIS selection at clicked pixel
				if (myContext && view_occt && view_occt->getView()) {
					int sx = static_cast<int>(_devPx * theEvent->pos().x());
					int sy = static_cast<int>(_devPx * theEvent->pos().y());
					myContext->MoveTo(sx, sy, view_occt->getView(), Standard_False);
					myContext->Select(Standard_True);
					myContext->UpdateCurrentViewer();
					// Collect selection info and show dialog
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
					// check selected interactive objects
					myContext->InitSelected();
					bool any = false;
					while (myContext->MoreSelected()) {
						Handle(AIS_InteractiveObject) obj = myContext->SelectedInteractive();
						myContext->NextSelected();
						if (obj.IsNull()) continue;
						any = true;
						Handle(AIS_Shape) ash = Handle(AIS_Shape)::DownCast(obj);
						if (!ash.IsNull()) {
							TopoDS_Shape s = ash->Shape();
							TopAbs_ShapeEnum kind = s.ShapeType();
							int faceCount = 0;
							for (TopExp_Explorer ex(s, TopAbs_FACE); ex.More(); ex.Next()) ++faceCount;
							info += QString("Selected AIS_Shape - Type: %1, Faces: %2\n").arg(shapeTypeName(kind)).arg(faceCount);
						}
						else {
							info += QString("Selected interactive object (non-AIS_Shape)\n");
						}
					}

					// if nothing in selected list, try detected current shape
					if (!any) {
						const TopoDS_Shape& det = myContext->DetectedCurrentShape();
						if (!det.IsNull()) {
							TopAbs_ShapeEnum kind = det.ShapeType();
							int faceCount = 0;
							for (TopExp_Explorer ex(det, TopAbs_FACE); ex.More(); ex.Next()) ++faceCount;
							info += QString("Detected shape - Type: %1, Faces: %2\n").arg(shapeTypeName(kind)).arg(faceCount);
							any = true;
						}
					}

					if (any) {
						QMessageBox::information(this, "Selection Info", info);
					}
				}
			}
		}
		return QMainWindow::eventFilter(watched, event);
	}

	// Viewer 实现（创建 GraphicDriver + Viewer）
	Handle(V3d_Viewer) MainWindow::Viewer(const V3d_TypeOfOrientation theViewProj)
	{
		static Handle(Graphic3d_GraphicDriver) aGraphicDriver;
		if (aGraphicDriver.IsNull()) {
			Handle(Aspect_DisplayConnection) connection;
			aGraphicDriver = new OpenGl_GraphicDriver(connection, true);
		}
		Handle(V3d_Viewer) aViewer = new V3d_Viewer(aGraphicDriver);
		aViewer->SetDefaultViewProj(theViewProj);
		aViewer->SetDefaultBackgroundColor(Quantity_NOC_WHITE);
		aViewer->SetDefaultLights();
		aViewer->SetLightOn();
		return aViewer;
	}

	void MainWindow::updateStatusBar(const std::vector<double>& aNewPos)
	{
		if (aNewPos.size() < 2 || !view_occt) return;

		double XScreen = aNewPos[0];
		double YScreen = aNewPos[1];

		double x = 0.0, y = 0.0, z = 0.0;
		view_occt->getView()->Convert(XScreen, YScreen, x, y, z);
		gp_Pnt worldPnt = gp_Pnt(x, y, z);

		double xEye = 0.0, yEye = 0.0, zEye = 0.0;
		double xAt = 0.0, yAt = 0.0, zAt = 0.0;
		view_occt->getView()->Eye(xEye, yEye, zEye);
		view_occt->getView()->At(xAt, yAt, zAt);
		gp_Pnt eyePoint(xEye, yEye, zEye);
		gp_Pnt atPoint(xAt, yAt, zAt);

		gp_Dir eyeDir(gp_Vec(eyePoint, atPoint));
		gp_Pln plnAt = gp_Pln(atPoint, eyeDir);

		Handle(Geom_Plane) geoPlane = new Geom_Plane(plnAt);
		GeomAPI_ProjectPointOnSurf project(worldPnt, geoPlane);
		gp_Pnt position = project.NearestPoint();

		if (lb_positionInfo) {
			QString positionInfo = QString("WCS: %0, %1, %2").arg(position.X()).arg(position.Y()).arg(position.Z());
			lb_positionInfo->setText(positionInfo);
		}
	}

	void MainWindow::setupWindowProperties()
	{
		setWindowTitle("LILEI-OCCWindow");
		setWindowIcon(QIcon(":/icons/icons/cad.png"));

		if (!tb_view) {
			tb_view = new QToolBar(this);
			tb_view->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
			addToolBar(tb_view);
		}
		tb_view->addSeparator();
	}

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

			connect(a, &QAction::triggered, this, [this, cmdName, meta]() {
				if (cmdName == "CreateBox" || cmdName == "LinearBox") {
					onInteractiveCommandTriggered(cmdName);
				}
				else {
					Params params;
					params.set("dx", 100.0);
					params.set("dy", 200.0);
					params.set("dz", 300.0);

					auto& app = MyCADApplication::instance();
					Handle(TDocStd_Document) doc = app.activeDocument();
					if (doc.IsNull()) {
						QMessageBox::warning(this, "Error", "No active OCAF document.");
						return;
					}

					auto cmd = CommandRegistry::instance().createCommandInstance(cmdName);
					if (!cmd) {
						QMessageBox::warning(this, "Error", "Command not found: " + QString::fromStdString(cmdName));
						return;
					}

					cmd->bindDocument(doc);
				 cmd->setParams(params);

					try {
						if (!cmd->execute()) {
							QMessageBox::warning(this, "Error", "Command execution failed");
							return;
						}
						syncDocumentToAIS();
					}
					catch (const std::exception& e) {
						QMessageBox::critical(this, "Exception during command", e.what());
						return;
					}

					if (myContext) myContext->UpdateCurrentViewer();
					if (view_occt && view_occt->getView()) view_occt->getView()->FitAll();
				}
			});

			out.push_back(a);
		}

		return out;
	}

	void MainWindow::populateToolbarWithActions(const std::vector<QAction*>& actions)
	{
		if (!tb_view) return;
		for (QAction* a : actions) {
			tb_view->addAction(a);
		}
	}

	void MainWindow::syncDocumentToAIS()
	{
		auto& app = MyCADApplication::instance();
		Handle(TDocStd_Document) doc = app.activeDocument();
		if (doc.IsNull() || !myContext) return;

		myContext->RemoveAll(Standard_False);

		TDF_ChildIterator it(doc->Main());
		while (it.More()) {
			TDF_Label label = it.Value();

			Handle(TNaming_NamedShape) namedShape;
			if (label.FindAttribute(TNaming_NamedShape::GetID(), namedShape)) {
				TopoDS_Shape shape = namedShape->Get();
				if (!shape.IsNull()) {
					Handle(AIS_Shape) aisShape = new AIS_Shape(shape);
					aisShape->SetDisplayMode(AIS_Shaded);
					myContext->Display(aisShape, Standard_False);
				}
			}
			it.Next();
		}

		myContext->UpdateCurrentViewer();
	}

	void MainWindow::onInteractiveCommandTriggered(const std::string& cmdName)
	{
		// 不在此处强制要求活动文档，交互仅在最终执行时写入文档
		// 保证 view 获取焦点（接收键盘事件）
		if (view_occt) view_occt->setFocus();

		// 记录当前命令名
		m_currentInteractiveCmd = cmdName;

		// 激活交互工具（若存在）
		if (m_interactiveTool) {
			m_interactiveTool->activate();
		}

		// 临时禁用选择模式（避免交互冲突）
		if (myContext) {
			myContext->Deactivate();
		}
	}

	void MainWindow::onToolStatusMessage(const QString& msg)
	{
		if (stb) {
			stb->showMessage(msg, 5000);
		}
	}

	void MainWindow::onToolFinished()
	{
		setSelectMode();
		syncDocumentToAIS();

		if (myContext) myContext->UpdateCurrentViewer();
		if (view_occt && view_occt->getView()) view_occt->getView()->FitAll();

		if (stb) stb->showMessage("Command completed", 2000);
	}