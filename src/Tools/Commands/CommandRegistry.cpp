#include "CommandRegistry.hpp"
#include "ICommand.hpp"
#include "Params.hpp"
#include <stdexcept>

CommandRegistry& CommandRegistry::instance() {
    static CommandRegistry inst;
    return inst;
}

// 注册对象实例
void CommandRegistry::registerCommand(const std::string& name, CommandFactory factory, CommandMeta meta) {
    CommandEntry e;
    e.factory = std::move(factory);
    e.meta = std::move(meta);
    factories_[name] = std::move(e);
}

// 创建实例（返回 shared_ptr，与头文件声明保持一致）
std::shared_ptr<ICommand> CommandRegistry::createCommandInstance(const std::string& name) const {
    auto it = factories_.find(name);
    if (it != factories_.end())
        return it->second.factory();
    return nullptr;
}

// 建立命令菜单（包含元数据和命令名称），供UI使用
std::vector<std::pair<std::string, CommandMeta>> CommandRegistry::listCommands() const {
    std::vector<std::pair<std::string, CommandMeta>> out;
    out.reserve(factories_.size());
    for (const auto& kv : factories_) {
        out.emplace_back(kv.first, kv.second.meta);
    }
    return out;
}