#include "singleinstance.h"

#include <QLocalSocket>

SingleInstance::SingleInstance(const QString &key, QObject *parent)
    : QObject(parent)
    , m_key(key)
{
    connect(&m_server, &QLocalServer::newConnection, this, &SingleInstance::handleNewConnection);
}

bool SingleInstance::tryLock()
{
    // 先尝试连接已有实例，连接成功说明程序已在运行
    QLocalSocket probe;
    probe.connectToServer(m_key);
    if (probe.waitForConnected(300)) {
        probe.write("activate");
        probe.flush();
        probe.waitForBytesWritten(300);
        probe.disconnectFromServer();
        return false;
    }

    // 上次异常退出可能残留套接字文件，先清理再监听
    QLocalServer::removeServer(m_key);
    return m_server.listen(m_key);
}

void SingleInstance::handleNewConnection()
{
    while (QLocalSocket *socket = m_server.nextPendingConnection()) {
        connect(socket, &QLocalSocket::disconnected, socket, &QLocalSocket::deleteLater);
        // 收到连接即视为请求显示窗口，不校验对端发送的内容
        emit activateRequested();
        socket->disconnectFromServer();
    }
}
