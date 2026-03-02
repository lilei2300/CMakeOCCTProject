#include "CommandInitializer.hpp"
#include "CommandRegistry.hpp"
#include "CreateBoxCommand.hpp"
#include "CreatePipeCommand.hpp"
#include <memory>

namespace CommandInitializer {

void InitializeCommands() {
    CommandMeta meta;
    meta.displayName = "Create Box";
    meta.iconPath = ":/icons/icons/box.svg";
    meta.tooltip = "Create a box";
    meta.shortcut = "Ctrl+B";
    meta.checkable = false;
    meta.isInteractive = true;

    CommandRegistry::instance().registerCommand(
        "CreateBox",
        []() -> std::unique_ptr<ICommand> { return std::make_unique<CreateBoxCommand>(); },
        meta
    );

    // 2. 注册 CreatePipe (新增部分)
   // =======================
    CommandMeta pipeMeta;
    pipeMeta.displayName = "Create Pipe";       // 菜单显示名称
    pipeMeta.iconPath = ":/icons/icons/pipe.svg"; // 图标路径 (如果没有该图标，可以先留空或复用 box.svg)
    pipeMeta.tooltip = "Create a cylindrical pipe"; // 鼠标悬停提示
    pipeMeta.shortcut = "Ctrl+P";               // 快捷键
    pipeMeta.checkable = false;
    pipeMeta.isInteractive = true;              // 标记为交互式命令

    CommandRegistry::instance().registerCommand(
        "CreatePipe",                           // 内部唯一 ID，需与 InteractionController 中判断的字符串一致
        []() -> std::unique_ptr<ICommand> {
            return std::make_unique<CreatePipeCommand>();
        },
        pipeMeta
    );


}

} // namespace CommandInitializer