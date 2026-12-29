#ifndef CUSTOMTIMEPANEL_H
#define CUSTOMTIMEPANEL_H

#include <DSpinBox>

#include "overlaypanel.h"

DWIDGET_USE_NAMESPACE

/**
 * @file customtimepanel.h
 * @brief 自定义工作 / 休息时长的覆盖面板。
 */
class CustomTimePanel : public OverlayPanel
{
    Q_OBJECT

public:
    /**
     * @brief 构造面板。
     * @param workMinutes 当前工作时长
     * @param restMinutes 当前休息时长
     * @param parent 父窗口（主窗口）
     */
    CustomTimePanel(int workMinutes, int restMinutes, QWidget *parent = nullptr);

signals:
    /// 用户确认了新的时长
    void timeConfirmed(int workMinutes, int restMinutes);

private:
    void buildUi(int workMinutes, int restMinutes);
    void confirm();

    DSpinBox *m_workSpin = nullptr;  ///< 工作时长
    DSpinBox *m_restSpin = nullptr;  ///< 休息时长
};

#endif // CUSTOMTIMEPANEL_H
