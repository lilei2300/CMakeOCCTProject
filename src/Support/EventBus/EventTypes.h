//#pragma once
//#include <string>
//#include <variant>
//#include <any>
//
//namespace Core {
//
//    // 事件类型枚举
//    enum class EventType {
//        ObjectCreated,
//        ObjectDeleted,
//        PropertyModified,
//        TransactionBegin,
//        TransactionCommit,
//        GeometryRecomputed
//    };
//
//    // 基础事件类
//    struct Event {
//        EventType type;
//        std::string objectId; // 关联的对象ID
//        double timestamp;     // 可选：用于排序或调试
//
//        Event(EventType t, const std::string& id) : type(t), objectId(id) {}
//        virtual ~Event() = default;
//    };
//
//    // 具体事件：属性修改
//    struct PropertyModifiedEvent : public Event {
//        std::string propertyName;
//        std::any oldValue;
//        std::any newValue;
//
//        PropertyModifiedEvent(const std::string& id, const std::string& prop, const std::any& oldV, const std::any& newV)
//            : Event(EventType::PropertyModified, id), propertyName(prop), oldValue(oldV), newValue(newV) {
//        }
//    };
//
//    // 具体事件：事务提交 (用于批量通知)
//    struct TransactionCommitEvent : public Event {
//        int objectsAffectedCount;
//        TransactionCommitEvent(int count) : Event(EventType::TransactionCommit, "SYSTEM"), objectsAffectedCount(count) {}
//    };
//
//} // namespace Core