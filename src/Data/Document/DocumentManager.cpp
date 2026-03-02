#include "DocumentManager.hpp" // 注意：如果文件名大小写敏感，请确保匹配
#include <QDebug>
#include <QFileInfo>
#include <Standard_Failure.hxx>
#include <TCollection_ExtendedString.hxx>
#include <TColStd_IndexedMapOfTransient.hxx>

// --- 单例实现 ---

DocumentManager& DocumentManager::instance() {
    // C++11 静态局部变量，线程安全，懒加载
    static DocumentManager inst;
    return inst;
}

// --- 构造与析构 ---

DocumentManager::DocumentManager(QObject* parent)
    : QObject(parent)
    , m_activeDocument(nullptr)
{
    // 1. 初始化 OCAF 应用程序
    myOcafApp = new TDocStd_Application();

    // 2. (可选) 注册自定义文件格式或加载插件
    // 例如：myOcafApp->DefineFormat("MyCAD", "MyCAD Files", "mcad", ReadWrite);

    qDebug() << "[DocumentManager] OCAF Application initialized.";
}

DocumentManager::~DocumentManager() {
    // 1. 关闭所有文档，释放资源
    closeAllDocuments();

    // 2. 释放 OCAF 应用实例
    if (!myOcafApp.IsNull()) {
        myOcafApp.Nullify();
    }

    qDebug() << "[DocumentManager] Shutdown complete.";
}

// --- 文档管理逻辑 ---

void DocumentManager::createNewDocument(const QString& format) {
    Handle(TDocStd_Document) doc;

    // 将 QString 转换为 OCCT 需要的格式 (AsciiString 或 ExtendedString)
    TCollection_AsciiString formatStr = format.toStdString().c_str();

    try {
        // 创建新文档
        myOcafApp->NewDocument(formatStr, doc);

        if (doc.IsNull()) {
            qWarning() << "[DocumentManager] Failed to create new document.";
            return;
        }

        // 配置文档属性
        doc->SetUndoLimit(50); // 启用撤销/重做，限制 50 步

        // (可选) 在这里初始化文档的基础结构，如创建 Main Label 的属性

        // 添加到列表
        myDocuments.push_back(doc);

        // 默认设为活动文档
        setActiveDocument(doc);

        qDebug() << "[DocumentManager] New document created. Total:" << myDocuments.size();
        emit documentCreated(doc);

    }
    catch (Standard_Failure& e) {
        qCritical() << "[DocumentManager] Exception creating document:" << e.GetMessageString();
    }
}

bool DocumentManager::openDocument(const QString& filePath) {
    if (filePath.isEmpty()) return false;

    Handle(TDocStd_Document) doc;
    // 转换路径字符串
    TCollection_ExtendedString pathExt = filePath.toStdWString().c_str();

    try {
       
        PCDM_ReaderStatus status = myOcafApp->Open(pathExt, doc);

        if (status == PCDM_ReaderStatus::PCDM_RS_OK && !doc.IsNull()) {
            doc->SetUndoLimit(50);

            myDocuments.push_back(doc);
            setActiveDocument(doc);

            qDebug() << "[MyCADApplication] Document opened:" << filePath;
            emit documentCreated(doc);
            return true;
        }
        else {
            qWarning() << "[MyCADApplication] Open failed with status:" << static_cast<int>(status);
            return false;
        }
    }
    catch (Standard_Failure& e) {
        qCritical() << "[MyCADApplication] Exception opening document:" << e.GetMessageString();
        return false;
    }
}

bool DocumentManager::saveDocument(const Handle(TDocStd_Document)& doc, const QString& filePath) {
    if (doc.IsNull()) return false;

    try {
        PCDM_StoreStatus status;

        if (!filePath.isEmpty()) {
            // 另存为
            TCollection_ExtendedString pathExt = filePath.toStdWString().c_str();
            status = myOcafApp->SaveAs(doc, pathExt);
        }
        else {
            // 保存 (如果文档从未保存过，可能需要用户选择路径，这里简化处理返回 false)
            // 实际项目中需检查 doc->IsSaved()
            if (!doc->IsSaved()) {
                qWarning() << "[DocumentManager] Document not saved yet, need a file path.";
                return false;
            }
            status = myOcafApp->Save(doc);
        }

        if (status == PCDM_StoreStatus::PCDM_SS_OK) {
            qDebug() << "[DocumentManager] Document saved successfully.";
            return true;
        }
        else {
            qWarning() << "[DocumentManager] Save failed with status:" << static_cast<int>(status);
            return false;
        }
    }
    catch (Standard_Failure& e) {
        qCritical() << "[DocumentManager] Exception saving document:" << e.GetMessageString();
        return false;
    }
}

bool DocumentManager::closeDocument(const Handle(TDocStd_Document)& doc) {
    if (doc.IsNull()) return false;

    emit documentAboutToClose(doc);

    // 1. 从列表中移除
    removeDocumentFromList(doc);

    // 2. 如果关闭的是活动文档，切换活动文档
    if (m_activeDocument == doc) {
        if (!myDocuments.empty()) {
            setActiveDocument(myDocuments.back()); // 切换到最后一个
        }
        else {
            m_activeDocument.Nullify();
            emit activeDocumentChanged(nullptr);
        }
    }

    // 3. 关闭 OCAF 文档 (释放内存)
    // 注意：TDocStd_Document 不需要手动 delete，Nullify 或超出作用域即可，
    // 但显式调用 Close() 是个好习惯 (如果 API 支持)
    doc->Close();

    emit documentClosed(doc);
    qDebug() << "[DocumentManager] Document closed.";

    return true;
}

void DocumentManager::closeAllDocuments() {
    // 复制一份列表，因为 closeDocument 会修改 myDocuments
    auto docsToClose = myDocuments;
    for (const auto& doc : docsToClose) {
        closeDocument(doc);
    }
}

// --- 查询与辅助 ---

void DocumentManager::setActiveDocument(const Handle(TDocStd_Document)& doc) {
    if (m_activeDocument == doc) return;

    // 验证文档是否在列表中
    if (!doc.IsNull() && !isDocumentOpen(doc)) {
        qWarning() << "[DocumentManager] Trying to activate a document that is not open.";
        return;
    }

    m_activeDocument = doc;
    emit activeDocumentChanged(doc);

    if (!doc.IsNull()) {
        qDebug() << "[DocumentManager] Active document changed.";
    }
}

bool DocumentManager::isDocumentOpen(const Handle(TDocStd_Document)& doc) const {
    if (doc.IsNull()) return false;
    return std::find(myDocuments.begin(), myDocuments.end(), doc) != myDocuments.end();
}

void DocumentManager::removeDocumentFromList(const Handle(TDocStd_Document)& doc) {
    auto it = std::find(myDocuments.begin(), myDocuments.end(), doc);
    if (it != myDocuments.end()) {
        myDocuments.erase(it);
    }
}