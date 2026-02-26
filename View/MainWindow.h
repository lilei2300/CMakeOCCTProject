#pragma once
#include <BRepPrimAPI_MakeBox.hxx>
#include "View.h"
#include <QMainWindow>
#include <QComboBox>
#include <QStatusBar>
#include <QLabel>
#include <QActionGroup>
#include <QToolBar>
#include <QMessageBox>
#include <QKeySequence>
#include <vector>
#include <QString>
#include "CommandSystem.hpp"
#include "MyCADApplication.hpp"
#include <LinearBoxTool.h>

class MainWindow: public QMainWindow
{
    Q_OBJECT
public:
    MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

    void initMenuToolbar();
    void initOCCTView();
    void initSignals();
    
    void setViewer(const Handle(V3d_Viewer)& theViewer) {
        myViewer = theViewer;
    }

    void test();
    void setSelectMode();
    void GlobalWireframe();

private slots:
    void onInteractiveCommandTriggered(const std::string& cmdName);  // 新增
    void onToolStatusMessage(const QString& msg);                    // 新增
    void onToolFinished();                                           // 新增



protected:
    virtual bool eventFilter(QObject* watched, QEvent* event) override;

private:
    // OCCT相关
    Handle(V3d_Viewer) Viewer(const V3d_TypeOfOrientation theViewProj);
    void updateStatusBar(const std::vector<double>& aNewPos);
    
    // 菜单工具栏相关
    void setupWindowProperties();
    std::vector<QAction*> buildCommandActions();
    void populateToolbarWithActions(const std::vector<QAction*>& actions);
    void syncDocumentToAIS();


    // === 新增成员变量 ===
    LinearBoxTool* m_interactiveTool = nullptr;  // 新增：交互工具指针
    std::string m_currentInteractiveCmd;          // 新增：当前交互命令名


    
    // 命令系统
    CommandSystem myCommandSystem;
    
    // 成员变量
    double _devPx;
    Handle(V3d_Viewer) myViewer;
    Handle(AIS_InteractiveContext) myContext;
    std::vector<double> myClickPos;

    // UI组件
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