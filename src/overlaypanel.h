#ifndef OVERLAYPANEL_H
#define OVERLAYPANEL_H

#include <DBlurEffectWidget>
#include <QWidget>

DWIDGET_USE_NAMESPACE

class QLabel;
class QToolButton;

/**
 * @file overlaypanel.h
 * @brief 覆盖在主窗口上的毛玻璃面板基类。
 *
 * 面板是主窗口的子控件，尺寸与主窗口一致，弹出时覆盖主界面，
 * 不额外创建窗口，因此主窗口位于屏幕任意位置时都不会错位。
 *
 * 面板本身是 DBlurEffectWidget，模糊模式为 InWindowBlend：
 * 同一窗口内、位于其下方的内容（主界面的 logo、倒计时、按钮）经实时模糊后
 * 作为背景，主界面更新时背景同步更新，无需抓图，也不存在静态马赛克。
 */
class OverlayPanel : public DBlurEffectWidget
{
    Q_OBJECT

public:
    explicit OverlayPanel(QWidget *parent = nullptr);

    /**
     * @brief 铺满父窗口并显示。
     */
    void popup();

    /**
     * @brief 隐藏面板。
     */
    void dismiss();

    /**
     * @brief 面板内容区，子类把控件加到这里。
     * @return 内容容器
     */
    QWidget *body() const;

    /**
     * @brief 设置面板标题。
     * @param title 标题文本
     */
    void setTitleText(const QString &title);

signals:
    /// 面板关闭完成
    void closed();

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    /**
     * @brief 按当前主题重建面板调色板。
     *
     * 面板位于实时模糊的主界面之上，DTK 默认在窗口失焦时调淡文字，
     * 会使浅色面板上的文字对比度不足；此处将 Inactive 组向背景色少量混合，
     * 保留失焦时的层次差异，同时保证对比度。
     */
    void refreshPalette();

    /**
     * @brief 按当前文字色重绘关闭按钮图标。
     *
     * 主题图标按浅色背景绘制，置于深色模糊背景上时对比度不足；
     * 此处按面板文字色重新着色，使深浅主题下均可辨认。
     */
    void refreshCloseIcon();

    QLabel *m_titleLabel = nullptr;        ///< 标题
    QWidget *m_body = nullptr;             ///< 内容容器
    QToolButton *m_closeButton = nullptr;  ///< 关闭按钮
    bool m_closing = false;                ///< 是否正在关闭
    bool m_refreshingPalette = false;      ///< 防止 setPalette 递归回调
};

#endif // OVERLAYPANEL_H
