#include "aboutpanel.h"

#include <QAbstractTextDocumentLayout>
#include <QCoreApplication>
#include <QDateTime>
#include <QElapsedTimer>
#include <QFont>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLinearGradient>
#include <QPainter>
#include <QPixmap>
#include <QResizeEvent>
#include <QTextBlock>
#include <QTextBlockFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTimer>
#include <QVBoxLayout>
#include <QWheelEvent>

namespace {

/// 应用图标资源
const char kAppIconPath[] = ":/icon/icon/com.striverlite.onetomato.svg";
/// 项目主页地址
const char kRepositoryUrl[] = "https://github.com/StriverLite/one-tomato";
/// 上游 Gitee 项目页，贡献者名单的来源
const char kUpstreamGiteeUrl[] = "https://gitee.com/deepin-opensource/one-tomato";
/// Deepin 标志（浅色 / 深色两版）
const char kDeepinLogoLight[] = "/usr/share/deepin/distribution/distribution_logo_light.svg";
const char kDeepinLogoDark[] = "/usr/share/deepin/distribution/distribution_logo.svg";
/// 鸣谢与参考文献正文
const char kCreditsHtml[] = R"HTML(
<p><b>鸣谢</b></p>
<p>Deepin 社区 @gbwater —— 上游版本的开发与测试协助</p>
<p>Qt 5 与 Deepin Tool Kit（DTK）—— 界面框架、窗口圆角与模糊区域接口</p>
<p>KWin 的 blur 特效 —— 面板背后的实时毛玻璃</p>
<p><b>参考文献</b></p>
<p>[1] Ariga, A., &amp; Lleras, A. (2011). Brief and rare mental “breaks” keep you focused.
<i>Cognition</i>, 118(3), 439–443. doi:10.1016/j.cognition.2010.12.007</p>
<p>[2] Lim, J., &amp; Kwok, K. (2016). The effects of varying break length on attention and time on
task. <i>Human Factors</i>, 58(3), 472–481. doi:10.1177/0018720815617395</p>
<p>[3] Lim, J., Teng, J., Wong, K. F., &amp; Chee, M. W. L. (2016). Modulating rest-break length
induces differential recruitment of automatic and controlled attentional processes upon task
reengagement. <i>NeuroImage</i>, 134, 64–73. doi:10.1016/j.neuroimage.2016.03.077</p>
<p>[4] Albulescu, P., Macsinga, I., Rusu, A., Sulea, C., Bodnaru, A., &amp; Tulbure, B. T. (2022).
“Give me a break!” A systematic review and meta-analysis on the efficacy of micro-breaks for
increasing well-being and performance. <i>PLOS ONE</i>, 17(8), e0272460.
doi:10.1371/journal.pone.0272460</p>
<p>[5] Balci, R., &amp; Aghazadeh, F. (2004). Effects of exercise breaks on performance, muscular
load, and perceived discomfort in data entry and cognitive tasks.
<i>Computers &amp; Industrial Engineering</i>, 46(3), 399–411. doi:10.1016/j.cie.2004.01.003</p>
<p>[6] Kleitman, N. (1963). <i>Sleep and Wakefulness</i>. University of Chicago Press.</p>
<p>[7] Loch, F., Hof zum Berge, A., Ferrauti, A., Meyer, T., Pfeiffer, M., &amp; Kellmann, M. (2020).
Acute effects of mental recovery strategies after a mentally fatiguing task.
<i>Frontiers in Psychology</i>, 11, 558856. doi:10.3389/fpsyg.2020.558856</p>
)HTML";

/**
 * @brief 滚动鸣谢区。
 *
 * 正文由 QTextDocument 排版一次并渲染为 pixmap，每帧仅做一次贴图平移。
 * 若直接用 QLabel 富文本滚动，每帧都需重新排版与绘制，滚动会出现顿挫。
 * 鼠标移入时暂停滚动，此时可用滚轮手动查看；移出后从当前像素位置继续。
 */
class CreditsMarquee : public QWidget
{
public:
    explicit CreditsMarquee(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        QFont textFont = font();
        // 与上方两列字段的值保持同一字号，滚动区字号与正文一致
        textFont.setPointSizeF(textFont.pointSizeF() - 1.8);

        m_document = new QTextDocument(this);
        m_document->setDefaultFont(textFont);
        m_document->setDocumentMargin(0);
        m_document->setDefaultStyleSheet(QStringLiteral("p { margin: 0; }"));
        m_document->setHtml(QString::fromUtf8(kCreditsHtml));
        tidyParagraphs();

        setCursor(Qt::ArrowCursor);
        m_timer = new QTimer(this);
        m_timer->setInterval(16);
        connect(m_timer, &QTimer::timeout, this, [this]() { advance(); });
        m_clock.start();
        m_timer->start();
    }

protected:
    void enterEvent(QEvent *event) override
    {
        m_paused = true;
        QWidget::enterEvent(event);
    }

