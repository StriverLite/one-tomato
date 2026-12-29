#include "iconactionbutton.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QVariantAnimation>
#include <QtMath>

namespace {

/// 按钮直径（像素）
const int kButtonDiameter = 48;
/// 图标绘制区域占按钮直径的比例（图标仅占 24 单位盒子的部分区域）
const qreal kIconRatio = 0.68;
/// 悬停时的放大比例
const qreal kHoverScale = 0.07;
/// 按下时的收缩比例
const qreal kPressScale = 0.05;

/**
 * @brief 在 24×24 的坐标系里画图标。
 * @param painter 画笔（已按 24 单位盒子缩放）
 * @param icon 图标类型
 * @param color 线条颜色
 */
void paintGlyph(QPainter &painter, IconActionButton::Icon icon, const QColor &color)
{
    QPen pen(color, 2.1, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    switch (icon) {
    case IconActionButton::Icon::Play: {
        QPainterPath path;
        path.moveTo(9.0, 5.6);
        path.lineTo(18.4, 12.0);
        path.lineTo(9.0, 18.4);
        path.closeSubpath();
        painter.drawPath(path);
        break;
    }
    case IconActionButton::Icon::Pause: {
        painter.drawLine(QPointF(9.6, 5.8), QPointF(9.6, 18.2));
        painter.drawLine(QPointF(14.4, 5.8), QPointF(14.4, 18.2));
        break;
    }
    case IconActionButton::Icon::Reset: {
        // 参照常见「逆时针回转」符号：粗圆环在左上角留缺口，
        // 缺口处接实心三角箭头，箭头沿圆弧切线方向指向左侧
        const QRectF ringRect(5.4, 5.6, 13.2, 13.2);
        const qreal ringRadius = ringRect.width() / 2.0;

        QPainterPath arc;
        arc.arcMoveTo(ringRect, 170.0);
        arc.arcTo(ringRect, 170.0, 310.0);
        QPen ringPen(color, 2.9, Qt::SolidLine, Qt::FlatCap);
        painter.setPen(ringPen);
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(arc);

        // 箭头底边落在圆弧末端，尖端沿逆时针切线方向伸出
        const QPointF center = ringRect.center();
        const qreal angle = qDegreesToRadians(120.0);
        const QPointF endPoint(center.x() + ringRadius * qCos(angle),
                               center.y() - ringRadius * qSin(angle));
        const QPointF tangent(-qSin(angle), -qCos(angle));
        const QPointF normal(qCos(angle), -qSin(angle));

        QPainterPath head;
        head.moveTo(endPoint + tangent * 5.6);
        head.lineTo(endPoint + normal * 3.2 - tangent * 0.6);
        head.lineTo(endPoint - normal * 3.2 - tangent * 0.6);
        head.closeSubpath();
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawPath(head);
        break;
    }
    }
}

} // namespace

IconActionButton::IconActionButton(QWidget *parent)
    : QAbstractButton(parent)
{
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::NoFocus);
    setFixedSize(kButtonDiameter, kButtonDiameter);
    setAttribute(Qt::WA_Hover, true);

    m_hoverAnimation = new QVariantAnimation(this);
    m_hoverAnimation->setDuration(160);
    m_hoverAnimation->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_hoverAnimation, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
        m_hover = value.toReal();
        update();
    });

    m_pressAnimation = new QVariantAnimation(this);
    m_pressAnimation->setDuration(110);
    m_pressAnimation->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_pressAnimation, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
        m_press = value.toReal();
        update();
    });

    m_switchAnimation = new QVariantAnimation(this);
    m_switchAnimation->setDuration(180);
    m_switchAnimation->setEasingCurve(QEasingCurve::InOutCubic);
    connect(m_switchAnimation, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
        m_switch = value.toReal();
        update();
    });

    m_rippleAnimation = new QVariantAnimation(this);
    m_rippleAnimation->setDuration(320);
    m_rippleAnimation->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_rippleAnimation, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
        m_ripple = value.toReal();
        update();
    });
}

void IconActionButton::setIconType(Icon icon)
{
    if (icon == m_icon) {
        return;
    }
    m_previousIcon = m_icon;
    m_icon = icon;
    m_switchAnimation->stop();
    m_switchAnimation->setStartValue(0.0);
    m_switchAnimation->setEndValue(1.0);
    m_switchAnimation->start();
}

IconActionButton::Icon IconActionButton::iconType() const
{
    return m_icon;
}

QSize IconActionButton::sizeHint() const
{
    return QSize(kButtonDiameter, kButtonDiameter);
}

