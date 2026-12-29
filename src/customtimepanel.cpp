#include "customtimepanel.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include <DSpinBox>
#include <DSuggestButton>

DWIDGET_USE_NAMESPACE

namespace {

/// 工作时长上限（分钟）
const int kMaxWorkMinutes = 180;
/// 休息时长上限（分钟）
const int kMaxRestMinutes = 60;
/// 标签最小宽度（使两行标签的右边缘对齐）
const int kLabelWidth = 36;
/// 数字框宽度
const int kSpinWidth = 168;
/// 控件统一高度
const int kControlHeight = 36;
/// 两个按钮的宽度
const int kButtonWidth = 96;
/// 两行表单的垂直间距
const int kRowSpacing = 14;
/// 表单与按钮之间的间距
const int kButtonSpacing = 24;

} // namespace

CustomTimePanel::CustomTimePanel(int workMinutes, int restMinutes, QWidget *parent)
    : OverlayPanel(parent)
{
    setTitleText(tr("Custom time"));
    buildUi(workMinutes, restMinutes);
}

void CustomTimePanel::buildUi(int workMinutes, int restMinutes)
{
    QVBoxLayout *layout = new QVBoxLayout(body());
    layout->setContentsMargins(20, 0, 20, 12);
    layout->setSpacing(0);

    // 两行「标签 + 数字框」，标签右对齐、数字框左对齐，列宽由内容决定
    QGridLayout *form = new QGridLayout;
    form->setContentsMargins(0, 0, 0, 0);
    form->setHorizontalSpacing(12);
    form->setVerticalSpacing(kRowSpacing);

    const auto makeLabel = [this](const QString &text) {
        QLabel *label = new QLabel(text, body());
        label->setMinimumWidth(kLabelWidth);
        label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        return label;
    };

    const auto makeSpin = [this](int value, int maximum) {
        DSpinBox *spin = new DSpinBox(body());
        spin->setRange(1, maximum);
        spin->setValue(value);
        spin->setSuffix(tr(" min"));
        // 嵌入式样式：加减按钮内嵌于输入框，不作为独立控件显示
        spin->setEnabledEmbedStyle(true);
        spin->setFixedSize(kSpinWidth, kControlHeight);
        spin->setAlignment(Qt::AlignCenter);
        return spin;
    };

    m_workSpin = makeSpin(workMinutes, kMaxWorkMinutes);
    m_restSpin = makeSpin(restMinutes, kMaxRestMinutes);

    form->addWidget(makeLabel(tr("Work")), 0, 0);
    form->addWidget(m_workSpin, 0, 1);
    form->addWidget(makeLabel(tr("Break")), 1, 0);
    form->addWidget(m_restSpin, 1, 1);

    // 表单整体水平居中，避免两行控件偏向一侧
    QHBoxLayout *formRow = new QHBoxLayout;
    formRow->setContentsMargins(0, 0, 0, 0);
    formRow->addStretch(1);
    formRow->addLayout(form, 0);
    formRow->addStretch(1);

    QPushButton *cancelButton = new QPushButton(tr("Cancel"), body());
    cancelButton->setFixedSize(kButtonWidth, kControlHeight);
    connect(cancelButton, &QPushButton::clicked, this, &OverlayPanel::dismiss);

    DSuggestButton *confirmButton = new DSuggestButton(tr("OK"), body());
    confirmButton->setFixedSize(kButtonWidth, kControlHeight);
    connect(confirmButton, &QPushButton::clicked, this, &CustomTimePanel::confirm);

    QHBoxLayout *buttonRow = new QHBoxLayout;
    buttonRow->setContentsMargins(0, 0, 0, 0);
    buttonRow->setSpacing(12);
    buttonRow->addStretch(1);
    buttonRow->addWidget(cancelButton);
    buttonRow->addWidget(confirmButton);
    buttonRow->addStretch(1);

    // 表单与按钮作为一个整体垂直居中，上下留白对称
    layout->addStretch(1);
    layout->addLayout(formRow);
    layout->addSpacing(kButtonSpacing);
    layout->addLayout(buttonRow);
    layout->addStretch(1);
}

void CustomTimePanel::confirm()
{
    emit timeConfirmed(m_workSpin->value(), m_restSpin->value());
    dismiss();
}
