#include "themegallery.h"
#include "mainwindow.h"
#include "SARibbonContextCategory.h"
#include "SARibbonThemeData.h"
#include "SARibbonBar.h"
#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QImage>
#include <QImageWriter>
#include <QPainter>
#include <QPixmap>
#include <QThread>
#include <QVector>
#include <QDebug>

namespace
{
struct GalleryTheme
{
    SARibbonTheme theme;
    QString name;
    QString family;
};

// Built from the core theme descriptor table so the gallery follows the family model
// automatically when a theme is added, renamed or moved between families.
const QVector< GalleryTheme >& themes()
{
    static const QVector< GalleryTheme > s_themes = []() {
        QVector< GalleryTheme > list;
        const QList< SARibbonThemeFamily > families = SA::SARibbonThemeData::families();
        for (SARibbonThemeFamily family : families) {
            const QList< SARibbonTheme > themes = SA::SARibbonThemeData::themesOfFamily(family);
            for (SARibbonTheme theme : themes) {
                list.append({ theme,
                              SA::SARibbonThemeData::themeDisplayName(theme),
                              SA::SARibbonThemeData::familyDisplayName(family) });
            }
        }
        return list;
    }();
    return s_themes;
}

// Let the style sheet propagate and the ribbon relayout before grabbing.
void settle()
{
    QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
    QThread::msleep(30);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
}

// A window that was maximized under the pointer can keep WA_UnderMouse on its
// close button; the capture would bake a red hover fill into the first row.
void clearHoverState(QWidget* root)
{
    if (!root) {
        return;
    }
    root->setAttribute(Qt::WA_UnderMouse, false);
    const QList< QWidget* > children = root->findChildren< QWidget* >();
    for (QWidget* child : children) {
        if (child) {
            child->setAttribute(Qt::WA_UnderMouse, false);
        }
    }
}

// QPixmap::save()/QImage::save() only return false, which hides why a capture failed (for
// example a destination the process may not write). Go through QImageWriter so the reason
// reaches the caller's console.
bool savePng(const QImage& image, const QString& path)
{
    QImageWriter writer(path, "PNG");
    if (writer.write(image)) {
        return true;
    }
    qWarning() << "ThemeGallery: failed to save" << path << writer.errorString();
    return false;
}
}  // namespace

