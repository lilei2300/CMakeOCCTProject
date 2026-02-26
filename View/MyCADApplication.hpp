// MyCADApplication.hpp
#pragma once

#include <memory>
#include <vector>
#include <TDocStd_Application.hxx>
#include <TDocStd_Document.hxx>

#ifdef QOBJECT_H // 如果使用 Qt，可支持信号
#include <QObject>
#endif

#ifdef QOBJECT_H
class MyCADApplication : public QObject {
    Q_OBJECT
#else
class MyCADApplication {
#endif
public:
    // 获取全局唯一实例（线程安全，在 C++11 及以上）
    static MyCADApplication& instance();

    // 禁止拷贝和赋值
    MyCADApplication(const MyCADApplication&) = delete;
    MyCADApplication& operator=(const MyCADApplication&) = delete;

    // OCAF 底层应用对象（只读）
    Handle(TDocStd_Application) ocafApp() const { return myOcafApp; }

    // 创建新文档（空模型）
    void createNewDocument();

    // 打开已有文档（可选实现）
    bool openDocument(const char* filePath);

    // 保存当前文档（可选）
    bool saveDocument(Handle(TDocStd_Document) doc, const char* filePath);

    // 获取所有已打开文档
    const std::vector<Handle(TDocStd_Document)>& documents() const { return myDocuments; }

    // 获取活动文档（通常为最后一个）
    Handle(TDocStd_Document) activeDocument() const;

private:
    // 私有构造函数（单例）
    MyCADApplication();

    Handle(TDocStd_Application) myOcafApp;
    std::vector<Handle(TDocStd_Document)> myDocuments;
};