#include "widget.h"
#include "ui_widget.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QCloseEvent>
#include <QDebug>
#include <QDesktopWidget>
#include <QCursor>
#include <QFontMetrics>
#include <QIcon>
#include <QSoundEffect>
#include <QStringList>
#include <QTimer>

#include <DApplication>
#include <DDialog>
#include <DGuiApplicationHelper>
#include <DMenu>
#include <DNotifySender>

#include "aboutpanel.h"
#include "countdown.h"
#include "customtimepanel.h"
#include "iconactionbutton.h"
#include "overlaypanel.h"
#include "paletteutils.h"
#include "presets.h"
#include "settingspanel.h"
#include "settingsstore.h"
#include "soundutils.h"
#include "toptime.h"

DWIDGET_USE_NAMESPACE

namespace {

/// 应用图标资源
const char kAppIconPath[] = ":/icon/icon/com.striverlite.onetomato.svg";

/// 应用标识：用于通知取图标并关联桌面文件
const char kAppId[] = "com.striverlite.onetomato";

/// 工作时长上限（分钟）
const int kMaxWorkMinutes = 180;
/// 休息时长上限（分钟）
const int kMaxRestMinutes = 60;

/**
 * @brief 「时间」子菜单。
 *
 * Qt 依据父菜单条目的几何位置摆放子菜单，而父菜单可能已被窗口管理器移动至屏幕边缘，
 * 计算结果随即失效，子菜单会覆盖父菜单或超出屏幕边缘。
 * 因此在显示后按父菜单的实际位置重新贴边摆放，右侧空间不足时改置于左侧。
 * 托盘菜单由 dde-shell 渲染，不经过此类。
 *
 * 子菜单在鼠标离开后立即收起（Qt 默认保持展开）。弹出式菜单持有指针抓取，
 * 收不到 Leave 事件，因此以定时器轮询光标位置。
 */
class TimeMenu : public DMenu
{
public:
    explicit TimeMenu(QWidget *parent = nullptr)
        : DMenu(parent)
    {
        m_pointerWatch = new QTimer(this);
        m_pointerWatch->setInterval(120);
        connect(m_pointerWatch, &QTimer::timeout, this, [this]() {
            // 父菜单可能已被窗口管理器移动，因此每次定时器触发都重新贴边；
            // 位置未变时 move() 为空操作，不会引起抖动。
            placeNextToParent();
            checkPointer();
        });
    }

protected:
    void showEvent(QShowEvent *event) override
    {
        DMenu::showEvent(event);
        placeNextToParent();
        // Qt 与窗口管理器均可能在 show 之后才完成菜单定位，因此再执行一次。
        QTimer::singleShot(0, this, [this]() { placeNextToParent(); });
        m_pointerWatch->start();
    }

    void hideEvent(QHideEvent *event) override
    {
        m_pointerWatch->stop();
        DMenu::hideEvent(event);
    }

private:
    void placeNextToParent()
    {
        QWidget *parentMenu = parentWidget();
        if (!parentMenu || !parentMenu->isVisible()) {
            return;
        }

        const QRect anchor = parentMenu->geometry();
        const QRect screen = QApplication::desktop()->availableGeometry(parentMenu);

        // 优先置于父菜单右侧，右侧空间不足时改置左侧
        int x = anchor.right() + 1;
        if (x + width() > screen.right()) {
            x = anchor.left() - width() - 1;
        }
        x = qBound(screen.left(), x, qMax(screen.left(), screen.right() - width() + 1));

        // 纵向与父菜单顶端对齐，超出屏幕范围时向上收拢
        const int y = qBound(screen.top(), anchor.top(),
                             qMax(screen.top(), screen.bottom() - height() + 1));

        move(x, y);
    }

    /**
     * @brief 光标离开子菜单与父菜单后收起。
     *
     * 光标位于父菜单上时不收起：切换至其他条目时 Qt 会关闭子菜单，
     * 停留在本条目上时子菜单应保持展开。
     */
    void checkPointer()
    {
        const QPoint cursor = QCursor::pos();
        if (frameGeometry().contains(cursor)) {
            return;
        }
        QWidget *parentMenu = parentWidget();
        if (parentMenu && parentMenu->isVisible() && parentMenu->frameGeometry().contains(cursor)) {
            return;
        }
        hide();
    }

