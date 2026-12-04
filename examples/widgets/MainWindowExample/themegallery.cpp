#include "themegallery.h"
#include "mainwindow.h"
#include "SARibbonBar.h"
#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QImage>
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
    const char* name;
    const char* family;
};

// Order is intentional: the modern family first (the recommended look), then the
// Office lineages, then the remaining classic themes.
const QVector< GalleryTheme >& themes()
{
    static const QVector< GalleryTheme > s_themes = {
        { SARibbonTheme::RibbonThemeModernLight, "Modern Light", "modern" },
        { SARibbonTheme::RibbonThemeModernDark, "Modern Dark", "modern" },
        { SARibbonTheme::RibbonThemeModernBlue, "Modern Blue", "modern" },
        { SARibbonTheme::RibbonThemeCadDark, "CAD Dark", "industrial" },
        { SARibbonTheme::RibbonThemeCadLight, "CAD Light", "industrial" },
        { SARibbonTheme::RibbonThemeEngineeringLight, "Engineering Light", "industrial" },
        { SARibbonTheme::RibbonThemeHmiAmber, "HMI Amber", "industrial" },
        { SARibbonTheme::RibbonThemeBlueprint, "Blueprint", "industrial" },
        { SARibbonTheme::RibbonThemeHighContrast, "High Contrast", "industrial" },
        { SARibbonTheme::RibbonThemeDraftingPaper, "Drafting Paper", "industrial" },
        { SARibbonTheme::RibbonThemeOffice2021Blue, "Office 2021 Blue", "modern" },
        { SARibbonTheme::RibbonThemeOffice2021Green, "Office 2021 Green", "modern" },
        { SARibbonTheme::RibbonThemeOffice2021Dark, "Office 2021 Dark", "modern" },
        { SARibbonTheme::RibbonThemeOffice2016Blue, "Office 2016 Blue", "classic" },
        { SARibbonTheme::RibbonThemeOffice2016Green, "Office 2016 Green", "classic" },
        { SARibbonTheme::RibbonThemeOffice2016Dark, "Office 2016 Dark", "classic" },
        { SARibbonTheme::RibbonThemeDark, "Dark", "modern" },
        { SARibbonTheme::RibbonThemeDark2, "Dark 2", "modern" },
        { SARibbonTheme::RibbonThemeOffice2013, "Office 2013", "classic" },
        { SARibbonTheme::RibbonThemeWindows7, "Windows 7", "classic" }
    };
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

    MainWindow window;
    // MainWindow::initUI() maximizes the demo window during construction; the
    // gallery needs an exact, repeatable row width, so undo the maximized state
    // and pin the client size before the first paint.
    window.setWindowState(Qt::WindowNoState);
    window.setFixedSize(width, 760);
    window.show();
    settle();
    // Move after show: Windows may reposition the window on the first show, which
    // would leave the pointer sitting on the close button (baked red hover fill).
    window.move(-width - 200, -200);
    settle();
    // Capturing a hidden window is deterministic: no hover/pressed state from the
    // physical pointer can leak into the rows. QWidget::grab() renders offscreen.
    window.hide();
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
        painter.drawText(QRect(pad, y, contentW - 80, labelH), Qt::AlignLeft | Qt::AlignVCenter, QString::fromLatin1(item.name));
        painter.setPen(QColor(0x9A, 0xA1, 0xAA));
        painter.setFont(metaFont);
        painter.drawText(QRect(pad, y, contentW, labelH), Qt::AlignRight | Qt::AlignVCenter, QString::fromLatin1(item.family));

        const int rowY = y + labelH;
        painter.drawPixmap(pad, rowY, rows.at(i));
        painter.setPen(QColor(0xD5, 0xD9, 0xDF));
        painter.drawRect(QRect(pad - 1, rowY - 1, contentW + 1, rows.at(i).height() + 1));
        y = rowY + rowHeight + rowGap;
    }
    painter.end();

    QDir().mkpath(QFileInfo(outputPath).absolutePath());
    const bool ok = image.save(outputPath, "PNG");
    if (!ok) {
        qWarning() << "ThemeGallery: failed to save" << outputPath;
    }
    return ok;
}
}  // namespace ThemeGallery
