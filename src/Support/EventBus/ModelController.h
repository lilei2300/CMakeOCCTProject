//#pragma once
//#include <QObject>
//#include "Core/EventBus.h"
//#include "Core/EventTypes.h"
//#include "Core/ModelObject.h"
//#include <memory>
//
//namespace Bridge {
//
//    // 控制器：既是一个 QObject (为了发信号)，又是内核事件的订阅者
//    class ModelController : public QObject {
//        Q_OBJECT
//
//    public:
//        explicit ModelController(QObject* parent = nullptr) : QObject(parent) {
//            // 1. 订阅内核的 "属性修改" 事件
//            // subscribe 返回一个 shared_ptr，作为成员变量保存，确保只要 Controller 活着，订阅就有效
//            // 当 Controller 销毁时，m_propertyListener 析构，自动取消订阅
//            m_propertyListener = Core::EventBus::Instance().subscribe(
//                Core::EventType::PropertyModified,
//                [this](const Core::Event& e) {
//                    // 将内核事件转换为 Qt 信号
//                    // 注意：这里是在内核线程还是 UI 线程？如果是多线程，需要用 Qt::QueuedConnection
//                    // 假设都在主线程，或者 EventBus 做了线程同步
//                    const auto& propEvt = static_cast<const Core::PropertyModifiedEvent&>(e);
//
//                    // 提取 any 中的数据 (需要知道类型，这里假设是 double)
//                    double newVal = 0.0;
//                    try {
//                        newVal = std::any_cast<double>(propEvt.newValue);
//                    }
//                    catch (...) { /* 处理类型错误 */ }
//
//                    // 发射 Qt 信号
//                    emit propertyChanged(QString::fromStdString(propEvt.objectId),
//                        QString::fromStdString(propEvt.propertyName),
//                        newVal);
//                }
//            );
//
//            // 2. 订阅 "事务提交" 事件 (用于批量刷新 UI，避免闪烁)
//            m_commitListener = Core::EventBus::Instance().subscribe(
//                Core::EventType::TransactionCommit,
//                [this](const Core::Event& e) {
//                    emit modelRefreshRequested(); // 通知 UI 整体刷新
//                }
//            );
//        }
//
//        ~ModelController() override {
//            // shared_ptr 析构会自动触发 EventBus 中的 unsubscribe
//        }
//
//        // 暴露给 UI 调用的方法：开始/结束事务
//        void beginEdit() {
//            Core::EventBus::Instance().beginTransaction();
//        }
//
//        void endEdit() {
//            Core::EventBus::Instance().endTransaction();
//        }
//
//    signals:
//        // Qt 信号：供 UI 组件连接
//        void propertyChanged(const QString& objectId, const QString& propName, double value);
//        void modelRefreshRequested();
//
//    private:
//        // 持有订阅句柄，生命周期绑定到 Controller
//        std::shared_ptr<void> m_propertyListener;
//        std::shared_ptr<void> m_commitListener;
//    };
//
//} // namespace Bridge