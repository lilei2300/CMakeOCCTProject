#include "SingleApplication.h"
#include <QDataStream>
#include <QCoreApplication>
#include <QLocalServer>

SingleApplication::SingleApplication(int& argc, char** argv)
    : QApplication(argc, argv) {

    serverName = QCoreApplication::applicationName();

    // 清理残留的 socket 文件（防止上次崩溃后无法启动）
    QLocalServer::removeServer(serverName);

    server = new QLocalServer(this);

    // 尝试启动本地服务器
    if (!server->listen(serverName)) {
        // 监听失败，说明已有实例运行
        isInstanceRunning = true;

        // 连接到已有实例，发送激活请求
        QLocalSocket* socket = new QLocalSocket(this);
        socket->connectToServer(serverName);

        if (socket->waitForConnected(1000)) {
            // 使用 QDataStream 序列化命令（带长度信息，更安全）
            QByteArray block;
            QDataStream out(&block, QIODevice::WriteOnly);
            out << QString("activate");

            socket->write(block);
            socket->flush();
            socket->waitForBytesWritten(500);
        }

        socket->deleteLater();  // 事件循环后自动删除
        return;
    }

    // 监听新连接（当有新实例启动时）
    connect(server, &QLocalServer::newConnection, this, [this]() {
        QLocalSocket* clientConnection = server->nextPendingConnection();

        // 连接数据就绪信号
        connect(clientConnection, &QLocalSocket::readyRead, this, [this, clientConnection]() {
            QDataStream in(clientConnection);
            QString cmd;
            in >> cmd;

            if (cmd == "activate") {
                emit activateRequested();  // 通知主窗口激活
            }

            clientConnection->disconnectFromServer();
            clientConnection->deleteLater();  // 事件循环后自动删除
            });
        });
}

bool SingleApplication::isRunning() const
{
    return isInstanceRunning;
}