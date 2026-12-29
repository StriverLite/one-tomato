#ifndef ICONACTIONBUTTON_H
#define ICONACTIONBUTTON_H

#include <QAbstractButton>

class QVariantAnimation;

/**
 * @file iconactionbutton.h
 * @brief 主界面用的图标按钮：播放 / 暂停 / 重置。
 *
 * 不绘制按钮底板，图标以矢量线条绘制；悬停与按下状态带颜色与缩放动画，
 * 播放与暂停切换时带旋转与淡入淡出过渡。
 */
class IconActionButton : public QAbstractButton
{
    Q_OBJECT

public:
    /// 图标类型
    enum class Icon {
        Play,   ///< 三角形播放
        Pause,  ///< 两根竖条暂停
        Reset   ///< 环形箭头重置
    };

    explicit IconActionButton(QWidget *parent = nullptr);

    /**
     * @brief 切换图标并播放过渡动画。
     * @param icon 目标图标
     */
    void setIconType(Icon icon);

    /// 当前图标
    Icon iconType() const;

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void enterEvent(QEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    void drawIcon(QPainter &painter, Icon icon, const QRectF &rect, const QColor &color,
                  qreal opacity) const;

    Icon m_icon = Icon::Play;        ///< 当前图标
    Icon m_previousIcon = Icon::Play;///< 过渡中的上一个图标
    qreal m_hover = 0.0;             ///< 悬停动画进度 0~1
    qreal m_press = 0.0;             ///< 按下动画进度 0~1
    qreal m_switch = 1.0;            ///< 图标切换动画进度 0~1
    qreal m_ripple = 0.0;            ///< 点击波纹进度 0~1
    QVariantAnimation *m_hoverAnimation = nullptr;
    QVariantAnimation *m_pressAnimation = nullptr;
    QVariantAnimation *m_switchAnimation = nullptr;
    QVariantAnimation *m_rippleAnimation = nullptr;
};

#endif // ICONACTIONBUTTON_H