    void leaveEvent(QEvent *event) override
    {
        m_paused = false;
        m_clock.restart();
        QWidget::leaveEvent(event);
    }

    void wheelEvent(QWheelEvent *event) override
    {
        const int delta = event->angleDelta().y();
        if (delta != 0) {
            m_holdUntil = 0;
            setOffset(m_offset - delta / 3.0);
        }
        event->accept();
    }

    void resizeEvent(QResizeEvent *event) override
    {
        QWidget::resizeEvent(event);
        rebuildPixmap();
    }

    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event)
        if (m_pixmap.isNull()) {
            return;
        }
        const qreal dpr = devicePixelRatioF();
        if (m_frame.size() != size() * dpr) {
            m_frame = QPixmap(size() * dpr);
            m_frame.setDevicePixelRatio(dpr);
        }
        m_frame.fill(Qt::transparent);

        // 先绘制到离屏缓冲，再对上下边缘做淡出，滚动时文字不会在边缘被截断
        QPainter framePainter(&m_frame);
        framePainter.drawPixmap(QPointF(0, -m_offset), m_pixmap);

        QLinearGradient fade(0, 0, 0, height());
        const qreal fadeTop = qMin(0.3, 6.0 / qMax(1, height()));
        const qreal fadeBottom = qMax(0.7, 1.0 - 8.0 / qMax(1, height()));
        fade.setColorAt(0.0, QColor(0, 0, 0, 0));
        fade.setColorAt(fadeTop, QColor(0, 0, 0, 255));
        fade.setColorAt(fadeBottom, QColor(0, 0, 0, 255));
        fade.setColorAt(1.0, QColor(0, 0, 0, 0));
        framePainter.setCompositionMode(QPainter::CompositionMode_DestinationIn);
        framePainter.fillRect(rect(), fade);
        framePainter.end();

        QPainter painter(this);
        painter.drawPixmap(0, 0, m_frame);
    }

    void changeEvent(QEvent *event) override
    {
        QWidget::changeEvent(event);
        // 切换主题、字体或缩放比后正文颜色与排版均会变化，需要重新渲染
        if (event->type() == QEvent::PaletteChange || event->type() == QEvent::FontChange
            || event->type() == QEvent::ScreenChangeInternal) {
            rebuildPixmap();
        }
    }

private:
    /**
     * @brief 收紧段落行距，使滚动区在有限高度内容纳更多行。
     *
     * 正文行高取 118%，段间留 1 px；「鸣谢」「参考文献」等加粗小标题
     * 上方间距为 6 px、下方为 3 px，用于区分段落层次。
     */
    void tidyParagraphs()
    {
        for (QTextBlock block = m_document->begin(); block.isValid(); block = block.next()) {
            QTextBlockFormat format = block.blockFormat();
            format.setLineHeight(118, QTextBlockFormat::ProportionalHeight);
            format.setTopMargin(0);
            format.setBottomMargin(1);

            const QTextFragment first = block.begin().fragment();
            if (first.isValid() && first.charFormat().fontWeight() >= QFont::Bold) {
                format.setTopMargin(6);
                format.setBottomMargin(3);
            }

            QTextCursor cursor(block);
            cursor.setBlockFormat(format);
        }
    }

    void rebuildPixmap()
    {
        const int width = qMax(1, this->width());
        m_document->setTextWidth(width);

        const qreal dpr = devicePixelRatioF();
        const QSize pixelSize(qRound(width * dpr),
                              qRound(m_document->size().height() * dpr));
        if (pixelSize.isEmpty()) {
            m_pixmap = QPixmap();
            return;
        }

        m_pixmap = QPixmap(pixelSize);
        m_pixmap.setDevicePixelRatio(dpr);
        m_pixmap.fill(Qt::transparent);

        // pixmap 已携带 devicePixelRatio，画笔坐标系即为逻辑像素，无需手动缩放
        QPainter painter(&m_pixmap);
        painter.setRenderHint(QPainter::TextAntialiasing, true);

        QAbstractTextDocumentLayout::PaintContext context;
        context.palette = palette();
        context.palette.setColor(QPalette::Text, palette().color(QPalette::WindowText));
        context.clip = QRectF(0, 0, width, m_document->size().height());
        m_document->documentLayout()->draw(&painter, context);

        setOffset(m_offset);
    }

    void setOffset(qreal offset)
    {
        const qreal maximum = qMax<qreal>(0.0, m_pixmap.height() / m_pixmap.devicePixelRatio()
                                                 - height() + 8.0);
        m_offset = qBound<qreal>(0.0, offset, maximum);
        if (m_offset >= maximum && maximum > 0.0) {
            m_holdUntil = QDateTime::currentMSecsSinceEpoch() + 1500;
        }
        update();
    }

    void advance()
    {
        if (m_paused) {
            m_clock.restart();
            return;
        }

        const qint64 elapsed = m_clock.restart();
        const qreal maximum = qMax<qreal>(0.0, m_pixmap.height() / m_pixmap.devicePixelRatio()
                                                 - height() + 8.0);
        if (maximum <= 0.0) {
            return;
        }

        if (m_holdUntil > 0) {
            if (QDateTime::currentMSecsSinceEpoch() < m_holdUntil) {
                return;
            }
            m_holdUntil = 0;
            m_offset = 0.0;
            update();
            return;
        }

        // 约 16 像素/秒，与滚动鸣谢的阅读速度相当
        setOffset(m_offset + 16.0 * static_cast<qreal>(elapsed) / 1000.0);
    }

    QTextDocument *m_document = nullptr;  ///< 排版好的正文
    QPixmap m_pixmap;                     ///< 渲染结果，滚动时只平移贴图
    QPixmap m_frame;                      ///< 合成缓冲（带边缘淡出）
    QTimer *m_timer = nullptr;            ///< 滚动定时器
    QElapsedTimer m_clock;                ///< 计时
    qreal m_offset = 0.0;                 ///< 当前滚动偏移（像素，带小数）
    bool m_paused = false;                ///< 鼠标悬停暂停
    qint64 m_holdUntil = 0;               ///< 滚到底后的停顿截止时间
};

