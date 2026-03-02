//#pragma once
//#include "EventTypes.h"
//#include <functional>
//#include <map>
//#include <vector>
//#include <memory>
//#include <mutex>
//
//namespace Core {
//
//    // 监听器回调类型
//    using EventCallback = std::function<void(const Event&)>;
//
//    // 监听器句柄 (用于取消订阅)
//    struct ListenerHandle {
//        size_t id;
//        EventType type;
//    };
//
//    class EventBus {
//    public:
//        // 单例模式 (内核层通常全局唯一)
//        static EventBus& Instance() {
//            static EventBus instance;
//            return instance;
//        }
//
//        // 订阅事件 (返回弱引用ID，实际实现中通常返回一个 RAII 对象自动取消订阅)
//        // 这里简化为返回一个 ID，实际建议使用 std::shared_ptr<void> 作为句柄，析构时自动取消
//        template<typename T>
//        std::shared_ptr<void> subscribe(EventType type, T callback) {
//            std::lock_guard<std::mutex> lock(m_mutex);
//            auto id = nextId++;
//
//            // 包装回调，捕获 shared_ptr 以延长生命周期直到取消订阅
//            auto wrapper = [cb = std::move(callback)](const Event& e) {
//                try {
//                    cb(e);
//                }
//                catch (...) {
//                    // 记录日志：监听器抛出了异常，防止崩溃整个内核
//                }
//                };
//
//            m_listeners[type].emplace(id, wrapper);
//
//            // 返回一个 deleter，当这个 shared_ptr 销毁时，自动取消订阅
//            return std::shared_ptr<void>(nullptr, [this, id, type](void*) {
//                unsubscribe(type, id);
//                });
//        }
//
//        void publish(const Event& event) {
//            // 如果处于事务中，先缓存事件
//            if (m_inTransaction) {
//                m_transactionBuffer.push_back(event);
//                return;
//            }
//
//            dispatch(event);
//        }
//
//        // 事务控制：开始事务 (暂停立即通知)
//        void beginTransaction() {
//            std::lock_guard<std::mutex> lock(m_mutex);
//            m_inTransaction = true;
//            m_transactionBuffer.clear();
//            // 可选：发布一个 Begin 事件
//            dispatch(Event(EventType::TransactionBegin, "SYSTEM"));
//        }
//
//        // 事务控制：结束事务 (批量通知)
//        void endTransaction() {
//            std::lock_guard<std::mutex> lock(m_mutex);
//            if (!m_inTransaction) return;
//
//            m_inTransaction = false;
//            int count = static_cast<int>(m_transactionBuffer.size());
//
//            // 1. 先分发所有缓存的具体事件 (如果需要细粒度更新)
//            // 注意：这里是否要分发取决于策略。通常为了性能，只分发最后的 Commit 事件
//            // 方案 A: 分发所有 (UI 可能会卡顿，但数据一致性好)
//            // 方案 B: 只分发 Commit (推荐，UI 做批量刷新)
//
//            // 这里演示方案 B：只发送一个汇总事件
//            dispatch(TransactionCommitEvent(count));
//
//            m_transactionBuffer.clear();
//        }
//
//    private:
//        void dispatch(const Event& event) {
//            // 复制一份监听器列表，防止在回调中修改地图导致迭代器失效
//            std::map<size_t, EventCallback> listenersCopy;
//            {
//                std::lock_guard<std::mutex> lock(m_mutex);
//                auto it = m_listeners.find(event.type);
//                if (it != m_listeners.end()) {
//                    listenersCopy = it->second;
//                }
//                // 同时也通知 "Any" 类型的监听器 (如果需要)
//            }
//
//            for (const auto& [id, callback] : listenersCopy) {
//                callback(event);
//            }
//        }
//
//        void unsubscribe(EventType type, size_t id) {
//            std::lock_guard<std::mutex> lock(m_mutex);
//            auto it = m_listeners.find(type);
//            if (it != m_listeners.end()) {
//                it->second.erase(id);
//            }
//        }
//
//        EventBus() = default;
//        ~EventBus() = default;
//
//        // 禁止拷贝
//        EventBus(const EventBus&) = delete;
//        EventBus& operator=(const EventBus&) = delete;
//
//        std::map<EventType, std::map<size_t, EventCallback>> m_listeners;
//        std::vector<Event> m_transactionBuffer;
//        bool m_inTransaction = false;
//        size_t nextId = 1;
//        std::mutex m_mutex;
//    };
//
//} // namespace Core