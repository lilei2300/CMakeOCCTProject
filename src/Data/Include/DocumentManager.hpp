#pragma once

#include <QObject>
#include <vector>
#include <QString>
#include <memory>
#include <algorithm>

// OCCT Headers
#include <TDocStd_Application.hxx>
#include <TDocStd_Document.hxx>
#include <PCDM_StoreStatus.hxx>


/**
 * @brief CAD 应用程序全局单例 (Data 层 - Document 模块)
 *
 * 职责:
 * 1. 初始化并持有唯一的 TDocStd_Application 实例 (OCAF 入口)。
 * 2. 管理所有打开的文档列表 (支持多文档/多标签页)。
 * 3. 维护当前“活动文档”(Active Document) 指针。
 * 4. 提供文档创建、打开、保存、关闭的统一接口，并发出信号通知 UI。
 */
class DocumentManager : public QObject {
    Q_OBJECT

public:
    // --- 单例访问 ---
    static DocumentManager& instance();

    // 禁止拷贝和赋值 (单例标准写法)
    DocumentManager(const DocumentManager&) = delete;
    DocumentManager& operator=(const DocumentManager&) = delete;

    // --- OCAF 应用访问 ---
    // 获取底层的 OCAF 应用对象 (通常只读，用于底层操作)
    Handle(TDocStd_Application) ocafApp() const { return myOcafApp; }

    // --- 文档管理操作 ---

    // 创建新文档
    // format: 默认为 "BinOcaf" (二进制), 也可用 "XmlOcaf"
    void createNewDocument(const QString& format = "BinOcaf");

    // 打开现有文档
    bool openDocument(const QString& filePath);

    // 保存文档
    // 如果 filePath 为空，则尝试保存到文档原始路径 (需自行记录或扩展 Document 属性)
    bool saveDocument(const Handle(TDocStd_Document)& doc, const QString& filePath = QString());

    // 关闭指定文档
    bool closeDocument(const Handle(TDocStd_Document)& doc);

    // 关闭所有文档
    void closeAllDocuments();

    // --- 文档查询 ---

    // 获取所有已打开的文档列表
    const std::vector<Handle(TDocStd_Document)>& documents() const { return myDocuments; }

    // 获取当前活动文档 (最常用接口)
    Handle(TDocStd_Document) activeDocument() const { return m_activeDocument; }

    // 显式设置活动文档 (用于 UI 切换标签页时调用)
    void setActiveDocument(const Handle(TDocStd_Document)& doc);

    // 检查文档是否已在管理中
    bool isDocumentOpen(const Handle(TDocStd_Document)& doc) const;

    // 获取文档数量
    int documentCount() const { return static_cast<int>(myDocuments.size()); }

signals:
    // --- 信号 (用于通知 Interaction 层更新 UI) ---

    // 新文档创建完成
    void documentCreated(const Handle(TDocStd_Document)& doc);

    // 文档即将关闭 (可用于提示保存)
    void documentAboutToClose(const Handle(TDocStd_Document)& doc);

    // 文档已关闭
    void documentClosed(const Handle(TDocStd_Document)& doc);

    // 活动文档发生切换
    void activeDocumentChanged(const Handle(TDocStd_Document)& doc);

    // 文档内容被修改 (可用于触发自动保存或标题栏显示 '*')
    void documentModified(const Handle(TDocStd_Document)& doc);

private:
    // 私有构造函数 (单例)
    explicit DocumentManager(QObject* parent = nullptr);

    // 析构函数 (清理资源)
    ~DocumentManager() override;

    // 内部辅助：从列表中移除文档
    void removeDocumentFromList(const Handle(TDocStd_Document)& doc);

private:
    // OCAF 应用程序实例 (全局唯一)
    Handle(TDocStd_Application) myOcafApp;

    // 所有打开的文档列表
    std::vector<Handle(TDocStd_Document)> myDocuments;

    // 当前正在编辑的活动文档
    Handle(TDocStd_Document) m_activeDocument;
};