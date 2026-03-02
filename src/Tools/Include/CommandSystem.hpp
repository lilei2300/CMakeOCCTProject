#pragma once

#include <string>
#include <functional>
#include <memory>
#include "Params.hpp"
#include <Standard_Handle.hxx> // 为 Handle(...) 提供定义

class TDocStd_Document; // 前向声明，避免在头文件中包含沉重的 OCCT 文档头
class ICommand;

class CommandSystem {
public:
    static CommandSystem& instance();

    // 执行命令：根据名字创建命令实例、绑定文档并注入参数，然后执行
    // 返回 true 表示命令成功执行
    bool executeCommand(const std::string& name, const Params& params = Params());

    // 新增：直接执行已构造的命令实例（shared_ptr<ICommand> 风格）
    // triggerPostHook 控制是否在执行成功后触发 post-execute hook（默认 true）
    bool executeCommandInstance(const std::shared_ptr<ICommand>& cmd, bool triggerPostHook = true);

    // 可选：设置命令执行后的回调（由 UI 层注册，用于同步到 AIS）
    // 回调接收当前活动文档；回调内部负责获取/使用 AIS_InteractiveContext
    // 使用 shared_ptr/weak_ptr 模式注册，以避免悬挂捕获：
    // - 调用方应保存一个 shared_ptr 到回调的拥有者（例如 UI 控件的 shared_from_this()）
    // - 当拥有者被销毁时，weak_ptr.lock() 将失败，从而不会调用已销毁对象中的回调
    void setPostExecuteHook(std::shared_ptr<std::function<void(const Handle(TDocStd_Document)&)>> hook);

    // 便捷重载：直接传入函数对象，会在内部包装成 shared_ptr
    void setPostExecuteHook(std::function<void(const Handle(TDocStd_Document)&)> hook) {
        setPostExecuteHook(std::make_shared<std::function<void(const Handle(TDocStd_Document)&)>>(std::move(hook)));
    }

private:
    CommandSystem() = default;
    ~CommandSystem() = default;
    CommandSystem(const CommandSystem&) = delete;
    CommandSystem& operator=(const CommandSystem&) = delete;

    // 存储为 weak_ptr，避免持有回调的强引用导致生命周期问题
    std::weak_ptr<std::function<void(const Handle(TDocStd_Document)&)>> m_postExecuteHook;
};