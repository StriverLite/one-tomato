#include "countdown.h"

countDown::countDown(QObject *parent) : QObject(parent)
{
    timer=new QTimer(this);
    connect(timer,&QTimer::timeout,this,&countDown::refresh);
}

void countDown::refresh()
{
    if(ms)
    {
        ms--;
        if(!ms) emit ended(); // 计时结束：在此触发，使提示音与界面刷新同步
    }
    else
    {
        if(timer->isActive())timer->stop();
    }
    emit refreshed();
}

void countDown::setTime(int t) // 实现未完成，暂未使用
{
    mem=ms=t;
    emit setted();
}
void countDown::reset()
{
    ms=mem;
    refresh();
    emit setted();
}
void countDown::start()
{
    emit refreshed();
    timer->start(1000);
}
void countDown::stop()
{
    emit refreshed();
    if(timer->isActive())timer->stop();
}
