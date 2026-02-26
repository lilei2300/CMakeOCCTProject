// LinearBoxTool.h
#pragma once
#include <QObject>
#include <QPoint>
#include <QMouseEvent>   // 槽参数类型
#include <QKeyEvent>     // 槽参数类型
#include <QString>       // statusMessage 使用
#include <memory>
#include <TopoDS_Shape.hxx>
#include <gp_Pnt.hxx>
#include <AIS_Shape.hxx>

class View;
class CommandSystem;
class CreateBoxCommand;  // 前向声明

class LinearBoxTool : public QObject {
    Q_OBJECT

public:
    enum class State { Inactive, WaitingPoint1, WaitingPoint2, Finished };

    explicit LinearBoxTool(View* view, CommandSystem* cmdSystem, QObject* parent = nullptr);
    ~LinearBoxTool() override;

    void activate();
    void deactivate();
    void setBoxDimensions(double width, double height);
    State state() const { return m_state; }

signals:
    void commandFinished();
    void commandCancelled();
    void statusMessage(const QString& msg);

public slots:
    // 注意：这些槽名与 LinearBoxTool.cpp 的实现必须完全一致
    void onMousePressed(QMouseEvent* event);
    void onMouseMove(QMouseEvent* event);
    void onKeyPressed(QKeyEvent* event);

private:
    gp_Pnt pickPoint(const QPoint& screenPos);
    void updatePreview(const gp_Pnt& p1, const gp_Pnt& p2);
    void createFinalBox(const gp_Pnt& p1, const gp_Pnt& p2);
    void clearPreview();
    void finish();
    void cancelTool(); // 避免与可能的全局宏冲突

private:
    View* m_view = nullptr;
    CommandSystem* m_cmdSystem = nullptr;
    State m_state = State::Inactive;
    gp_Pnt m_point1;
    gp_Pnt m_point2;
    Handle(AIS_Shape) m_previewShape;
    double m_width = 10.0;
    double m_height = 10.0;
};