    QTimer *m_pointerWatch = nullptr;  ///< 光标离开检测
};

} // namespace

Widget::Widget(DBlurEffectWidget *parent)
    : DBlurEffectWidget(parent)
    , ui(new Ui::Widget)
{
    ui->setupUi(this);

    setWindowTitle(tr("One Tomato"));
    setWindowIcon(QIcon(kAppIconPath));
    // 由窗口管理器实现「窗口背后」的实时模糊，蒙版透明度采用 DTK 默认值
    // （支持模糊时约 40%，不支持时退化为接近不透明），不再手工指定
    setBlendMode(DBlurEffectWidget::BehindWindowBlend);
    setFixedSize(470, 265);
    setWindowFlags(windowFlags() & ~Qt::WindowMaximizeButtonHint);

    applyThemePalette();
    connect(DGuiApplicationHelper::instance(),
            &DGuiApplicationHelper::applicationPaletteChanged, this,
            [this]() { applyThemePalette(); });
    // 系统切换深浅色时，DTK 的 applicationPalette() 为惰性生成：
    // 信号发出时读取到的仍是旧调色板，主界面停留在旧主题上，
    // 而之后新建的面板已是新主题，同一窗口内深浅配色不一致。
    // 延后至下一轮事件循环再读取，二者即可保持一致。
    connect(DGuiApplicationHelper::instance(), &DGuiApplicationHelper::themeTypeChanged, this,
            [this]() {
                QTimer::singleShot(0, this, [this]() {
                    applyThemePalette();
                    updatePhaseUi();
                });
            });

    initTitlebar();

    m_countdown = new countDown(this);
    m_topTime = new topTime(this);
    m_soundEffect = new QSoundEffect(this);
    m_soundEffect->setVolume(1.0);

    connect(m_countdown, &countDown::refreshed, this, &Widget::refreshCount);
    connect(m_countdown, &countDown::ended, this, &Widget::handleCountdownEnded);
    connect(m_topTime, &topTime::refreshed, this, &Widget::refreshTime);
    connect(ui->btnPlay, &QAbstractButton::clicked, this, &Widget::toggleRunning);
    connect(ui->btnReset, &QAbstractButton::clicked, this, &Widget::resetPhase);

    ui->btnReset->setIconType(IconActionButton::Icon::Reset);

    // 恢复上次使用的时长与预设
    const SettingsStore &settings = SettingsStore::instance();
    m_workMinutes = qBound(1, settings.workMinutes(), kMaxWorkMinutes);
    m_restMinutes = qBound(1, settings.restMinutes(), kMaxRestMinutes);
    m_countdown->mem = m_countdown->ms = m_workMinutes * 60;

    initTray();
    updatePresetChecked(settings.presetId());
    updatePhaseUi();
    updatePlayUi();
    refreshCount();
    refreshTime();
}

Widget::~Widget()
{
    delete ui;
}

DTitlebar *Widget::getTitlebar() const
{
    return ui->titlebar;
}

void Widget::changeEvent(QEvent *event)
{
    DBlurEffectWidget::changeEvent(event);
    // 应用调色板变化（含 DTK 启动后补上的真实主题）会广播到此事件；
    // 自身调用 setPalette 仅产生 PaletteChange，不会再次进入本分支
    if (event->type() == QEvent::ApplicationPaletteChange || event->type() == QEvent::ThemeChange) {
        applyThemePalette();
        updatePhaseUi();
    }
}

void Widget::activateWindowFromTray()
{
    if (isMinimized()) {
        showNormal();
    } else {
        show();
    }
    raise();
    activateWindow();
}

void Widget::showPanelByName(const QString &name)
{
    if (name == QStringLiteral("settings")) {
        showSettingsDialog();
    } else if (name == QStringLiteral("about")) {
        showAboutDialog();
    } else if (name == QStringLiteral("customtime")) {
        showCustomTimeDialog();
    } else if (name == QStringLiteral("presets") && !m_timeMenus.isEmpty()) {
        QMenu *timeMenu = m_timeMenus.first();
        timeMenu->popup(mapToGlobal(QPoint(width() / 2 - 140, height() / 2 - 90)));
    } else if (name == QStringLiteral("menu")) {
        ensureSettingsAction();
        m_titleMenu->popup(mapToGlobal(QPoint(width() - 180, 50)));
    }
}

