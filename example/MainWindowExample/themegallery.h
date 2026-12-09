#ifndef THEMEGALLERY_H
#define THEMEGALLERY_H

#include <QString>

class QApplication;

/**
 * \if ENGLISH
 * @brief Renders every built-in ribbon theme of MainWindowExample into one stacked PNG
 * @details Used by `--capture-themes` and scripts/capture-theme-gallery.ps1. The window is
 *          created once and only the theme is switched, so every row shares the exact same
 *          geometry and differs only by theme.
 * \endif
 *
 * \if CHINESE
 * @brief 把 MainWindowExample 的全部内置主题渲染成一张纵向排布的 PNG
 * @details 由 `--capture-themes` 与 scripts/capture-theme-gallery.ps1 调用。窗口只创建一次，
 *          仅切换主题，因此每行的几何完全一致，差异只来自主题本身。
 * \endif
 */
namespace ThemeGallery
{
/// Capture all themes to `outputPath`; returns false when the image cannot be saved.
bool captureAll(const QString& outputPath, int width);
}

#endif  // THEMEGALLERY_H
