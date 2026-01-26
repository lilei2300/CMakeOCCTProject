#include "CommandsRegistrar.hpp"
#include "CommandRegistry.hpp"
#include "Params.hpp"
#include "CreateBoxCommand.hpp"
#include <memory>

void RegisterAllCommands() {
    CommandRegistry::instance().registerCommand("CreateBox",
        [](const Params& p) -> std::unique_ptr<ICommand> {
            return std::make_unique<CreateBoxCommand>(
                p.get<double>("dx"),
                p.get<double>("dy"),
                p.get<double>("dz")
            );
        },
        // 元数据
        CommandMeta{
            "Create Box",         // displayName
            ":/icons/icons/box.svg", // iconPath (按你的资源修改)
            "Create a box",       // tooltip
            "Ctrl+B",             // shortcut
            false                 // checkable
        });
    // 以后只需再 add 一行 registerCommand 即可
}