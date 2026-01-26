#include "CommandRegistry.hpp"
#include "ICommand.hpp"
#include "Params.hpp"
#include <stdexcept>

CommandRegistry& CommandRegistry::instance() {
    static CommandRegistry inst;
    return inst;
}


void CommandRegistry::registerCommand(const std::string& name, CommandFactory factory, CommandMeta meta) {
    CommandEntry e;
    e.factory = std::move(factory);
    e.meta = std::move(meta);
    factories_[name] = std::move(e);
}

std::unique_ptr<ICommand> CommandRegistry::createCommandInstance(const std::string& name, const Params& params) const {
    auto it = factories_.find(name);
    if (it != factories_.end())
        return it->second.factory(params);
    return nullptr;
}

std::vector<std::pair<std::string, CommandMeta>> CommandRegistry::listCommands() const {
    std::vector<std::pair<std::string, CommandMeta>> out;
    out.reserve(factories_.size());
    for (const auto& kv : factories_) {
        out.emplace_back(kv.first, kv.second.meta);
    }
    return out;
}