void Widget::initTitlebar()
{
    ui->titlebar->setFixedHeight(50);
    ui->titlebar->setBackgroundTransparent(true);
    ui->titlebar->setIcon(QIcon(kAppIconPath));
    ui->titlebar->setTitle(QString());

    m_titleMenu = new QMenu(this);
    m_titleMenu->addMenu(createTimeMenu(m_titleMenu));
    ui->titlebar->setMenu(m_titleMenu);

    // DTK 会将「主题 / 关于 / 退出」追加到自定义菜单之后，
    // 此处每次弹出前将「设置」插入到「主题」之后、「关于」之前。
    connect(m_titleMenu, &QMenu::aboutToShow, this, &Widget::ensureSettingsAction);
}

QMenu *Widget::createTimeMenu(QWidget *parent)
{
    TimeMenu *menu = new TimeMenu(parent);
    menu->setTitle(tr("Time"));
    QActionGroup *group = new QActionGroup(menu);
    group->setExclusive(true);

    // 使「·」对齐：先将所有条目的时长前缀按像素补齐至同一宽度，整体保持左对齐
    const QFontMetrics metrics(menu->font());
    int prefixWidth = 0;
    for (int i = 0; i < kWorkRestPresetCount; ++i) {
        const WorkRestPreset &preset = kWorkRestPresets[i];
        const QString prefix = QStringLiteral("%1 / %2 %3")
                                       .arg(preset.workMinutes)
                                       .arg(preset.restMinutes)
                                       .arg(tr("min"));
        prefixWidth = qMax(prefixWidth, metrics.horizontalAdvance(prefix));
    }

    for (int i = 0; i < kWorkRestPresetCount; ++i) {
        const WorkRestPreset &preset = kWorkRestPresets[i];
        const QString prefix = presetPaddedPrefix(QStringLiteral("%1 / %2 %3")
                                                          .arg(preset.workMinutes)
                                                          .arg(preset.restMinutes)
                                                          .arg(tr("min")),
                                                  prefixWidth, metrics);

        const QString label = prefix + QStringLiteral(" · ") + presetDisplayName(preset);
        QAction *action = menu->addAction(label);
        action->setData(QString::fromLatin1(preset.id));
        action->setProperty("baseText", label);
        action->setToolTip(presetEvidenceText(preset));
        group->addAction(action);
        connect(action, &QAction::triggered, this, [this, preset]() {
            applyPreset(preset.workMinutes, preset.restMinutes, QString::fromLatin1(preset.id));
        });
    }

    menu->addSeparator();
    QAction *customAction = menu->addAction(tr("Custom time..."));
    customAction->setData(QStringLiteral("custom"));
    customAction->setProperty("baseText", tr("Custom time..."));
    group->addAction(customAction);
    connect(customAction, &QAction::triggered, this, &Widget::showCustomTimeDialog);

    m_timeMenus.append(menu);
    return menu;
}

void Widget::ensureSettingsAction()
{
    if (m_settingsAction) {
        return;
    }

    QAction *aboutAction = nullptr;
    const QString aboutText = QCoreApplication::translate("TitleBarMenu", "About");
    for (QAction *action : m_titleMenu->actions()) {
        // DTK 内置「关于」的文案取自 TitleBarMenu 上下文，语言不同时按固定文案匹配
        if (action->text() == aboutText || action->text() == QStringLiteral("关于")) {
            aboutAction = action;
            break;
        }
    }

    // 内置项可能稍后才追加，未找到时推迟至下一次弹出再处理
    if (!aboutAction && m_titleMenu->actions().size() < 4) {
        return;
    }

    m_settingsAction = new QAction(tr("Preferences"), m_titleMenu);
    connect(m_settingsAction, &QAction::triggered, this, &Widget::showSettingsDialog);

    if (aboutAction) {
        // 内置「关于」保持不变（DTK 内部持有该动作，删除会导致菜单二次弹出时崩溃），
        // 仅接管其触发行为，点击后打开本应用的关于面板。
        disconnect(aboutAction, nullptr, nullptr, nullptr);
        connect(aboutAction, &QAction::triggered, this, &Widget::showAboutDialog);
        m_titleMenu->insertSeparator(aboutAction);
        m_titleMenu->insertAction(aboutAction, m_settingsAction);
    } else {
        m_aboutAction = new QAction(tr("About"), m_titleMenu);
        connect(m_aboutAction, &QAction::triggered, this, &Widget::showAboutDialog);
        m_titleMenu->addSeparator();
        m_titleMenu->addAction(m_settingsAction);
        m_titleMenu->addAction(m_aboutAction);
    }
}

