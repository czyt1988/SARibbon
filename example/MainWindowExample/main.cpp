#include "mainwindow.h"
#include "themegallery.h"
#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QDebug>
#include <QElapsedTimer>
#include "SARibbonBar.h"
#include "SARibbonThemeManager.h"
// 重定向qdebug的打印
void log_out_put(QtMsgType type, const QMessageLogContext& context, const QString& msg);

/**
 * @brief 重定向qdebug的打印
 * @param type
 * @param context
 * @param msg
 */
void log_out_put(QtMsgType type, const QMessageLogContext& context, const QString& msg)
{
    QByteArray localMsg = msg.toLocal8Bit();

    switch (type) {
    case QtDebugMsg:
        fprintf(stdout, "%s |[Debug] (%s[%u],%s)\n", localMsg.constData(), context.function, context.line, context.file);
        break;

    case QtWarningMsg:
        fprintf(stdout, "%s |[Warning] (%s[%u],%s)\n", localMsg.constData(), context.function, context.line, context.file);
        break;

    case QtCriticalMsg:
        fprintf(stdout, "%s |[Critical] (%s[%u],%s)\n", localMsg.constData(), context.function, context.line, context.file);
        break;

    case QtFatalMsg:
        fprintf(stdout, "%s |[Fatal] (%s[%u],%s)\n", localMsg.constData(), context.function, context.line, context.file);
        abort();
        break;

    default:
        fprintf(stdout, "%s |[Debug](%s[%u],%s)\n", localMsg.constData(), context.function, context.line, context.file);
        break;
    }
#ifndef QT_NO_DEBUG_OUTPUT
    fflush(stdout);
#endif
}

int main(int argc, char* argv[])
{
    // 以下是针对高分屏的设置，有高分屏需求都需要按照下面进行设置
    SARibbonBar::initHighDpi();

    QApplication a(argc, argv);
    qInstallMessageHandler(log_out_put);
#ifdef SA_RIBBON_BAR_NO_EXPORT
    Q_INIT_RESOURCE(SARibbonResource);  // 针对静态库的资源加载
#endif
    QFont f = a.font();
    f.setFamily(u8"微软雅黑");
    a.setFont(f);

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("SARibbon MainWindowExample"));
    parser.addHelpOption();
    QCommandLineOption captureOption(
        QStringList{ QStringLiteral("capture-themes") },
        QStringLiteral("Render every built-in theme into one stacked PNG and exit."),
        QStringLiteral("file")
    );
    QCommandLineOption captureWidthOption(
        QStringList{ QStringLiteral("capture-width") },
        QStringLiteral("Row width in pixels used by --capture-themes."),
        QStringLiteral("px"),
        QStringLiteral("1600")
    );
    QCommandLineOption ribbonOnlyOption(
        QStringList{ QStringLiteral("ribbon-only") },
        QStringLiteral(
            "Theme the ribbon only and keep the application palette/stylesheet "
            "(SA::setEnableApplicationTheme(false))."
        )
    );
    QCommandLineOption shotOption(
        QStringList{ QStringLiteral("capture-shot") },
        QStringLiteral("Render the demo window at a fixed size into a PNG and exit."),
        QStringLiteral("file")
    );
    QCommandLineOption shotThemeOption(
        QStringList{ QStringLiteral("capture-shot-theme") },
        QStringLiteral("SARibbonTheme numeric value used by --capture-shot (default: the app default)."),
        QStringLiteral("value"),
        QStringLiteral("-1")
    );
    QCommandLineOption shotTabOption(
        QStringList{ QStringLiteral("capture-shot-tab") },
        QStringLiteral("Ribbon category index activated by --capture-shot."),
        QStringLiteral("index"),
        QStringLiteral("0")
    );
    QCommandLineOption shotSizeOption(
        QStringList{ QStringLiteral("capture-shot-size") },
        QStringLiteral("Client size used by --capture-shot, as WIDTHxHEIGHT."),
        QStringLiteral("WxH"),
        QStringLiteral("1600x900")
    );
    QCommandLineOption shotContextOption(
        QStringList{ QStringLiteral("capture-shot-context") },
        QStringLiteral("Also show the contextual categories in --capture-shot.")
    );
    QCommandLineOption shotBackstageOption(
        QStringList{ QStringLiteral("capture-shot-backstage") },
        QStringLiteral("Open the application button backstage in --capture-shot.")
    );
    QCommandLineOption shotRibbonOption(
        QStringList{ QStringLiteral("capture-shot-ribbon") },
        QStringLiteral("Grab only the ribbon bar in --capture-shot.")
    );
    parser.addOption(captureOption);
    parser.addOption(captureWidthOption);
    parser.addOption(ribbonOnlyOption);
    parser.addOption(shotOption);
    parser.addOption(shotThemeOption);
    parser.addOption(shotTabOption);
    parser.addOption(shotSizeOption);
    parser.addOption(shotContextOption);
    parser.addOption(shotBackstageOption);
    parser.addOption(shotRibbonOption);
    parser.process(a);

    if (parser.isSet(ribbonOnlyOption)) {
        // Global switch: must be set before the first window is created, so the ribbon theme never
        // touches the application palette or stylesheet.
        SA::setEnableApplicationTheme(false);
    }

    if (parser.isSet(captureOption)) {
        const QString output = parser.value(captureOption);
        const int width      = parser.value(captureWidthOption).toInt();
        const bool ok        = ThemeGallery::captureAll(output, width);
        fprintf(stdout, "theme gallery: %s\n", ok ? qPrintable(output) : "failed");
        fflush(stdout);
        return ok ? 0 : 1;
    }

    if (parser.isSet(shotOption)) {
        ThemeGallery::ShotOptions shot;
        shot.outputPath = parser.value(shotOption);
        shot.theme      = parser.value(shotThemeOption).toInt();
        shot.tabIndex   = parser.value(shotTabOption).toInt();
        shot.contextCategory = parser.isSet(shotContextOption);
        shot.backstage       = parser.isSet(shotBackstageOption);
        shot.ribbonOnly      = parser.isSet(shotRibbonOption);
        QStringList size = parser.value(shotSizeOption).split(QLatin1Char('x'));
        size.removeAll(QString());
        if (size.size() == 2) {
            shot.width  = size.at(0).toInt();
            shot.height = size.at(1).toInt();
        }
        const bool ok = ThemeGallery::captureWindow(shot);
        fprintf(stdout, "capture shot: %s\n", ok ? qPrintable(shot.outputPath) : "failed");
        fflush(stdout);
        return ok ? 0 : 1;
    }

    QElapsedTimer cost;
    cost.start();
    MainWindow w;
    qDebug() << "window build cost:" << cost.elapsed() << " ms";
    w.show();

    return (a.exec());
}
