#pragma once

#include <QObject>
#include <QString>
#include <string>
#include <memory>
#include <algorithm> // std::min/max
#include "Params.hpp"

// OCCT 核心类型（值成员或 Handle 成员需要完整定义）
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>
#include <gp_Dir.hxx>
#include <gp_Ax2.hxx>
#include <TopoDS_Shape.hxx>
#include <AIS_Shape.hxx>
#include <Precision.hxx>

// Qt
#include <QPoint>
#include <QTimer> // 新增：用于节流预览刷新

// 前向声明（轻量级）
class CadViewWidget;
class CommandSystem;
class QMouseEvent;
class QKeyEvent;
class SnapTool;

class InteractionController : public QObject {
    Q_OBJECT

public:
    explicit InteractionController(CommandSystem& cmdSys, CadViewWidget* view, QObject* parent = nullptr);
    ~InteractionController() override;

    void startInteractiveCommand(const std::string& cmdName);
    void executeCommand(const std::string& cmdName, const Params& params = Params());

signals:
    void statusMessage(const QString& msg);
    void coordinateUpdated(const QString& wcsText);
    void commandFinished();

public slots:
    void onViewMousePressed(QMouseEvent* event);
    void onViewMouseMoved(QMouseEvent* event);
    void onViewMouseReleased(QMouseEvent* event);
    void onViewKeyPressed(QKeyEvent* event);

private slots:
    void onPreviewTimerTimeout(); // 定时器回调：统一刷新预览

private:
    // 调度与事件处理
    void handleMousePressedForCurrentCommand(const gp_Pnt& worldPoint);
    void handleMouseMovedForCurrentCommand(const gp_Pnt& worldPoint);

    // CreateBox
    void startBoxInteraction();
    void updateBoxPreview(const gp_Pnt& currentPoint);
    void finishBoxInteraction(const gp_Pnt& endPoint);

    // CreatePipe
    void startPipeInteraction();
    void updatePipePreview(const gp_Pnt& currentPoint);
    void finishPipeInteraction(const gp_Pnt& endPoint);

    // 投影/拾取：两个重载，cpp 中都有实现
    gp_Pnt pickPoint(const QPoint& screenPos, const gp_Pnt& refPoint);
    gp_Pnt pickPoint(const QPoint& screenPos);

    // 备用/显示用（cpp 中保留）：把 screenToPoint 声明也放在头里，避免 “不是成员” 错误
    gp_Pnt screenToPoint(const QPoint& screenPos);

    QString calculateWorldCoordinates(const QPoint& screenPos);
    void updateSelection(const QPoint& pos);

    // 预览管理
    void clearPreview();
    void displayPreviewShape(const TopoDS_Shape& shape);

    // 成员
    CommandSystem& m_cmdSystem;
    CadViewWidget* m_view = nullptr;

    std::string m_currentInteractiveCommand;
    bool m_isInteracting = false;
    int m_interactionStep = 0;

    gp_Pnt m_startPoint;
    Params m_interactiveParams;

    Handle(AIS_Shape) m_previewShape;

    // temporary AIS shape used to highlight selected sub-face
    Handle(AIS_Shape) m_tempSelectionAIS;

    // selection state is managed inside the implementation file to avoid moc parsing issues

    // 预览刷新节流器
    QTimer* m_previewUpdateTimer = nullptr;

    // Snap tool pointer
    SnapTool* m_snapTool = nullptr;
};