namespace ThemeGallery
{
bool captureAll(const QString& outputPath, int width)
{
    if (outputPath.isEmpty()) {
        return false;
    }
    if (width < 900) {
        width = 900;
    }

    MainWindow window(nullptr, false);
    // WA_DontShowOnScreen lays the window out and renders it without creating a visible
    // native window: no window flash, no hover/pressed state from the physical pointer, and
    // the real platform font database is still used (unlike the offscreen QPA).
    window.setAttribute(Qt::WA_DontShowOnScreen, true);
    window.setWindowState(Qt::WindowNoState);
    window.setFixedSize(width, 760);
    window.show();
    settle();
    if (window.width() != width) {
        window.resize(width, 760);
        settle();
    }

    const QVector< GalleryTheme >& list = themes();
    QVector< QPixmap > rows;
    int rowHeight = 0;
    for (const GalleryTheme& item : list) {
        window.setRibbonTheme(item.theme);
        settle();
        clearHoverState(&window);
        SARibbonBar* bar = window.ribbonBar();
        if (!bar) {
            continue;
        }
        // The demo's title-color timer writes transient black/white/blue title
        // colors; a theme contact sheet must not bake whichever tick happened to
        // be current. Reset to "follow the theme QSS color" before grabbing.
        bar->setWindowTitleBackgroundBrush(Qt::NoBrush);
        bar->setWindowTitleTextColor(QColor());
        const QPixmap row = window.grab(QRect(0, 0, window.width(), bar->height()));
        rowHeight = qMax(rowHeight, row.height());
        rows.append(row);
    }
    if (rows.isEmpty()) {
        return false;
    }

    const int pad      = 24;
    const int labelH   = 26;
    const int rowGap   = 14;
    const int headerH  = 64;
    const int contentW = width;
    const int totalH   = pad * 2 + headerH + rows.size() * (labelH + rowHeight + rowGap) - rowGap;

    QImage image(contentW + pad * 2, totalH, QImage::Format_ARGB32_Premultiplied);
    image.fill(QColor(0xF2, 0xF3, 0xF5));

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    QFont titleFont = QApplication::font();
    titleFont.setPointSizeF(titleFont.pointSizeF() + 4.0);
    titleFont.setBold(true);
    QFont labelFont = QApplication::font();
    labelFont.setPointSizeF(qMax(8.0, labelFont.pointSizeF() - 0.5));
    QFont metaFont = labelFont;
    metaFont.setPointSizeF(qMax(7.5, metaFont.pointSizeF() - 1.0));

    painter.setPen(QColor(0x1F, 0x23, 0x28));
    painter.setFont(titleFont);
    painter.drawText(QRect(pad, pad - 6, contentW, 30), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("SARibbon theme gallery"));
    painter.setPen(QColor(0x6B, 0x72, 0x80));
    painter.setFont(labelFont);
    painter.drawText(QRect(pad, pad + 24, contentW, 22),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("MainWindowExample · %1 themes · %2 px").arg(rows.size()).arg(width));

    int y = pad + headerH;
    for (int i = 0; i < rows.size(); ++i) {
        const GalleryTheme& item = list.at(i);
        painter.setPen(QColor(0x37, 0x41, 0x51));
        painter.setFont(labelFont);
        painter.drawText(QRect(pad, y, contentW - 80, labelH), Qt::AlignLeft | Qt::AlignVCenter, item.name);
        painter.setPen(QColor(0x9A, 0xA1, 0xAA));
        painter.setFont(metaFont);
        painter.drawText(QRect(pad, y, contentW, labelH), Qt::AlignRight | Qt::AlignVCenter, item.family);

        const int rowY = y + labelH;
        painter.drawPixmap(pad, rowY, rows.at(i));
        painter.setPen(QColor(0xD5, 0xD9, 0xDF));
        painter.drawRect(QRect(pad - 1, rowY - 1, contentW + 1, rows.at(i).height() + 1));
        y = rowY + rowHeight + rowGap;
    }
    painter.end();

    QDir().mkpath(QFileInfo(outputPath).absolutePath());
    return savePng(image, outputPath);
}

bool captureWindow(const ShotOptions& options)
{
    if (options.outputPath.isEmpty()) {
        return false;
    }
    const int width  = qMax(640, options.width);
    const int height = qMax(480, options.height);

    MainWindow window(nullptr, false);
    // WA_DontShowOnScreen gets the window laid out and renderable without a visible native
    // window, so a capture never flashes on the desktop and no live hover state can leak in.
    window.setAttribute(Qt::WA_DontShowOnScreen, true);
    window.setWindowState(Qt::WindowNoState);
    window.setFixedSize(width, height);
    window.show();
    settle();

    if (options.theme >= 0) {
        window.setRibbonTheme(static_cast< SARibbonTheme >(options.theme));
        settle();
    }
    SARibbonBar* bar = window.ribbonBar();
    if (bar) {
        if (options.contextCategory) {
            const QList< SARibbonContextCategory* > contexts = bar->contextCategoryList();
            for (SARibbonContextCategory* context : contexts) {
                bar->showContextCategory(context);
            }
            settle();
        }
        if (options.tabIndex >= 0 && bar->categoryByIndex(options.tabIndex)) {
            bar->setCurrentIndex(options.tabIndex);
            settle();
        }
        // The demo's title-color timer writes transient title colors; a capture must not bake
        // whichever tick happened to be current.
        bar->setWindowTitleBackgroundBrush(Qt::NoBrush);
        bar->setWindowTitleTextColor(QColor());
        if (options.backstage && bar->applicationButton()) {
            bar->applicationButton()->click();
            // The backstage slides in with a property animation; give it real time to finish
            // before the window is grabbed, otherwise the capture shows a half-slid panel.
            for (int step = 0; step < 16; ++step) {
                QCoreApplication::processEvents(QEventLoop::AllEvents, 40);
                QThread::msleep(40);
            }
            settle();
        }
    }
    settle();

    // Grabbing the laid-out (not shown) window is deterministic and does not depend on the
    // compositor: QWidget::grab() renders the widget tree offscreen.
    clearHoverState(&window);
    QPixmap shot;
    if (options.ribbonOnly) {
        // The ribbon strip only: what a documentation page usually needs, and it keeps the image
        // small because the ribbon height is the interesting part.
        SARibbonBar* ribbon = window.ribbonBar();
        const int stripHeight = ribbon ? ribbon->height() + 2 : window.height();
        shot = window.grab(QRect(0, 0, window.width(), stripHeight));
    } else {
        shot = window.grab();
    }
    if (shot.isNull()) {
        return false;
    }
    QDir().mkpath(QFileInfo(options.outputPath).absolutePath());
    return savePng(shot.toImage(), options.outputPath);
}
}  // namespace ThemeGallery
