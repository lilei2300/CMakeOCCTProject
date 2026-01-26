#pragma once
#include <functional>
#include <memory>
#include <unordered_map>
#include <string>

class Params;
class ICommand;

using CommandFactory = std::function<std::unique_ptr<ICommand>(const Params&)>;

struct CommandMeta {
    std::string displayName; // 菜单/工具栏显示文本
    std::string iconPath;    // QIcon 可接受的路径（":/icons/..."）
    std::string tooltip;
    std::string shortcut;    // 可选（例如 "Ctrl+B"）
    bool checkable = false;  // 如需切换行为
};

struct CommandEntry {
    CommandFactory factory;
    CommandMeta meta;
};

class CommandRegistry {
    std::unordered_map<std::string, CommandEntry> factories_;
public:
    static CommandRegistry& instance();


    // 注册并携带 UI 元数据
    void registerCommand(const std::string& name, CommandFactory factory, CommandMeta meta);

    std::unique_ptr<ICommand> createCommandInstance(const std::string& name, const Params& params) const;

    // 枚举已注册命令及其元数据（供 UI 使用）
    std::vector<std::pair<std::string, CommandMeta>> listCommands() const;
};