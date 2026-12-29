#ifndef SOUNDUTILS_H
#define SOUNDUTILS_H

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QUrl>

/**
 * @file soundutils.h
 * @brief 提示音路径与 QSoundEffect 之间的转换工具。
 */

/**
 * @brief 将配置中的提示音路径转换为 QSoundEffect 可播放的 URL。
 *
 * QSoundEffect 的 pulseaudio 后端通过 libsndfile 读取文件，无法识别 ":/audio/ding.wav"，
 * 也无法识别 "qrc:/audio/ding.wav"，两者均直接报 "Error decoding source"，
 * 表现为已选择内置提示音但无声音。因此内置资源需先释放为缓存目录中的实际文件再传入。
 *
 * @param path qrc 资源路径（:/ 或 qrc:/ 开头）或本地绝对路径
 * @return 可直接交给 QSoundEffect 的 URL；资源缺失或释放失败时返回空 URL
 */
inline QUrl cueSoundUrl(const QString &path)
{
    if (!path.startsWith(QStringLiteral(":/")) && !path.startsWith(QStringLiteral("qrc:"))) {
        return QUrl::fromLocalFile(path);
    }

    const QString resourcePath = path.startsWith(QStringLiteral("qrc:"))
            ? path.mid(3)
            : path;
    // 固定使用应用 id 作为子目录，避免随 applicationName 变为含空格的中文路径
    const QString genericCache = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation);
    if (genericCache.isEmpty()) {
        return QUrl();
    }
    const QString cacheDir = genericCache + QStringLiteral("/com.striverlite.onetomato");

    QFile resource(resourcePath);
    if (!resource.exists() || !resource.open(QIODevice::ReadOnly)) {
        return QUrl();
    }

    QDir().mkpath(cacheDir);
    const QString cachedPath = cacheDir + QLatin1Char('/')
            + QFileInfo(resourcePath).fileName();
    const QFileInfo cachedInfo(cachedPath);
    // 缓存文件与资源大小一致时复用，避免每次播放都重写磁盘
    if (cachedInfo.size() != resource.size()) {
        QFile cached(cachedPath);
        if (!cached.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            return QUrl();
        }
        cached.write(resource.readAll());
        cached.close();
    }

    return QUrl::fromLocalFile(cachedPath);
}

#endif // SOUNDUTILS_H