/**
 * @brief 字段名标签：小号、略淡的次要文字。
 *
 * 颜色不通过样式表固定：每次调色板变化（切换主题、面板重建）均按当前
 * 主文字色重新计算透明度，使浅色与深色主题下的层次保持一致。
 */
class FieldNameLabel : public QLabel
{
public:
    explicit FieldNameLabel(const QString &text, QWidget *parent = nullptr)
        : QLabel(text, parent)
    {
        QFont textFont = font();
        textFont.setPointSizeF(textFont.pointSizeF() - 2.6);
        setFont(textFont);
        setFixedHeight(QFontMetrics(textFont).height());
        refreshColor();
    }

protected:
    void changeEvent(QEvent *event) override
    {
        QLabel::changeEvent(event);
        if (event->type() == QEvent::PaletteChange || event->type() == QEvent::ThemeChange) {
            refreshColor();
        }
    }

private:
    void refreshColor()
    {
        if (m_refreshing) {
            return;
        }
        m_refreshing = true;
        QColor color = palette().color(QPalette::WindowText);
        color.setAlphaF(0.7);
        setStyleSheet(QStringLiteral("color:rgba(%1,%2,%3,%4);")
                              .arg(color.red())
                              .arg(color.green())
                              .arg(color.blue())
                              .arg(color.alpha()));
        m_refreshing = false;
    }

    bool m_refreshing = false;  ///< 防止 setStyleSheet 再次触发 PaletteChange
};

/**
 * @brief 生成字段名标签。
 *
 * 关于页按两列各两行加两整行的方式排布：字段名位于各自列内，
 * 与「时间」菜单一致，参数名与参数值均左对齐。
 *
 * @param text 字段名
 * @param parent 父控件
 * @return 字段名标签
 */
QLabel *makeFieldName(const QString &text, QWidget *parent)
{
    return new FieldNameLabel(text, parent);
}

/**
 * @brief 生成字段值标签。
 *
 * @param text 字段值，支持富文本
 * @param richText 是否按富文本渲染（链接用）
 * @param parent 父控件
 * @param fontDelta 字号相对界面字号的偏移
 * @return 字段值标签
 */
QLabel *makeFieldValue(const QString &text, bool richText, QWidget *parent,
                       qreal fontDelta = -1.8)
{
    QLabel *label = new QLabel(text, parent);
    if (richText) {
        label->setTextFormat(Qt::RichText);
        label->setOpenExternalLinks(true);
    }
    label->setWordWrap(false);
    QFont font = label->font();
    font.setPointSizeF(font.pointSizeF() + fontDelta);
    label->setFont(font);
    // 富文本标签自带文档边距，高度偏大，改为按字体度量固定
    label->setFixedHeight(QFontMetrics(font).height() + 1);
    return label;
}

} // namespace

