#include <DApplication>
#include <DApplication>
#include <DGuiApplicationHelper>
#include <DWidgetUtil>
#include <QEventLoop>
#include <QLocale>
#include <QTimer>
#include <QTranslator>

#include "singleinstance.h"
#include "widget.h"

DWIDGET_USE_NAMESPACE
DGUI_USE_NAMESPACE

namespace {

/// 应用图标资源
const char kAppIconPath[] = ":/icon/icon/com.striverlite.onetomato.svg";
/// 应用标识（桌面文件与图标名）
const char kAppId[] = "com.striverlite.onetomato";
/// 项目主页（审核通过后推送到这里）
const char kRepositoryUrl[] = "https://github.com/StriverLite/one-tomato";
/// 本地套接字名，用于单实例唤醒
const char kSingleInstanceKey[] = "com.striverlite.onetomato";

/**
 * @brief 判断平台主题是否已加载完成。
 *
 * DTK 启动时 themeType() 已是系统主题，applicationPalette() 仍为深色默认值，
 * 需等平台主题异步读取完成才切换为真实调色板（本机约 10 ms）。
 * 判定依据为调色板深浅与主题类型是否一致。
 */
bool paletteMatchesTheme()
{
    auto *helper = DGuiApplicationHelper::instance();
    const bool dark = helper->themeType() == DGuiApplicationHelper::DarkType;
    const QColor window = helper->applicationPalette().color(QPalette::Active, QPalette::Window);
    return (window.lightness() < 128) == dark;
}

} // namespace

int main(int argc, char *argv[])
{
    DApplication app(argc, argv);

    // 加载翻译文件：安装后放在 files/translations，直接在构建目录里跑时放在可执行文件旁边
    QTranslator translator;
    const QString qmName = QStringLiteral("/one-tomato_") + QLocale::system().name();
    if (translator.load(app.applicationDirPath() + QStringLiteral("/translations") + qmName)
        || translator.load(app.applicationDirPath() + qmName)) {
        app.installTranslator(&translator);
    }

    app.setAttribute(Qt::AA_UseHighDpiPixmaps);
    app.loadTranslator();
    app.setOrganizationName(QStringLiteral("com.striverlite"));
    app.setApplicationVersion(QString::fromLatin1(APP_VERSION));
    app.setProductIcon(QIcon(kAppIconPath));
    app.setProductName(QObject::tr("One Tomato"));
    app.setApplicationName(QObject::tr("One Tomato"));
    // 桌面文件 / 图标名：窗口归类和系统通知据此识别本应用
    app.setDesktopFileName(QString::fromLatin1(kAppId));
    app.setApplicationHomePage(QString::fromLatin1(kRepositoryUrl));
    app.setApplicationLicense(QStringLiteral("GPL-3.0-or-later"));

    // 单实例运行：第二次启动时唤起已在运行的窗口，随后退出
    SingleInstance instance(QString::fromLatin1(kSingleInstanceKey));
    if (!instance.tryLock()) {
        return 0;
    }

    // 关闭主窗口后继续在托盘运行，由托盘菜单「退出」结束进程
    QApplication::setQuitOnLastWindowClosed(false);

    // 等平台主题读取完成后再创建窗口：否则会先按深色默认值绘制一帧，
    // 浅色系统下该帧的文字与背景对比不足，随后才恢复正常
    QEventLoop paletteLoop;
    QTimer palettePoll;
    palettePoll.setInterval(10);
    QObject::connect(&palettePoll, &QTimer::timeout, &paletteLoop, [&paletteLoop]() {
        if (paletteMatchesTheme()) {
            paletteLoop.quit();
        }
    });
    QTimer::singleShot(1000, &paletteLoop, &QEventLoop::quit);  // 读不回来也不至于卡住
    palettePoll.start();
    paletteLoop.exec();

    Widget w;
    QObject::connect(&instance, &SingleInstance::activateRequested,
                     &w, &Widget::activateWindowFromTray);
    w.show();

    // 启动时窗口居中显示
    Dtk::Widget::moveToCenter(&w);

    // 自检/截图用：ONETOMATO_PANEL=settings|about|customtime 时启动即打开对应面板
    const QString panelName = qEnvironmentVariable("ONETOMATO_PANEL");
    if (!panelName.isEmpty()) {
        QTimer::singleShot(400, &w, [&w, panelName]() { w.showPanelByName(panelName); });
    }

    return app.exec();
}
