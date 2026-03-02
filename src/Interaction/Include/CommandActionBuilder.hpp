#pragma once
#include <QObject>
#include <QAction>
#include "CommandRegistry.hpp" // 为了获取 CommandMeta

class InteractionController; // 前向声明

/**
 * @brief 命令动作构建器
 * 负责将注册的命令元数据转换为 Qt 的 QAction 对象，并绑定信号槽
 */
class CommandActionBuilder : public QObject {
    Q_OBJECT
public:
    explicit CommandActionBuilder(QObject* parent = nullptr);

    /**
     * @brief 为单个命令创建 QAction
     * @param name 命令 ID
     * @param meta 命令元数据
     * @param controller 交互控制器 (用于执行命令)
     * @param parent 父对象 (通常是 MainWindow 或 Toolbar)
     * @return 创建好的 QAction
     */
    static QAction* createAction(const std::string& name,
        const CommandMeta& meta,
        InteractionController* controller,
        QObject* parent);

    /**
     * @brief 批量创建动作列表
     * @param commands 命令列表 (来自 Registry)
     * @param controller 交互控制器
     * @param parent 父对象
     * @return QAction 列表
     */
    static QList<QAction*> createActions(const std::vector<std::pair<std::string, CommandMeta>>& commands,
        InteractionController* controller,
        QObject* parent);
};