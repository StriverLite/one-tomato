#-------------------------------------------------
#
# 一只番茄（one-tomato）fork 版构建脚本
# 上游：https://gitee.com/deepin-opensource/one-tomato
#
#-------------------------------------------------

QT       += core gui widgets
QT       += multimedia

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET   = one-tomato
TEMPLATE = app

# 版本号唯一来源：打包脚本与 C++ 代码都从这里取值
VERSION = 1.1.0
DEFINES += APP_VERSION=\\\"$$VERSION\\\"

DEFINES += QT_DEPRECATED_WARNINGS

SOURCES += main.cpp \
    widget.cpp \
    countdown.cpp \
    toptime.cpp \
    settingsstore.cpp \
    singleinstance.cpp \
    iconactionbutton.cpp \
    overlaypanel.cpp \
    customtimepanel.cpp \
    settingspanel.cpp \
    aboutpanel.cpp

HEADERS += \
    widget.h \
    countdown.h \
    toptime.h \
    settingsstore.h \
    singleinstance.h \
    iconactionbutton.h \
    overlaypanel.h \
    customtimepanel.h \
    settingspanel.h \
    aboutpanel.h \
    soundutils.h \
    presets.h

CONFIG += link_pkgconfig
PKGCONFIG += dtkwidget

CONFIG += c++11

FORMS += \
    widget.ui

RESOURCES += \
    ../assets/assets.qrc

TRANSLATIONS += ../translations/one-tomato_zh_CN.ts