void Widget::initTray()
{
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        qWarning() << "system tray is not available, close button will quit the application";
        return;
    }

    m_tray = new QSystemTrayIcon(this);
    m_tray->setIcon(QIcon(kAppIconPath));
    m_tray->setToolTip(tr("One Tomato"));

    m_trayMenu = new DMenu(this);

    QAction *showAction = m_trayMenu->addAction(tr("Show main window"));
    connect(showAction, &QAction::triggered, this, &Widget::activateWindowFromTray);

    m_trayPlayAction = m_trayMenu->addAction(tr("Start"));
    connect(m_trayPlayAction, &QAction::triggered, this, &Widget::toggleRunning);

    QAction *resetAction = m_trayMenu->addAction(tr("Reset"));
    connect(resetAction, &QAction::triggered, this, &Widget::resetPhase);

    m_trayMenu->addMenu(createTimeMenu(m_trayMenu));

    m_trayMenu->addSeparator();
    QAction *settingsAction = m_trayMenu->addAction(tr("Preferences"));
    connect(settingsAction, &QAction::triggered, this, &Widget::showSettingsDialog);

    QAction *aboutAction = m_trayMenu->addAction(tr("About"));
    connect(aboutAction, &QAction::triggered, this, &Widget::showAboutDialog);

    m_trayMenu->addSeparator();
    QAction *quitAction = m_trayMenu->addAction(tr("Quit"));
    connect(quitAction, &QAction::triggered, qApp, &QApplication::quit);

    m_tray->setContextMenu(m_trayMenu);
    connect(m_tray, &QSystemTrayIcon::activated, this, &Widget::onTrayActivated);
    m_tray->show();
}

void Widget::onTrayActivated(QSystemTrayIcon::ActivationReason reason)
{
    if (reason != QSystemTrayIcon::Trigger && reason != QSystemTrayIcon::DoubleClick) {
        return;
    }
    if (isVisible()) {
        hide();
    } else {
        activateWindowFromTray();
    }
}

void Widget::toggleRunning()
{
    if (m_running) {
        m_running = false;
        m_countdown->stop();
    } else {
        if (m_countdown->ms <= 0) {
            m_countdown->ms = currentPhaseMinutes() * 60;
        }
        m_running = true;
        m_countdown->start();
    }
    updatePlayUi();
    refreshCount();
}

void Widget::resetPhase()
{
    m_running = false;
    m_countdown->stop();
    m_countdown->mem = m_countdown->ms = currentPhaseMinutes() * 60;
    updatePlayUi();
    refreshCount();
}

void Widget::refreshCount()
{
    const QString timeText = formatSeconds(qMax(0, m_countdown->ms));
    ui->time->setText(timeText);
    if (m_tray) {
        m_tray->setToolTip(tr("%1 · %2 left").arg(phaseName(), timeText));
    }
}

void Widget::refreshTime()
{
    ui->titlebar->setTitle(m_topTime->str);
}

void Widget::handleCountdownEnded()
{
    m_running = false;
    updatePlayUi();

    const bool workFinished = (m_phase == Phase::Work);
    const Phase nextPhase = workFinished ? Phase::Rest : Phase::Work;
    const QString title = workFinished ? tr("Work session finished") : tr("Break finished");
    const QString message = workFinished
            ? tr("Take a %1-minute break. Click OK to start the break.").arg(m_restMinutes)
            : tr("Break is over. Click OK to start a %1-minute work session.").arg(m_workMinutes);

    playCueSound();
    // 不额外发送系统通知：Deepin 通知服务会自行播放通知音，
    // 与程序提示音叠加后无法区分来源
    showPhaseDialog(title, message, nextPhase);
}

