#include "SyncDocumentToAISCommand.hpp"

SyncDocumentToAISCommand::SyncDocumentToAISCommand(SyncCallback cb)
    : myCallback(std::move(cb))
{
}

void SyncDocumentToAISCommand::bindDocument(const Handle(TDocStd_Document)& doc) {
    myDoc = doc;
}

bool SyncDocumentToAISCommand::execute() {
    if (myDoc.IsNull()) return false;
    if (myCallback) {
        // 注意：callback 需要第二个参数 context，由调用方通过捕获注入
        // 但这里无法直接拿到 context，所以 callback 的捕获应包含 context
        myCallback(myDoc, nullptr); // 占位：调用方应生成带 context 的 callback
    }
    return true;
}