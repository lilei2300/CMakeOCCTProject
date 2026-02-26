#pragma once

#include "ICommand.hpp"
#include <functional>
#include <TDocStd_Document.hxx>
#include <AIS_InteractiveContext.hxx>
#include <string>

class SyncDocumentToAISCommand : public ICommand {
public:
    // callback(document, context) - 用户实现遍历并同步逻辑
    using SyncCallback = std::function<void(const Handle(TDocStd_Document)&, const Handle(AIS_InteractiveContext)&)>;

    explicit SyncDocumentToAISCommand(SyncCallback cb);
    void bindDocument(const Handle(TDocStd_Document)& doc) override;
    bool execute() override;

    // 可选：便于调试/注册
    std::string name() const override { return "SyncDocumentToAIS"; }
    bool isUndoable() const override { return false; }

private:
    Handle(TDocStd_Document) myDoc;
    SyncCallback myCallback;
};