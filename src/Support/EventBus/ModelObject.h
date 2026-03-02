//#pragma once
//#include "EventBus.h"
//#include "EventTypes.h"
//#include <string>
//#include <any>
//
//namespace Core {
//
//    class ModelObject {
//    public:
//        ModelObject(const std::string& id) : m_id(id) {}
//        virtual ~ModelObject() {
//            // 对象销毁时也可以发个事件
//            EventBus::Instance().publish(Event(EventType::ObjectDeleted, m_id));
//        }
//
//        const std::string& id() const { return m_id; }
//
//        // 模拟设置属性
//        void setLength(double newLen) {
//            if (m_length == newLen) return;
//
//            double oldLen = m_length;
//            m_length = newLen;
//
//            // 发布详细事件
//            PropertyModifiedEvent evt(m_id, "Length", oldLen, newLen);
//            EventBus::Instance().publish(evt);
//        }
//
//        double length() const { return m_length; }
//
//    private:
//        std::string m_id;
//        double m_length = 0.0;
//    };
//
//} // namespace Core