void Widget::showPhaseDialog(const QString &title, const QString &message, Phase nextPhase)
{
    DDialog dialog(this);
    dialog.setWindowFlag(Qt::WindowStaysOnTopHint, true);
    dialog.setIcon(QIcon(kAppIconPath));
    dialog.setTitle(title);
    dialog.setMessage(message);
    dialog.addButton(tr("OK"), true, DDialog::ButtonRecommend);
    dialog.show();
    dialog.raise();
    dialog.activateWindow();

    const bool accepted = (dialog.exec() == 0);
    if (accepted) {
        m_phase = nextPhase;
        m_countdown->mem = m_countdown->ms = currentPhaseMinutes() * 60;
        m_running = true;
        m_countdown->start();
    } else {
        m_countdown->mem = m_countdown->ms = currentPhaseMinutes() * 60;
        m_running = false;
    }

    updatePhaseUi();
    updatePlayUi();
    refreshCount();
}

void Widget::applyThemePalette()
{
    QPalette palette = DGuiApplicationHelper::instance()->applicationPalette();
    softenInactive(palette);
    setPalette(palette);
}

void Widget::openPanel(OverlayPanel *panel)
{
    if (!panel) {
        return;
    }
    if (m_panel) {
        m_panel->hide();
        m_panel->deleteLater();
    }
    m_panel = panel;
    panel->setParent(this);

    // 主界面内容保持可见：面板使用 InWindowBlend，将下方的 logo 与倒计时
    // 实时模糊为背景，计时过程中该背景同步变化。
    // 标题栏的最小化 / 关闭按钮会在面板右上角透出，与面板自身的关闭按钮重叠，
    // 因此面板打开期间隐藏上述窗口按钮（图标与时钟仍会透出）
    setTitlebarButtonsVisible(false);
    panel->popup();
    connect(panel, &OverlayPanel::closed, this, [this, panel]() {
        setTitlebarButtonsVisible(true);
        panel->deleteLater();
    });
}

void Widget::setTitlebarButtonsVisible(bool visible)
{
    // 最大化按钮已被移除，此处仅切换「菜单 / 最小化 / 关闭」三个按钮
    const char *names[] = {"DTitlebarDWindowOptionButton", "DTitlebarDWindowMinButton",
                           "DTitlebarDWindowCloseButton"};
    for (const char *name : names) {
        if (QWidget *button = ui->titlebar->findChild<QWidget *>(QString::fromLatin1(name))) {
            button->setVisible(visible);
        }
    }
}

void Widget::showCustomTimeDialog()
{
    activateWindowFromTray();
    auto *panel = new CustomTimePanel(m_workMinutes, m_restMinutes, this);
    connect(panel, &CustomTimePanel::timeConfirmed, this,
            [this](int workMinutes, int restMinutes) {
                applyPreset(workMinutes, restMinutes, QStringLiteral("custom"));
            });
    openPanel(panel);
}

void Widget::showSettingsDialog()
{
    activateWindowFromTray();
    openPanel(new SettingsPanel(this));
}

void Widget::showAboutDialog()
{
    activateWindowFromTray();
    openPanel(new AboutPanel(this));
}

void Widget::applyPreset(int workMinutes, int restMinutes, const QString &presetId)
{
    m_workMinutes = qBound(1, workMinutes, kMaxWorkMinutes);
    m_restMinutes = qBound(1, restMinutes, kMaxRestMinutes);

    SettingsStore &settings = SettingsStore::instance();
    settings.setWorkMinutes(m_workMinutes);
    settings.setRestMinutes(m_restMinutes);
    settings.setPresetId(presetId);

    m_phase = Phase::Work;
    m_running = false;
    m_countdown->stop();
    m_countdown->mem = m_countdown->ms = m_workMinutes * 60;

    updatePresetChecked(presetId);
    updatePhaseUi();
    updatePlayUi();
    refreshCount();
}

