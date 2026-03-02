#ifndef SINGLEAPPLICATION_H
#define SINGLEAPPLICATION_H

#include <QApplication>
#include <QLocalServer>
#include <QLocalSocket>
#include <QString>

class SingleApplication : public QApplication {
    Q_OBJECT

public:
    explicit SingleApplication(int& argc, char** argv);
    bool isRunning() const;

signals:
    void activateRequested();

private:
    QLocalServer* server;
    QString serverName;
    bool isInstanceRunning = false;
};

#endif // SINGLEAPPLICATION_H