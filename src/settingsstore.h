#ifndef SETTINGSSTORE_H
#define SETTINGSSTORE_H

#include <QString>

/**
 * @file settingsstore.h
 * @brief 应用配置读写（QSettings 封装）。
 *
 * 配置项集中在这里定义，界面只通过本类读写，避免键名散落在各处。
 * 配置落盘位置为 ~/.config/<organization>/<application>.conf（由 QApplication 名称决定）。
 */
class SettingsStore
{
public:
    /**
     * @brief 获取全局单例。
     * @return 单例引用
     */
    static SettingsStore &instance();

    /// 工作时长（分钟），默认 25
    int workMinutes() const;
    void setWorkMinutes(int minutes);

    /// 休息时长（分钟），默认 5
    int restMinutes() const;
    void setRestMinutes(int minutes);

    /// 当前预设标识（presets.h 中的 id，自定义时为 "custom"）
    QString presetId() const;
    void setPresetId(const QString &id);

    /// 提示音路径，支持 qrc:/ 与绝对路径；空字符串表示静音
    QString soundPath() const;
    void setSoundPath(const QString &path);

    /// 关闭窗口时是否最小化到托盘，默认开启
    bool minimizeToTray() const;
    void setMinimizeToTray(bool enabled);

private:
    SettingsStore();

    Q_DISABLE_COPY(SettingsStore)
};

#endif // SETTINGSSTORE_H
