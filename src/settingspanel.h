#ifndef SETTINGSPANEL_H
#define SETTINGSPANEL_H

#include <dtkwidget_global.h>

#include "overlaypanel.h"

DWIDGET_BEGIN_NAMESPACE
class DComboBox;
DWIDGET_END_NAMESPACE

class QCheckBox;
class QSoundEffect;

/**
 * @file settingspanel.h
 * @brief 设置面板：提示音、托盘行为、预设依据。
 *
 * 以覆盖面板形式显示在主界面之上，尺寸与主界面一致；修改即时写入配置，无需保存操作。
 */
class SettingsPanel : public OverlayPanel
{
    Q_OBJECT

public:
    explicit SettingsPanel(QWidget *parent = nullptr);

    ~SettingsPanel() override;

private slots:
    /// 试听当前提示音
    void previewSound();

private:
    void buildUi();
    void reloadSoundList();

    Dtk::Widget::DComboBox *m_soundCombo = nullptr;  ///< 提示音下拉框
    QCheckBox *m_trayCheckBox = nullptr; ///< 关闭窗口最小化到托盘
    QSoundEffect *m_player = nullptr;    ///< 试听播放器
};

#endif // SETTINGSPANEL_H
