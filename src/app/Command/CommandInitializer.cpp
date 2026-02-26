#include "CommandInitializer.hpp"
#include "CommandRegistry.hpp"
#include "CreateBoxCommand.hpp"
#include "Params.hpp"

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
            false
        });
}