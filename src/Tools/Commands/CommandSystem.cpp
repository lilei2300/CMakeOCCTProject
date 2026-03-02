#include "CommandSystem.hpp"
#include "CommandRegistry.hpp"
#include "ICommand.hpp"
#include "Params.hpp"
#include "DocumentManager.hpp"
#include <iostream>
#include <memory>

CommandSystem& CommandSystem::instance() {
    static CommandSystem inst;
    return inst;
}

bool CommandSystem::executeCommand(const std::string& name, const Params& params) {
    auto& docMgr = DocumentManager::instance();
    Handle(TDocStd_Document) doc = docMgr.activeDocument();

    if (doc.IsNull()) {
        std::cerr << "No active document!" << std::endl;
        return false;
    }

    auto cmd = CommandRegistry::instance().createCommandInstance(name);
    if (!cmd) return false;

    cmd->bindDocument(doc);
    cmd->setParams(params);
    bool ok = cmd->execute(); // 假设 execute() 返回 bool

    // 成功后触发可选的后置钩子（由 UI 层注册，用来执行 SyncDocumentToAISCommand）
    if (ok) {
        if (auto hookShared = m_postExecuteHook.lock()) {
            try {
                // hookShared 是 shared_ptr<std::function<...>>
                (*hookShared)(doc);
            }
            catch (const std::exception& e) {
                std::cerr << "PostExecuteHook threw: " << e.what() << std::endl;
            }
            catch (...) {
                std::cerr << "PostExecuteHook threw unknown exception." << std::endl;
            }
        }
    }

    return ok;
}

bool CommandSystem::executeCommandInstance(const std::shared_ptr<ICommand>& cmd, bool triggerPostHook) {
    if (!cmd) return false;

    auto& docMgr = DocumentManager::instance();
    Handle(TDocStd_Document) doc = docMgr.activeDocument();

    if (doc.IsNull()) {
        std::cerr << "No active document!" << std::endl;
        return false;
    }

    // 绑定活动文档（保持与 executeCommand 行为一致）
    cmd->bindDocument(doc);

    bool ok = false;
    try {
        ok = cmd->execute();
    }
    catch (const std::exception& e) {
        std::cerr << "Command threw exception: " << e.what() << std::endl;
        ok = false;
    }
    catch (...) {
        std::cerr << "Command threw unknown exception." << std::endl;
        ok = false;
    }

    // 可选触发 post-execute hook（由普通命令触发；对于内部由 hook 调用的 sync，可以传 false 避免递归）
    if (ok && triggerPostHook) {
        if (auto hookShared = m_postExecuteHook.lock()) {
            try {
                (*hookShared)(doc);
            }
            catch (const std::exception& e) {
                std::cerr << "PostExecuteHook threw: " << e.what() << std::endl;
            }
            catch (...) {
                std::cerr << "PostExecuteHook threw unknown exception." << std::endl;
            }
        }
    }

    return ok;
}

void CommandSystem::setPostExecuteHook(std::shared_ptr<std::function<void(const Handle(TDocStd_Document)&)>> hook) {
    m_postExecuteHook = std::move(hook);
}