void IconActionButton::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF bounds = rect();
    const QPointF center = bounds.center();
    const qreal baseRadius = bounds.width() / 2.0;

    const QColor textColor = palette().color(QPalette::WindowText);
    const QColor accent = palette().color(QPalette::Highlight);
    const bool darkTheme = palette().color(QPalette::Window).lightness() < 128;

    // 悬停底色：主题高亮色的低透明度填充
    if (m_hover > 0.01) {
        QColor hoverColor = accent;
        hoverColor.setAlphaF((darkTheme ? 0.20 : 0.13) * m_hover);
        painter.setPen(Qt::NoPen);
        painter.setBrush(hoverColor);
        painter.drawEllipse(center, baseRadius, baseRadius);
    }

    // 按下波纹
    if (m_ripple > 0.01 && m_ripple < 0.999) {
        QColor rippleColor = accent;
        rippleColor.setAlphaF(0.28 * (1.0 - m_ripple));
        painter.setPen(Qt::NoPen);
        painter.setBrush(rippleColor);
        painter.drawEllipse(center, baseRadius * (0.55 + 0.45 * m_ripple), baseRadius * (0.55 + 0.45 * m_ripple));
    }

    // 图标颜色：常态为降低不透明度的文字色，悬停时过渡至主题高亮色
    QColor idle = textColor;
    idle.setAlphaF(darkTheme ? 0.82 : 0.70);
    QColor target = accent.isValid() ? accent : textColor;
    const qreal mix = qBound<qreal>(0.0, m_hover + m_press * 0.5, 1.0);
    QColor iconColor(
            static_cast<int>(idle.red() + (target.red() - idle.red()) * mix),
            static_cast<int>(idle.green() + (target.green() - idle.green()) * mix),
            static_cast<int>(idle.blue() + (target.blue() - idle.blue()) * mix));
    iconColor.setAlphaF(idle.alphaF() + (1.0 - idle.alphaF()) * mix);

    const qreal scale = 1.0 + kHoverScale * m_hover - kPressScale * m_press;
    const qreal iconSize = bounds.width() * kIconRatio * scale;
    QRectF iconRect(0, 0, iconSize, iconSize);
    iconRect.moveCenter(center);

    painter.save();
    painter.translate(iconRect.topLeft());
    painter.scale(iconSize / 24.0, iconSize / 24.0);
    if (m_switch < 0.999) {
        // 切换时前一图标旋转缩小并淡出，新图标反向旋转进入
        const qreal t = m_switch;
        auto drawTurning = [&](Icon glyph, const QColor &glyphColor, qreal turn,
                               qreal scale) {
            painter.save();
            painter.translate(12.0, 12.0);
            painter.rotate(turn);
            painter.scale(scale, scale);
            painter.translate(-12.0, -12.0);
            paintGlyph(painter, glyph, glyphColor);
            painter.restore();
        };

        QColor oldColor = iconColor;
        oldColor.setAlphaF(iconColor.alphaF() * (1.0 - t));
        drawTurning(m_previousIcon, oldColor, 80.0 * t, 1.0 - 0.35 * t);

        QColor newColor = iconColor;
        newColor.setAlphaF(iconColor.alphaF() * t);
        drawTurning(m_icon, newColor, -80.0 * (1.0 - t), 0.65 + 0.35 * t);
    } else {
        paintGlyph(painter, m_icon, iconColor);
    }
    painter.restore();
}

void IconActionButton::enterEvent(QEvent *event)
{
    m_hoverAnimation->stop();
    m_hoverAnimation->setStartValue(m_hover);
    m_hoverAnimation->setEndValue(1.0);
    m_hoverAnimation->start();
    QAbstractButton::enterEvent(event);
}

void IconActionButton::leaveEvent(QEvent *event)
{
    m_hoverAnimation->stop();
    m_hoverAnimation->setStartValue(m_hover);
    m_hoverAnimation->setEndValue(0.0);
    m_hoverAnimation->start();
    QAbstractButton::leaveEvent(event);
}

void IconActionButton::mousePressEvent(QMouseEvent *event)
{
    m_pressAnimation->stop();
    m_pressAnimation->setStartValue(m_press);
    m_pressAnimation->setEndValue(1.0);
    m_pressAnimation->start();

    m_ripple = 0.0;
    m_rippleAnimation->stop();
    m_rippleAnimation->setStartValue(0.0);
    m_rippleAnimation->setEndValue(1.0);
    m_rippleAnimation->start();

    QAbstractButton::mousePressEvent(event);
}

void IconActionButton::mouseReleaseEvent(QMouseEvent *event)
{
    m_pressAnimation->stop();
    m_pressAnimation->setStartValue(m_press);
    m_pressAnimation->setEndValue(0.0);
    m_pressAnimation->start();
    QAbstractButton::mouseReleaseEvent(event);
}
