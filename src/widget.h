#ifndef WIDGET_H
#define WIDGET_H

#include <DBlurEffectWidget>
#include <DTitlebar>
#include <QList>
#include <QMenu>
#include <QPointer>
#include <QSystemTrayIcon>

DWIDGET_USE_NAMESPACE

class QSoundEffect;
class QActionGroup;
class OverlayPanel;
class countDown;
class topTime;

namespace Ui {
class Widget;
}

/**
 * @file widget.h
 * @brief 主窗口：倒计时显示、工作/休息循环、托盘常驻。
 */
class Widget : public DBlurEffectWidget
{
    Q_OBJECT

public:
    /**
     * @brief 构造主窗口。
     * @param parent 父窗口
     */
    explicit Widget(DBlurEffectWidget *parent = nullptr);

    ~Widget() override;

    /**
     * @brief 获取标题栏控件（与其他窗口共享菜单时使用）。
     * @return 标题栏指针
     */
    DTitlebar *getTitlebar() const;

    /**
     * @brief 从托盘或第二实例唤起：还原窗口并置前。
     */
    void activateWindowFromTray();

    /**
     * @brief 按名称打开覆盖面板，供截图脚本与自检使用。
     * @param name settings / about / customtime
     */
    void showPanelByName(const QString &name);

protected:
    /**
     * @brief 关闭窗口：默认最小化到托盘继续计时。
     * @param event 关闭事件
     */
    void closeEvent(QCloseEvent *event) override;

    /**
     * @brief 跟随应用调色板：DTK 启动时先提供深色默认值，稍后异步切换为真实主题，
     *        显式设置过调色板的控件收不到通知，需在此事件中重新读取。
     * @param event 变化事件
     */
    void changeEvent(QEvent *event) override;

private slots:
    /// 播放 / 暂停
    void toggleRunning();
    /// 重置当前阶段
    void resetPhase();
    /// 刷新倒计时显示
    void refreshCount();
    /// 刷新标题栏时钟
    void refreshTime();
    /// 倒计时归零：提示并切换阶段
    void handleCountdownEnded();
    /// 自定义工作 / 休息时长
    void showCustomTimeDialog();
    /// 打开偏好设置
    void showSettingsDialog();
    /// 打开「关于」
    void showAboutDialog();
    /// 菜单弹出前把「设置」插到「主题」之后、「关于」之前
    void ensureSettingsAction();
    /// 托盘图标点击
    void onTrayActivated(QSystemTrayIcon::ActivationReason reason);

private:
    /// 计时阶段
    enum class Phase {
        Work,   ///< 工作阶段
        Rest    ///< 休息阶段
    };

    void initTitlebar();
    void initTray();
    QMenu *createTimeMenu(QWidget *parent);
    void applyPreset(int workMinutes, int restMinutes, const QString &presetId);
    void updatePresetChecked(const QString &presetId);
    void updatePhaseUi();
    void updatePlayUi();
    void playCueSound();
    /// 关闭到托盘时发一条带本应用图标的通知
    void showTrayTip();
    void showPhaseDialog(const QString &title, const QString &message, Phase nextPhase);
    void openPanel(OverlayPanel *panel);
    /// 面板打开时隐藏标题栏的窗口按钮，避免与面板右上角的关闭按钮重叠
    void setTitlebarButtonsVisible(bool visible);
    /// 主窗口同样处理失焦淡化，浅色模糊背景上仍可辨认
    void applyThemePalette();
    int currentPhaseMinutes() const;
    QString phaseName() const;
    QString formatSeconds(int seconds) const;

    Ui::Widget *ui = nullptr;
    QMenu *m_titleMenu = nullptr;                 ///< 标题栏菜单
    QList<QMenu *> m_timeMenus;                   ///< 所有「时间」子菜单（标题栏 + 托盘）
    QAction *m_settingsAction = nullptr;          ///< 标题栏菜单里的「设置」
    QAction *m_aboutAction = nullptr;             ///< 标题栏菜单里的「关于」（无内置项时自建）
    QSystemTrayIcon *m_tray = nullptr;            ///< 托盘图标
    QMenu *m_trayMenu = nullptr;                  ///< 托盘菜单
    QAction *m_trayPlayAction = nullptr;          ///< 托盘菜单里的播放/暂停
    QSoundEffect *m_soundEffect = nullptr;        ///< 提示音播放器
    countDown *m_countdown = nullptr;             ///< 倒计时模型
    topTime *m_topTime = nullptr;                 ///< 标题栏时钟
    QPointer<OverlayPanel> m_panel;               ///< 当前打开的覆盖面板
    Phase m_phase = Phase::Work;                  ///< 当前阶段
    bool m_running = false;                        ///< 是否正在计时
    bool m_trayTipShown = false;                   ///< 是否已提示过后台运行
    int m_workMinutes = 25;                        ///< 工作时长（分钟）
    int m_restMinutes = 5;                         ///< 休息时长（分钟）
};

#endif // WIDGET_H
