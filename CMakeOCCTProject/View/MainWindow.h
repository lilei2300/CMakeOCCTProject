#pragma once
#include <BRepPrimAPI_MakeBox.hxx>
#include "View.h"
#include <QMainWindow>
#include <QComboBox>
#include <QStatusBar>
#include <QLabel>
#include <QActionGroup>
#include <QToolBar>
#include <vector>

class MainWindow: public QMainWindow
{
	Q_OBJECT
public:
	MainWindow(QWidget* parent = nullptr);

	~MainWindow();

	void initMenuToolbar();


	void initOCCTView();


	void setViewer(const Handle(V3d_Viewer)& theViewer) {
		myViewer = theViewer;
	}

	void initSignals();

	void test();

	void setSelectMode();

	void GlobalWireframe();


protected:
	virtual bool eventFilter(QObject* watched , QEvent* event) override;

private:
	Handle(V3d_Viewer) Viewer(const V3d_TypeOfOrientation theViewProj);

	void updateStatusBar(const std::vector<double>& aNewPos);

	// 新增：拆分 initMenuToolbar 的内部步骤
	void setupWindowProperties();
	std::vector<QAction*> buildCommandActions();
	void populateToolbarWithActions(const std::vector<QAction*>& actions);

	double _devPx;
	Handle(V3d_Viewer) myViewer;
	Handle(AIS_InteractiveContext) myContext;
	std::vector<double> myClickPos;

	View* view_occt = nullptr;
	QStatusBar* stb = nullptr;
	QLabel* lb_positionInfo = nullptr;

	QToolBar* tb_view = nullptr;
	QAction* act_test = nullptr;

	QToolBar* tb_style = nullptr;
	QActionGroup* actgp_selectMode = nullptr;
	QAction* act_selectVertex = nullptr;
	QAction* act_selectEdge = nullptr;
	QAction* act_selectFace = nullptr;
};
