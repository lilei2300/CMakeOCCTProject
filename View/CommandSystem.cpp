#include "CommandSystem.hpp"
#include "CommandRegistry.hpp"
#include "Params.hpp"
#include <iostream>

bool CommandSystem::executeCommand(const std::string& name, const Params& params) {
    auto& app = MyCADApplication::instance();
    Handle(TDocStd_Document) doc = app.activeDocument();

    if (doc.IsNull()) {
        std::cerr << "No active document!" << std::endl;
        return false;
    }

    auto cmd = CommandRegistry::instance().createCommandInstance(name);
    if (!cmd) return false;

    cmd->bindDocument(doc);
    cmd->setParams(params);
    return cmd->execute(); // 假设 execute() 返回 bool
}