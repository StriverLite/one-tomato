#ifndef SINGLEINSTANCE_H
#define SINGLEINSTANCE_H

#include <QObject>
#include <QLocalServer>

/**
 * @file singleinstance.h
 * @brief 单实例守护：第二次启动时唤起已经在运行的窗口。
 */
class SingleInstance : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief 构造。
     * @param key 本地套接字名，建议用 appid
     * @param parent 父对象
     */
    explicit SingleInstance(const QString &key, QObject *parent = nullptr);

    /**
     * @brief 尝试成为唯一实例。
     * @return true 表示当前进程为第一个实例；false 表示已存在实例且已通知其显示窗口
     */
    bool tryLock();

signals:
    /// 另一实例请求显示窗口
    void activateRequested();

private:
    void handleNewConnection();

    QString m_key;          ///< 本地套接字名
    QLocalServer m_server;  ///< 本地服务端
};

#endif // SINGLEINSTANCE_H