AboutPanel::AboutPanel(QWidget *parent)
    : OverlayPanel(parent)
{
    setTitleText(tr("About"));

    QVBoxLayout *bodyLayout = new QVBoxLayout(body());
    bodyLayout->setContentsMargins(6, 0, 6, 2);
    bodyLayout->setSpacing(4);

    QHBoxLayout *topLayout = new QHBoxLayout;
    topLayout->setSpacing(16);

    // 左：图标 + 名称 + Deepin 标志
    QVBoxLayout *leftLayout = new QVBoxLayout;
    leftLayout->setSpacing(2);

    QLabel *iconLabel = new QLabel(body());
    iconLabel->setPixmap(QIcon(kAppIconPath).pixmap(QSize(60, 60)));
    iconLabel->setFixedSize(60, 60);
    iconLabel->setScaledContents(true);
    leftLayout->addWidget(iconLabel, 0, Qt::AlignHCenter);

    QLabel *nameLabel = new QLabel(tr("One Tomato"), body());
    QFont nameFont = nameLabel->font();
    nameFont.setPointSizeF(nameFont.pointSizeF() + 0.5);
    nameFont.setBold(true);
    nameLabel->setFont(nameFont);
    nameLabel->setAlignment(Qt::AlignHCenter);
    leftLayout->addWidget(nameLabel);

    const bool darkTheme = palette().color(QPalette::Window).lightness() < 128;
    QLabel *logoLabel = new QLabel(body());
    QPixmap logo(darkTheme ? kDeepinLogoLight : kDeepinLogoDark);
    if (!logo.isNull()) {
        logoLabel->setPixmap(logo.scaledToHeight(12, Qt::SmoothTransformation));
    }
    logoLabel->setAlignment(Qt::AlignHCenter);
    leftLayout->addWidget(logoLabel);
    leftLayout->addStretch();

    QWidget *leftWidget = new QWidget(body());
    leftWidget->setLayout(leftLayout);
    leftWidget->setFixedWidth(78);
    topLayout->addWidget(leftWidget);

    // 右：两列各两行，贡献者与源码各占一整行；列宽由内容决定，
    // 参数名与参数值均左对齐，与时间菜单保持一致
    QGridLayout *fields = new QGridLayout;
    fields->setContentsMargins(0, 0, 0, 0);
    fields->setHorizontalSpacing(10);
    fields->setVerticalSpacing(3);

    auto addField = [&](int row, int column, const QString &name, const QString &value,
                        bool richText) {
        fields->addWidget(makeFieldName(name, body()), row, column * 2,
                          Qt::AlignLeft | Qt::AlignVCenter);
        fields->addWidget(makeFieldValue(value, richText, body()), row, column * 2 + 1,
                          Qt::AlignLeft | Qt::AlignVCenter);
    };

    addField(0, 0, tr("Version"), QCoreApplication::applicationVersion(), false);
    addField(0, 1, tr("Original author"),
             QStringLiteral("<a href=\"https://github.com/uiYzzi/\">uiYzzi</a>"), true);
    addField(1, 0, tr("Maintainer"),
             QStringLiteral("<a href=\"https://github.com/StriverLite\">StriverLite</a>"), true);
    addField(1, 1, tr("License"), QStringLiteral("GPL-3.0-or-later"), false);

    // 整行的两项：字段名仍对齐第一列，值从第二列开始，与上方各值处于同一竖线
    fields->addWidget(makeFieldName(tr("Contributors"), body()), 2, 0,
                      Qt::AlignLeft | Qt::AlignVCenter);
    fields->addWidget(makeFieldValue(QStringLiteral("<a href=\"%1\">%2</a>")
                                             .arg(QString::fromLatin1(kUpstreamGiteeUrl))
                                             .arg(tr("Yzzi, water2004, 一只科技菌, daya, 神末")),
                                     true, body()),
                      2, 1, 1, 3);

    fields->addWidget(makeFieldName(tr("Source and issues"), body()), 3, 0,
                      Qt::AlignLeft | Qt::AlignVCenter);
    fields->addWidget(makeFieldValue(QStringLiteral("<a href=\"%1\">github.com/StriverLite/one-tomato</a>")
                                             .arg(QString::fromLatin1(kRepositoryUrl)),
                                     true, body()),
                      3, 1, 1, 3);
    fields->setColumnStretch(1, 1);
    fields->setColumnStretch(3, 0);

    QWidget *fieldsWidget = new QWidget(body());
    fieldsWidget->setLayout(fields);
    fieldsWidget->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    topLayout->addWidget(fieldsWidget, 1);

    bodyLayout->addLayout(topLayout);

    // 底部鸣谢与参考文献滚动区，占用剩余的全部高度
    CreditsMarquee *credits = new CreditsMarquee(body());
    credits->setMinimumHeight(54);
    bodyLayout->addWidget(credits, 1);
}
