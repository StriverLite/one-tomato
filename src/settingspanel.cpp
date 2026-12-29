#include "settingspanel.h"

#include <QCheckBox>
#include <QFile>
#include <QFileInfo>
#include <QFontMetrics>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QSoundEffect>
#include <QToolButton>
#include <QVBoxLayout>

#include <DComboBox>

DWIDGET_USE_NAMESPACE

#include "presets.h"
#include "settingsstore.h"
#include "soundutils.h"

namespace {

/**
 * @brief 可选提示音条目。
 */
struct CueSoundEntry
{
    const char *name;   ///< 显示名称（QT_TR_NOOP 标记，翻译上下文 CueSound）
    const char *path;   ///< 路径；空串表示静音
};

/**
 * @brief 提示音候选。
 *
 * 顺序与 Deepin 控制中心「系统音效」一致（开机、关机、注销、唤醒等），
 * 文件缺失的条目在运行时自动跳过，因此不依赖 sound-theme 包的具体版本。
 */
const CueSoundEntry kCueSounds[] = {
    { QT_TRANSLATE_NOOP("CueSound", "Built-in ding"), ":/audio/ding.wav" },
    { QT_TRANSLATE_NOOP("CueSound", "Startup"), "/usr/share/sounds/deepin/stereo/desktop-login.wav" },
    { QT_TRANSLATE_NOOP("CueSound", "Shutdown"), "/usr/share/sounds/deepin/stereo/system-shutdown.wav" },
    { QT_TRANSLATE_NOOP("CueSound", "Logout"), "/usr/share/sounds/deepin/stereo/desktop-logout.wav" },
    { QT_TRANSLATE_NOOP("CueSound", "Wake up"), "/usr/share/sounds/deepin/stereo/suspend-resume.wav" },
    { QT_TRANSLATE_NOOP("CueSound", "Volume change"), "/usr/share/sounds/deepin/stereo/audio-volume-change.wav" },
    { QT_TRANSLATE_NOOP("CueSound", "Notification"), "/usr/share/sounds/deepin/stereo/message.wav" },
    { QT_TRANSLATE_NOOP("CueSound", "Low battery"), "/usr/share/sounds/deepin/stereo/power-unplug-battery-low.wav" },
    { QT_TRANSLATE_NOOP("CueSound", "Send icon to desktop"),
      "/usr/share/sounds/deepin/stereo/x-deepin-app-sent-to-desktop.wav" },
    { QT_TRANSLATE_NOOP("CueSound", "Empty trash"), "/usr/share/sounds/deepin/stereo/trash-empty.wav" },
    { QT_TRANSLATE_NOOP("CueSound", "Power plugged"), "/usr/share/sounds/deepin/stereo/power-plug.wav" },
    { QT_TRANSLATE_NOOP("CueSound", "Power unplugged"), "/usr/share/sounds/deepin/stereo/power-unplug.wav" },
    { QT_TRANSLATE_NOOP("CueSound", "Device added"), "/usr/share/sounds/deepin/stereo/device-added.wav" },
    { QT_TRANSLATE_NOOP("CueSound", "Device removed"), "/usr/share/sounds/deepin/stereo/device-removed.wav" },
    { QT_TRANSLATE_NOOP("CueSound", "Error"), "/usr/share/sounds/deepin/stereo/dialog-error.wav" },
    { QT_TRANSLATE_NOOP("CueSound", "Silent"), "" },
};

/// 提示音候选数量
const int kCueSoundCount = static_cast<int>(sizeof(kCueSounds) / sizeof(kCueSounds[0]));

/// 提示音显示名（翻译上下文固定为 CueSound）
QString cueSoundName(const CueSoundEntry &entry)
{
    return QCoreApplication::translate("CueSound", entry.name);
}

} // namespace

SettingsPanel::SettingsPanel(QWidget *parent)
    : OverlayPanel(parent)
    , m_player(new QSoundEffect(this))
{
    setTitleText(tr("Preferences"));
    m_player->setVolume(0.8);
    buildUi();
}

SettingsPanel::~SettingsPanel() = default;

