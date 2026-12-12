#ifndef THEMEGALLERY_H
#define THEMEGALLERY_H

#include <QString>

class QApplication;

/**
 * \if ENGLISH
 * @brief Offscreen capture helpers for MainWindowExample
 * @details Two entry points used by the command line switches and by the documentation scripts:
 *          - captureAll(): renders every built-in ribbon theme into one stacked PNG
 *            (`--capture-themes`, scripts/capture-theme-gallery.ps1)
 *          - captureWindow(): renders the whole demo window once at a fixed size, optionally on a
 *            given theme and ribbon tab (`--capture-shot`, scripts/capture-screens.ps1)
 *          Both render through QWidget::grab(), so they work on a headless/offscreen platform and
 *          never depend on the window being visible or on top.
 * \endif
 *
 * \if CHINESE
 * @brief MainWindowExample 的离屏截图工具
 * @details 命令行开关与文档脚本使用的两个入口：
 *          - captureAll()：把所有内置 ribbon 主题渲染成一张纵向排布的 PNG
 *            （`--capture-themes`、scripts/capture-theme-gallery.ps1）
 *          - captureWindow()：按固定尺寸渲染一次完整的示例窗口，可指定主题与 ribbon 标签页
 *            （`--capture-shot`、scripts/capture-screens.ps1）
 *          两者都通过 QWidget::grab() 完成，因此在无桌面/offscreen 平台同样可用，不依赖窗口可见或置顶。
 * \endif
 */
namespace ThemeGallery
{
/// Options for captureWindow(); an unset (-1) theme/tab keeps the application default.
struct ShotOptions
{
    QString outputPath;   ///< Destination PNG
    int width { 1600 };    ///< Client width in logical pixels
    int height { 900 };    ///< Client height in logical pixels
    int theme { -1 };      ///< SARibbonTheme value, or -1 to keep the default theme
    int tabIndex { 0 };    ///< Ribbon category index to activate
    bool contextCategory { false };  ///< Also show the contextual categories
    bool backstage { false };        ///< Open the application button backstage before grabbing
    bool ribbonOnly { false };       ///< Grab only the ribbon bar instead of the whole window
};

/// Capture all themes to `outputPath`; returns false when the image cannot be saved.
bool captureAll(const QString& outputPath, int width);

/// Capture one full demo window to `options.outputPath`; returns false when it cannot be saved.
bool captureWindow(const ShotOptions& options);
}  // namespace ThemeGallery

#endif  // THEMEGALLERY_H
