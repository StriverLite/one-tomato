#ifndef PRESETS_H
#define PRESETS_H

#include <QCoreApplication>
#include <QFontMetrics>
#include <QString>

/**
 * @file presets.h
 * @brief 工作时间 / 休息时间预设配合表。
 *
 * 每组预设的工作时长与休息时长均有对应的研究依据，说明文本随界面语言翻译；
 * 新增或调整预设时需同步更新 evidence / citation 字段，保证出处与说明一致。
 */
struct WorkRestPreset
{
    const char *id;          ///< 预设标识，写入配置，禁止随意改动
    const char *name;        ///< 预设名称（QT_TR_NOOP 标记，运行时翻译）
    int workMinutes;         ///< 工作时长（分钟）
    int restMinutes;         ///< 休息时长（分钟）
    const char *citation;    ///< 简短文献出处（作者 + 年份，不做翻译）
    const char *sourceUrl;   ///< 主要文献的 DOI 页面，设置页里点了直接跳转
    const char *evidence;    ///< 循证说明（QT_TR_NOOP 标记，运行时翻译）
};

/**
 * @brief 预设总表。
 *
 * 依据：
 * 1. Ariga & Lleras (2011), Cognition 118(3): 439-443：短暂、偶发的心理“休息”即可打断警觉性衰退；
 * 2. Lim & Kwok (2016), Human Factors 58(3): 472-481：1/5/10 分钟休息对比，休息越长即时恢复越大；
 * 3. Lim, Teng, Wong & Chee (2016), NeuroImage 134: 64-73：休息长度改变再投入任务时的注意加工方式；
 * 4. Albulescu 等 (2022), PLOS ONE 17(8): e0272460：10 分钟以内微休息对精力/疲劳有小幅收益，且休息越长收益越大；
 * 5. Balci & Aghazadeh (2004), Computers & Industrial Engineering 46(3): 399-411：屏幕作业 30/5 与 60/10 等工休方案实测；
 * 6. Kleitman (1963), Sleep and Wakefulness：约 90 分钟的基本休息-活动周期（BRAC）；
 * 7. Loch 等 (2020), Frontiers in Psychology 11: 558856：20 分钟心理恢复可降低主观心理疲劳。
 */
static const WorkRestPreset kWorkRestPresets[] = {
    { "pomodoro", QT_TRANSLATE_NOOP("WorkRestPreset", "Pomodoro"), 25, 5,
      "Ariga & Lleras 2011; Albulescu et al. 2022",
      "https://doi.org/10.1016/j.cognition.2010.12.007",
      QT_TRANSLATE_NOOP("WorkRestPreset", "Classic 25/5 cycle. Brief diversions alone are enough to prevent the vigilance "
                 "decrement (Ariga & Lleras, 2011); micro-breaks under 10 minutes improve vigour "
                 "and reduce fatigue (Albulescu et al., 2022).") },

    { "quick", QT_TRANSLATE_NOOP("WorkRestPreset", "Quick rhythm"), 30, 5,
      "Ariga & Lleras 2011; Balci & Aghazadeh 2004",
      "https://doi.org/10.1016/j.cie.2004.01.003",
      QT_TRANSLATE_NOOP("WorkRestPreset", "Frequent short breaks. Brief diversions sustain attention (Ariga & Lleras, 2011); "
                 "a 30/5 minute schedule was evaluated for screen-based work "
                 "(Balci & Aghazadeh, 2004).") },

    { "balanced", QT_TRANSLATE_NOOP("WorkRestPreset", "Balanced"), 45, 15,
      "Lim & Kwok 2016; Albulescu et al. 2022",
      "https://doi.org/10.1177/0018720815617395",
      QT_TRANSLATE_NOOP("WorkRestPreset", "Longer focus block with a real pause. Recovery grows with break length and highly "
                 "depleting tasks need more than 10 minutes (Lim & Kwok, 2016; "
                 "Albulescu et al., 2022).") },

    { "deep", QT_TRANSLATE_NOOP("WorkRestPreset", "Deep work"), 50, 10,
      "Lim & Kwok 2016; Albulescu et al. 2022",
      "https://doi.org/10.1177/0018720815617395",
      QT_TRANSLATE_NOOP("WorkRestPreset", "A 10-minute break gave the largest immediate recovery after a one-hour task "
                 "(Lim & Kwok, 2016); the benefit of micro-breaks scales with break length up to "
                 "10 minutes (Albulescu et al., 2022).") },

    { "ultradian", QT_TRANSLATE_NOOP("WorkRestPreset", "Ultradian"), 90, 20,
      "Kleitman 1963; Loch et al. 2020",
      "https://doi.org/10.3389/fpsyg.2020.558856",
      QT_TRANSLATE_NOOP("WorkRestPreset", "Follows the ~90-minute basic rest-activity cycle (Kleitman, 1963); a 20-minute "
                 "mental recovery break lowers perceived mental fatigue (Loch et al., 2020).") },
};

/// 预设数量
static const int kWorkRestPresetCount =
        static_cast<int>(sizeof(kWorkRestPresets) / sizeof(kWorkRestPresets[0]));

/**
 * @brief 取预设名称的本地化文本。
 * @param preset 预设
 * @return 当前界面语言下的名称
 */
inline QString presetDisplayName(const WorkRestPreset &preset)
{
    return QCoreApplication::translate("WorkRestPreset", preset.name);
}

/**
 * @brief 取预设循证说明的本地化文本。
 * @param preset 预设
 * @return 当前界面语言下的说明
 */
inline QString presetEvidenceText(const WorkRestPreset &preset)
{
    return QCoreApplication::translate("WorkRestPreset", preset.evidence);
}

/**
 * @brief 把时长前缀按像素补空格到统一宽度。
 *
 * 菜单与设置页均要求「·」上下对齐，而「25 / 5 分钟」比「45 / 15 分钟」窄一个数字宽度，
 * 等宽格式无法补齐（数字非等宽），只能按字体度量计算空格数。
 *
 * @param text 已经格式化好的前缀
 * @param width 目标像素宽度，取所有前缀里最宽的那个
 * @param metrics 实际绘制用的字体度量
 * @return 补齐后的前缀
 */
inline QString presetPaddedPrefix(const QString &text, int width, const QFontMetrics &metrics)
{
    const int spaceWidth = qMax(1, metrics.horizontalAdvance(QLatin1Char(' ')));
    const int padding = (width - metrics.horizontalAdvance(text)) / spaceWidth;
    return padding > 0 ? text + QString(padding, QLatin1Char(' ')) : text;
}

#endif // PRESETS_H
