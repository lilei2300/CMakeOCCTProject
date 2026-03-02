#include "CommandActionBuilder.hpp"
#include "InteractionController.hpp"
#include <QIcon>
#include <QKeySequence>

CommandActionBuilder::CommandActionBuilder(QObject* parent) : QObject(parent) {}

QAction* CommandActionBuilder::createAction(const std::string& name,
    const CommandMeta& meta,
    InteractionController* controller,
    QObject* parent) {
    if (!controller) return nullptr;

    // 1. 创建 Action
    QAction* action = new QAction(QString::fromStdString(meta.displayName), parent);

    // 2. 设置图标
    if (!meta.iconPath.empty()) {
        action->setIcon(QIcon(QString::fromStdString(meta.iconPath)));
    }

    // 3. 设置提示
    action->setToolTip(QString::fromStdString(meta.tooltip));
    action->setStatusTip(QString::fromStdString(meta.tooltip)); // 同时显示在状态栏

    // 4. 设置快捷键
    if (!meta.shortcut.empty()) {
        action->setShortcut(QKeySequence(QString::fromStdString(meta.shortcut)));
    }

    // 5. 设置 Checkable (如果需要)
    if (meta.checkable) {
        action->setCheckable(true);
    }

    // 6. 🔑 核心：绑定执行逻辑 (封装在这里，MainWindow 不需要知道细节)
    QObject::connect(action, &QAction::triggered, parent, [controller, name, meta]() {
        if (meta.isInteractive) {
            controller->startInteractiveCommand(name);
        }
        else {
            // 非交互式命令，使用默认参数执行
            // 注意：这里可以扩展为弹出参数对话框
            Params p;
            // TODO: 如果命令需要特定默认值，可以在 Meta 中增加 defaultParams 字段，或者在这里硬编码
            controller->executeCommand(name, p);
        }
        });

    return action;
}

QList<QAction*> CommandActionBuilder::createActions(
    const std::vector<std::pair<std::string, CommandMeta>>& commands,
    InteractionController* controller,
    QObject* parent)
{
    QList<QAction*> actions;
    for (const auto& [name, meta] : commands) {
        QAction* action = createAction(name, meta, controller, parent);
        if (action) {
            actions.append(action);
        }
    }
    return actions;
}