#ifndef ABOUTPANEL_H
#define ABOUTPANEL_H

#include "overlaypanel.h"

/**
 * @file aboutpanel.h
 * @brief 关于面板：版本、作者、维护者、贡献者、源码、许可证与滚动鸣谢。
 *
 * 排版沿用上游关于页的「字段名 + 值」样式，左侧为 Deepin 标志；
 * 底部鸣谢与参考文献连续滚动，鼠标移入时暂停并可用滚轮手动查看，
 * 移出后从当前位置继续滚动，不回到起始位置。
 */
class AboutPanel : public OverlayPanel
{
    Q_OBJECT

public:
    explicit AboutPanel(QWidget *parent = nullptr);
};

#endif // ABOUTPANEL_H
