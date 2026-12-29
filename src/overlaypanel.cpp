#include "overlaypanel.h"

#include <QHBoxLayout>
#include <QIcon>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPixmap>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

#include <DGuiApplicationHelper>
#include <DPalette>

#include "paletteutils.h"

DGUI_USE_NAMESPACE

namespace {

/// 模糊半径：足以模糊倒计时数字，又不致使 logo 完全失去轮廓
const int kBlurRadius = 50;
/// 蒙版不透明度（0-255）：低于 DTK 默认的 40%，使模糊后的背景可见
const int kMaskAlpha = 90;

} // namespace

OverlayPanel::OverlayPanel(QWidget *parent)
    : DBlurEffectWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_NoSystemBackground, false);

    // 模糊窗口内且位于本控件之下的内容：主界面无法隐藏，也不需要隐藏
    setBlendMode(DBlurEffectWidget::InWindowBlend);
    setRadius(kBlurRadius);

    QVBoxLayout *root = new QVBoxLayout(this);
    // 右侧边距小于左侧，使关闭按钮贴近圆角，避免落在直角区域内
    root->setContentsMargins(20, 8, 14, 10);
    root->setSpacing(6);

    // 标题行：标题居中，右上角关闭
    QWidget *header = new QWidget(this);
    QHBoxLayout *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(0, 4, 0, 0);
    headerLayout->setSpacing(6);

    QLabel *leftSpacer = new QLabel(header);
    leftSpacer->setFixedWidth(24);
    m_titleLabel = new QLabel(header);
    m_titleLabel->setAlignment(Qt::AlignCenter);
    QFont titleFont = m_titleLabel->font();
    titleFont.setPointSizeF(11.5);
    titleFont.setBold(true);
    m_titleLabel->setFont(titleFont);

    m_closeButton = new QToolButton(header);
    m_closeButton->setFixedSize(24, 24);
    m_closeButton->setCursor(Qt::PointingHandCursor);
    m_closeButton->setAutoRaise(true);
    m_closeButton->setIconSize(QSize(15, 15));
    m_closeButton->setToolTip(tr("Close"));
    connect(m_closeButton, &QToolButton::clicked, this, &OverlayPanel::dismiss);

    headerLayout->addWidget(leftSpacer);
    headerLayout->addWidget(m_titleLabel, 1);
    headerLayout->addWidget(m_closeButton);
    root->addWidget(header);

    m_body = new QWidget(this);
    root->addWidget(m_body, 1);

    refreshPalette();
    connect(DGuiApplicationHelper::instance(),
            &DGuiApplicationHelper::applicationPaletteChanged, this, [this]() {
                refreshPalette();
                update();
            });
    // 与主窗口相同：切换主题时 DTK 的调色板延迟更新，此处延后再刷新一次
    connect(DGuiApplicationHelper::instance(), &DGuiApplicationHelper::themeTypeChanged, this,
            [this]() {
                QTimer::singleShot(0, this, [this]() {
                    refreshPalette();
                    update();
                });
            });

    hide();
}

void OverlayPanel::popup()
{
    if (!parentWidget()) {
        return;
    }
    m_closing = false;
    setGeometry(parentWidget()->rect());
    raise();
    show();
    setFocus(Qt::OtherFocusReason);
}

void OverlayPanel::dismiss()
{
    if (m_closing) {
        return;
    }
    m_closing = true;
    hide();
    m_closing = false;
    emit closed();
}

QWidget *OverlayPanel::body() const
{
    return m_body;
}

void OverlayPanel::setTitleText(const QString &title)
{
    m_titleLabel->setText(title);
}

void OverlayPanel::refreshPalette()
{
    if (m_refreshingPalette) {
        return;
    }
    m_refreshingPalette = true;

    DPalette stable = DGuiApplicationHelper::instance()->applicationPalette();
    softenInactive(stable);

    setPalette(stable);

    // 蒙版颜色随主题变化：深色压黑、浅色压白，使模糊背景与控件处于同一色系
    const QColor window = stable.color(QPalette::Active, QPalette::Window);
    setMaskColor(window.lightness() < 128 ? DBlurEffectWidget::DarkColor
                                          : DBlurEffectWidget::LightColor);
    // DTK 默认压至 40%，浅色背景下接近纯色；压至 35% 后可辨认
    // 背后被模糊的 logo、倒计时与按钮，同时保持文字可读
    setMaskAlpha(kMaskAlpha);

    refreshCloseIcon();

    m_refreshingPalette = false;
}

void OverlayPanel::refreshCloseIcon()
{
    if (!m_closeButton) {
        return;
    }

    const int iconSize = 15;
    const qreal dpr = devicePixelRatioF();
    QPixmap pixmap = QIcon::fromTheme(QStringLiteral("window-close"))
                             .pixmap(QSize(qRound(iconSize * dpr), qRound(iconSize * dpr)));
    if (pixmap.isNull()) {
        return;
    }

    pixmap.setDevicePixelRatio(dpr);
    QColor color = palette().color(QPalette::Active, QPalette::WindowText);
    color.setAlphaF(0.9);

    QPainter painter(&pixmap);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(QRectF(0, 0, iconSize, iconSize), color);
    painter.end();

    m_closeButton->setIcon(QIcon(pixmap));
}

void OverlayPanel::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        dismiss();
        return;
    }
    DBlurEffectWidget::keyPressEvent(event);
}

void OverlayPanel::showEvent(QShowEvent *event)
{
    DBlurEffectWidget::showEvent(event);
    setGeometry(parentWidget() ? parentWidget()->rect() : geometry());
}

void OverlayPanel::changeEvent(QEvent *event)
{
    DBlurEffectWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::ThemeChange) {
        refreshPalette();
        update();
    }
}
