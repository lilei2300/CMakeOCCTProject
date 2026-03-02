#include <QApplication>
#include <SingleApplication.h> // 自动能找到
#include "MainWindow.hpp"
#include "CommandInitializer.hpp"
#include "OndselSolverWrapper.hpp"
//#include  <spdlog.h>
#include <string.h>
#include <iostream>

#include <iostream>
#include <filesystem>
#include <string>
#include <qmessagebox.h>

int main(int argc, char* argv[])
{
    SingleApplication a(argc, argv);

    // 如果是重复启动的实例，直接退出
    if (a.isRunning()) {
        return 0;
    }
	//不考虑匿名函数+静态变量自动注册方法，避免静态初始化顺序问题
    CommandInitializer::InitializeCommands();

    MainWindow w;

    // 连接激活信号，当有新实例启动时激活主窗口
    QObject::connect(&a, &SingleApplication::activateRequested, &w, [&w]() {
        w.showNormal();
        w.raise();
        w.activateWindow();
        });

    w.showMaximized();
    return a.exec();
    //// 普通打印
    //spdlog::info("Welcome to info spdlog!");
}