void Widget::updatePresetChecked(const QString &presetId)
{
    for (QMenu *menu : m_timeMenus) {
        for (QAction *action : menu->actions()) {
            const QVariant baseText = action->property("baseText");
            if (!baseText.isValid()) {
                continue;
            }
            const bool current = (action->data().toString() == presetId);
            action->setText(baseText.toString() + (current ? QStringLiteral("  ✓") : QString()));
        }
    }
}

void Widget::updatePhaseUi()
{
    ui->phase->setText(tr("%1 · %2 min").arg(phaseName()).arg(currentPhaseMinutes()));

    // 「工作 · 30 分钟」为次要文字，透明度压至 55%。
    // 颜色不能固定在样式表中，否则窗口失焦时该文字不会随之变淡。
    // 此处将聚焦 / 失焦两种颜色均写入调色板，由 Qt 按窗口激活状态选取。
    const QPalette appPalette = palette();
    QColor activeColor = m_phase == Phase::Rest
            ? QColor(44, 165, 141)
            : appPalette.color(QPalette::Active, QPalette::WindowText);
    QColor inactiveColor = m_phase == Phase::Rest
            ? QColor(44, 165, 141)
            : appPalette.color(QPalette::Inactive, QPalette::WindowText);
    if (m_phase != Phase::Rest) {
        activeColor.setAlphaF(0.62);
        inactiveColor.setAlphaF(0.62);
    }

    QPalette phasePalette = appPalette;
    phasePalette.setColor(QPalette::Active, QPalette::WindowText, activeColor);
    phasePalette.setColor(QPalette::Inactive, QPalette::WindowText, inactiveColor);
    ui->phase->setPalette(phasePalette);
}

void Widget::updatePlayUi()
{
    ui->btnPlay->setIconType(m_running ? IconActionButton::Icon::Pause
                                       : IconActionButton::Icon::Play);
    ui->btnPlay->setToolTip(m_running ? tr("Pause") : tr("Play"));
    if (m_trayPlayAction) {
        m_trayPlayAction->setText(m_running ? tr("Pause") : tr("Start"));
    }
}

void Widget::playCueSound()
{
    const QString path = SettingsStore::instance().soundPath();
    if (path.isEmpty()) {
        return;
    }
    const QUrl source = cueSoundUrl(path);
    if (m_soundEffect->source() != source) {
        m_soundEffect->setSource(source);
    }
    m_soundEffect->play();
}

int Widget::currentPhaseMinutes() const
{
    return m_phase == Phase::Work ? m_workMinutes : m_restMinutes;
}

QString Widget::phaseName() const
{
    return m_phase == Phase::Work ? tr("Work") : tr("Break");
}

QString Widget::formatSeconds(int seconds) const
{
    return QStringLiteral("%1:%2")
            .arg(seconds / 60, 2, 10, QLatin1Char('0'))
            .arg(seconds % 60, 2, 10, QLatin1Char('0'));
}

void Widget::closeEvent(QCloseEvent *event)
{
    if (SettingsStore::instance().minimizeToTray() && m_tray && m_tray->isVisible()) {
        event->ignore();
        hide();
        if (!m_trayTipShown) {
            showTrayTip();
            m_trayTipShown = true;
        }
        return;
    }

    event->accept();
    qApp->quit();
}

void Widget::showTrayTip()
{
    // 不使用 QSystemTrayIcon::showMessage：其通知不带 app_icon，通知中心
    // 只能回退到通用「i」图标。此处显式指定应用 id 以获取图标，并通过
    // desktop-entry 将通知关联到本应用的桌面文件，通知列表中也显示正确图标。
    QVariantMap hints;
    hints.insert(QStringLiteral("desktop-entry"), QString::fromLatin1(kAppId));
    Dtk::Core::DUtil::DNotifySender(tr("One Tomato"))
            .appName(tr("One Tomato"))
            .appIcon(QString::fromLatin1(kAppId))
            .appBody(tr("The timer keeps running in the system tray."))
            .timeOut(3000)
            .hints(hints)
            .call();
}
