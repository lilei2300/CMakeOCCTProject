#include <QApplication>
#include <SingleApplication.h> // 自动能找到
#include "MainWindow.h"

int main(int argc, char* argv[])
{
    // 第三个参数 true 开启用户级隔离
    SingleApplication app(argc, argv, true);

    if (app.isRunning()) {
        return 0;
    }

    MainWindow w;

    // 连接信号：当有新实例尝试启动时，激活当前主窗口
    QObject::connect(&app, &SingleApplication::instanceStarted, &w, [&w]() {
        w.showNormal();
        w.raise();
        w.activateWindow();
        });

    w.showMaximized();
    return app.exec();
}