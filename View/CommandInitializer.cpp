#include "CommandInitializer.hpp"
#include "CommandRegistry.hpp"
#include "CreateBoxCommand.hpp"
#include "Params.hpp"

// CommandInitializer.hpp 中修改
void InitializeCommands() {
    CommandRegistry::instance().registerCommand("CreateBox",
        []() -> std::unique_ptr<ICommand> {
            return std::make_unique<CreateBoxCommand>();
        },
        CommandMeta{
            "Create Box",
            ":/icons/icons/box.svg",
            "Create a box",
            "Ctrl+B",
            false,
            true  // === 新增：标记为交互式命令 ===
        });
}