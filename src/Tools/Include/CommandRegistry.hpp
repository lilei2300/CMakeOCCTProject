#pragma once
#include <functional>
#include <memory>
#include <unordered_map>
#include <string>
#include <vector>

class Params;
class ICommand;

// 使用 shared_ptr 工厂，便于在多处共享命令实例（与 CommandSystem::executeCommandInstance 配合）
using CommandFactory = std::function<std::shared_ptr<ICommand>()>;

struct CommandMeta {
    std::string displayName; // 菜单/工具栏显示文本
    std::string iconPath;    // QIcon 可接受的路径（":/icons/..."）
    std::string tooltip;
    std::string shortcut;    // 可选（例如 "Ctrl+B"）
    bool checkable = false;  // 如需切换行为

    // === 新增：标记是否是交互式命令 ===
    bool isInteractive = false;  // 新增
    // ====================
};

struct CommandEntry {
    CommandFactory factory;
    CommandMeta meta;
};

class CommandRegistry {
    std::unordered_map<std::string, CommandEntry> factories_;
public:
    static CommandRegistry& instance();

    void registerCommand(const std::string& name, CommandFactory factory, CommandMeta meta);

    // 返回 shared_ptr<ICommand> 以便与 CommandSystem::executeCommandInstance 兼容
    std::shared_ptr<ICommand> createCommandInstance(const std::string& name) const;

    // 枚举已注册命令及其元数据（供 UI 使用）
    std::vector<std::pair<std::string, CommandMeta>> listCommands() const;
};