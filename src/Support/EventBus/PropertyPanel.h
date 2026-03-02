//#pragma once
//#include <QWidget>
//#include <QLabel>
//#include <QDoubleSpinBox>
//#include "Bridge/ModelController.h"
//
//class PropertyPanel : public QWidget {
//    Q_OBJECT
//public:
//    PropertyPanel(Bridge::ModelController* controller, QWidget* parent = nullptr)
//        : QWidget(parent), m_controller(controller) {
//
//        // 布局设置...
//        m_label = new QLabel("Length: 0.0");
//        // ...添加到布局
//
//        // 连接 Qt 信号
//        // 当 Controller 收到内核事件并发射信号时，这里会响应
//        connect(m_controller, &Bridge::ModelController::propertyChanged,
//            this, &PropertyPanel::onPropertyChanged);
//
//        connect(m_controller, &Bridge::ModelController::modelRefreshRequested,
//            this, &PropertyPanel::onModelRefresh);
//    }
//
//private slots:
//    void onPropertyChanged(const QString& objId, const QString& propName, double value) {
//        if (propName == "Length") {
//            m_label->setText(QString("Length: %1").arg(value));
//            // 这里可以高亮显示变化的行
//        }
//    }
//
//    void onModelRefresh() {
//        // 事务结束，进行批量重绘或重新查询数据库
//        // 这避免了每次修改都重绘界面
//    }
//
//private:
//    Bridge::ModelController* m_controller;
//    QLabel* m_label;
//};