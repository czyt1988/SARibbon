#include "mainwindow.h"
#include "keytipaudit.h"
#include "themegallery.h"
#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QDebug>
#include <QElapsedTimer>
#include "SARibbonBar.h"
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
    QCommandLineOption auditKeyTipsOption(
        QStringList{ QStringLiteral("audit-keytips") },
        QStringLiteral("Print the Key Tip coverage report for every ribbon page and exit (non-zero on failure).")
    );
    parser.addOption(captureOption);
    parser.addOption(captureWidthOption);
    parser.addOption(auditKeyTipsOption);
    parser.process(a);

    if (parser.isSet(captureOption)) {
        const QString output = parser.value(captureOption);
        const int width      = parser.value(captureWidthOption).toInt();
        const bool ok        = ThemeGallery::captureAll(output, width);
        fprintf(stdout, "theme gallery: %s\n", ok ? qPrintable(output) : "failed");
        fflush(stdout);
        return ok ? 0 : 1;
    }

    if (parser.isSet(auditKeyTipsOption)) {
        MainWindow w;
        const bool ok = KeyTipAudit::run(&w, stdout);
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
