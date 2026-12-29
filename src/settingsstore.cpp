#include "settingsstore.h"

#include <QSettings>

namespace {

/// 工作时长键
const char kKeyWorkMinutes[] = "timer/workMinutes";
/// 休息时长键
const char kKeyRestMinutes[] = "timer/restMinutes";
/// 预设标识键
const char kKeyPresetId[] = "timer/presetId";
/// 提示音路径键
const char kKeySoundPath[] = "sound/path";
/// 关闭到托盘键
const char kKeyMinimizeToTray[] = "window/minimizeToTray";

/// 内置提示音（qrc 资源）
const char kDefaultSound[] = ":/audio/ding.wav";

/**
 * @brief 配置文件句柄。
 *
 * 固定使用 ASCII 的 organization/application 名，避免界面语言变化时
 * 配置文件名称随之改变（例如被翻译为中文），导致升级后配置丢失。
 * @return QSettings 对象
 */
QSettings &settings()
{
    static QSettings store(QStringLiteral("com.striverlite"), QStringLiteral("onetomato"));
    return store;
}

} // namespace

SettingsStore &SettingsStore::instance()
{
    static SettingsStore store;
    return store;
}

SettingsStore::SettingsStore()
{
}

int SettingsStore::workMinutes() const
{
    return settings().value(kKeyWorkMinutes, 25).toInt();
}

void SettingsStore::setWorkMinutes(int minutes)
{
    settings().setValue(kKeyWorkMinutes, minutes);
}

int SettingsStore::restMinutes() const
{
    return settings().value(kKeyRestMinutes, 5).toInt();
}

void SettingsStore::setRestMinutes(int minutes)
{
    settings().setValue(kKeyRestMinutes, minutes);
}

QString SettingsStore::presetId() const
{
    return settings().value(kKeyPresetId, QStringLiteral("pomodoro")).toString();
}

void SettingsStore::setPresetId(const QString &id)
{
    settings().setValue(kKeyPresetId, id);
}

QString SettingsStore::soundPath() const
{
    return settings().value(kKeySoundPath, QString::fromLatin1(kDefaultSound)).toString();
}

void SettingsStore::setSoundPath(const QString &path)
{
    settings().setValue(kKeySoundPath, path);
}

bool SettingsStore::minimizeToTray() const
{
    return settings().value(kKeyMinimizeToTray, true).toBool();
}

void SettingsStore::setMinimizeToTray(bool enabled)
{
    settings().setValue(kKeyMinimizeToTray, enabled);
}
