#ifndef PALETTEUTILS_H
#define PALETTEUTILS_H

#include <QColor>
#include <QPalette>

/**
 * @file paletteutils.h
 * @brief 调色板工具：在保持可读性的前提下区分失焦状态。
 */

/**
 * @brief 将失焦（Inactive）组的文字色向主题背景方向混合。
 *
 * DTK 默认的失焦配色直接调淡文字，在半透明模糊背景上可读性不足。
 * 此处改为按固定比例与背景混合：既能体现窗口不在前台，也可维持对比度。
 *
 * @param palette 待修改的调色板
 * @param fade 混合比例，0 表示与聚焦完全一致，1 表示完全融入背景
 */
inline void softenInactive(QPalette &palette, qreal fade = 0.2)
{
    const QColor background = palette.color(QPalette::Active, QPalette::Window);
    const QPalette::ColorRole roles[] = {QPalette::WindowText, QPalette::Text,
                                         QPalette::ButtonText, QPalette::Link,
                                         QPalette::LinkVisited, QPalette::HighlightedText,
                                         QPalette::PlaceholderText};
    for (QPalette::ColorRole role : roles) {
        const QColor active = palette.color(QPalette::Active, role);
        if (!active.isValid()) {
            continue;
        }
        const QColor mixed(active.red() + (background.red() - active.red()) * fade,
                           active.green() + (background.green() - active.green()) * fade,
                           active.blue() + (background.blue() - active.blue()) * fade,
                           active.alpha());
        palette.setColor(QPalette::Inactive, role, mixed);
    }
}

#endif // PALETTEUTILS_H
