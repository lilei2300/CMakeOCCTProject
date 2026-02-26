#include "SingleApplication.h"
#include "MainWindow.h"
#include <QObject>

int main(int argc, char* argv[])
{
    SingleApplication a(argc, argv);

    // 如果是重复启动的实例，直接退出
    if (a.isRunning()) {
        return 0;
    }

    MainWindow w;

    // 连接激活信号，当有新实例启动时激活主窗口
    QObject::connect(&a, &SingleApplication::activateRequested, &w, [&w]() {
        w.showNormal();
        w.raise();
        w.activateWindow();
        });

    w.showMaximized();
    return a.exec();
}