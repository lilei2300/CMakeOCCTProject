// MyCADApplication.cpp
#include "MyCADApplication.hpp"
#include <Standard_Failure.hxx>
#include <iostream>

// 单例实例（C++11 静态局部变量，线程安全）
MyCADApplication& MyCADApplication::instance() {
    static MyCADApplication inst;
    return inst;
}

// 私有构造函数：初始化 OCAF 应用
MyCADApplication::MyCADApplication() {
    myOcafApp = new TDocStd_Application();
    // 可选：注册自定义格式（如需）
    // myOcafApp->DefineFormat("MyCAD");
}

void MyCADApplication::createNewDocument() {
    Handle(TDocStd_Document) doc;
    // 使用标准二进制格式
    myOcafApp->NewDocument("BinOcaf", doc);
    if (doc.IsNull()) {
        std::cerr << "Error: Failed to create new OCAF document." << std::endl;
        return;
    }

    // 启用 Undo/Redo（关键！）
    doc->SetUndoLimit(50);

    // 添加到文档列表
    myDocuments.push_back(doc);

#ifdef QOBJECT_H
    emit documentCreated(doc); // 如果用 Qt，可发信号通知 GUI
#endif

    std::cout << "New document created. Total: " << myDocuments.size() << std::endl;
}

bool MyCADApplication::openDocument(const char* filePath) {
    Handle(TDocStd_Document) doc;
    if (myOcafApp->Open(filePath, doc) == PCDM_StoreStatus::PCDM_SS_OK) {
        if (!doc.IsNull()) {
            doc->SetUndoLimit(50);
            myDocuments.push_back(doc);
            std::cout << "Document opened: " << filePath << std::endl;
            return true;
        }
    }
    std::cerr << "Failed to open document: " << filePath << std::endl;
    return false;
}

bool MyCADApplication::saveDocument(Handle(TDocStd_Document) doc, const char* filePath) {
    if (doc.IsNull()) return false;
    PCDM_StoreStatus status = myOcafApp->SaveAs(doc, filePath);
    return (status == PCDM_StoreStatus::PCDM_SS_OK);
}

Handle(TDocStd_Document) MyCADApplication::activeDocument() const {
    if (myDocuments.empty()) return nullptr;
    return myDocuments.back(); // 最后一个作为活动文档（可改为显式管理）
}