void SettingsPanel::buildUi()
{
    QVBoxLayout *layout = new QVBoxLayout(body());
    layout->setContentsMargins(6, 4, 6, 0);
    layout->setSpacing(6);

    // 提示音选择 + 试听
    QWidget *soundRow = new QWidget(body());
    QHBoxLayout *soundLayout = new QHBoxLayout(soundRow);
    soundLayout->setContentsMargins(0, 0, 0, 0);
    soundLayout->setSpacing(8);

    QLabel *soundLabel = new QLabel(tr("Cue sound"), soundRow);
    m_soundCombo = new DComboBox(soundRow);
    m_soundCombo->setMinimumHeight(30);
    reloadSoundList();

    QToolButton *previewButton = new QToolButton(soundRow);
    previewButton->setFixedSize(30, 30);
    previewButton->setCursor(Qt::PointingHandCursor);
    previewButton->setAutoRaise(true);
    previewButton->setIcon(QIcon::fromTheme(QStringLiteral("media-playback-start")));
    previewButton->setIconSize(QSize(16, 16));
    previewButton->setToolTip(tr("Preview"));
    connect(previewButton, &QToolButton::clicked, this, &SettingsPanel::previewSound);
    connect(m_soundCombo, QOverload<int>::of(&DComboBox::currentIndexChanged), this, [this](int) {
        SettingsStore::instance().setSoundPath(m_soundCombo->currentData().toString());
    });

    soundLayout->addWidget(soundLabel);
    soundLayout->addWidget(m_soundCombo, 1);
    soundLayout->addWidget(previewButton);
    layout->addWidget(soundRow);

    // 托盘行为
    m_trayCheckBox = new QCheckBox(tr("Minimize to tray when the window is closed"), body());
    m_trayCheckBox->setChecked(SettingsStore::instance().minimizeToTray());
    connect(m_trayCheckBox, &QCheckBox::toggled, this, [](bool checked) {
        SettingsStore::instance().setMinimizeToTray(checked);
    });
    layout->addWidget(m_trayCheckBox);

    QFrame *line = new QFrame(body());
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Plain);
    line->setStyleSheet(QStringLiteral("color:palette(mid);"));
    layout->addWidget(line);

    // 预设与短出处：左边时长·名称，右边文献；两列各自对齐
    QLabel *presetTitle = new QLabel(
            tr("Time presets and evidence (full references in About)"), body());
    QFont titleFont = presetTitle->font();
    titleFont.setBold(true);
    titleFont.setPointSizeF(titleFont.pointSizeF() - 0.5);
    presetTitle->setFont(titleFont);
    layout->addWidget(presetTitle);

    QFont nameFont = body()->font();
    nameFont.setPointSizeF(nameFont.pointSizeF() - 1.2);
    nameFont.setBold(true);
    QFont citationFont = body()->font();
    citationFont.setPointSizeF(citationFont.pointSizeF() - 1.8);

    // 「·」对齐需按像素补空格，先量出最宽的时长前缀
    const QFontMetrics nameMetrics(nameFont);
    int prefixWidth = 0;
    for (int i = 0; i < kWorkRestPresetCount; ++i) {
        const WorkRestPreset &preset = kWorkRestPresets[i];
        const QString prefix = QStringLiteral("%1 / %2 %3")
                                       .arg(preset.workMinutes)
                                       .arg(preset.restMinutes)
                                       .arg(tr("min"));
        prefixWidth = qMax(prefixWidth, nameMetrics.horizontalAdvance(prefix));
    }

    QGridLayout *presetGrid = new QGridLayout;
    presetGrid->setContentsMargins(0, 0, 0, 0);
    presetGrid->setHorizontalSpacing(12);
    presetGrid->setVerticalSpacing(5);
    for (int i = 0; i < kWorkRestPresetCount; ++i) {
        const WorkRestPreset &preset = kWorkRestPresets[i];
        const QString prefix = presetPaddedPrefix(QStringLiteral("%1 / %2 %3")
                                                          .arg(preset.workMinutes)
                                                          .arg(preset.restMinutes)
                                                          .arg(tr("min")),
                                                  prefixWidth, nameMetrics);

        QLabel *nameLabel = new QLabel(prefix + QStringLiteral(" · ") + presetDisplayName(preset),
                                       body());
        nameLabel->setFont(nameFont);
        presetGrid->addWidget(nameLabel, i, 0);

        // 出处显示为链接，点击后打开对应文献的 DOI 页面
        QLabel *citationLabel = new QLabel(
                QStringLiteral("<a href=\"%1\">%2</a>")
                        .arg(QString::fromLatin1(preset.sourceUrl))
                        .arg(QString::fromUtf8(preset.citation)),
                body());
        citationLabel->setTextFormat(Qt::RichText);
        citationLabel->setOpenExternalLinks(true);
        citationLabel->setCursor(Qt::PointingHandCursor);
        citationLabel->setFont(citationFont);
        presetGrid->addWidget(citationLabel, i, 1, Qt::AlignLeft | Qt::AlignVCenter);
    }
    presetGrid->setColumnStretch(1, 1);

    QWidget *presetWidget = new QWidget(body());
    presetWidget->setLayout(presetGrid);
    layout->addWidget(presetWidget);
    layout->addStretch();
}

void SettingsPanel::reloadSoundList()
{
    const QString currentPath = SettingsStore::instance().soundPath();
    bool currentFound = false;

    for (int i = 0; i < kCueSoundCount; ++i) {
        const QString path = QString::fromUtf8(kCueSounds[i].path);
        if (!path.isEmpty() && !path.startsWith(QLatin1Char(':')) && !QFile::exists(path)) {
            continue;
        }
        m_soundCombo->addItem(cueSoundName(kCueSounds[i]), path);
        if (path == currentPath) {
            currentFound = true;
        }
    }
    if (!currentFound && !currentPath.isEmpty()) {
        m_soundCombo->addItem(tr("Custom: %1").arg(QFileInfo(currentPath).fileName()), currentPath);
    }
    const int index = m_soundCombo->findData(currentPath);
    m_soundCombo->setCurrentIndex(index >= 0 ? index : 0);
}

void SettingsPanel::previewSound()
{
    const QString path = m_soundCombo->currentData().toString();
    if (path.isEmpty()) {
        return;
    }
    const QUrl source = cueSoundUrl(path);
    if (m_player->source() != source) {
        m_player->setSource(source);
    }
    m_player->play();
}
