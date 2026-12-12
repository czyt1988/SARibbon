#ifndef APPICONS_H
#define APPICONS_H

#include <QIcon>
#include <QPixmap>
#include <QString>

/**
 * \if ENGLISH
 * @brief Theme-aware icon access for the example
 * @details Every icon of the demo ships as one design source in
 *          `example/MainWindowExample/icon/src`; tools/gen_example_icons.py resolves it into a
 *          light and a dark colour variant under the `:/icons/light` and `:/icons/dark` resource
 *          prefixes. This class is the only place that knows which prefix is active, so call sites
 *          ask for an icon name and never for a file path. Icons are cached per name and mode,
 *          because a ribbon rebuild asks for the same name dozens of times.
 * @note Call setMode() before (re)creating actions: MainWindow does it from
 *       ribbonThemeChanged, and the actions keep their QIcon afterwards.
 * \endif
 *
 * \if CHINESE
 * @brief 示例程序的图标访问层（跟随主题）
 * @details 示例的每个图标只有一份设计源，位于
 *          `example/MainWindowExample/icon/src`；tools/gen_example_icons.py 把它解析成浅色与深色
 *          两个色彩变体，分别放在 `:/icons/light` 与 `:/icons/dark` 资源前缀下。只有本类知道当前
 *          使用哪个前缀，因此调用方只需给图标名，不要直接拼资源路径。图标按「名字 + 模式」缓存，
 *          因为一次 ribbon 重建会重复请求同一个名字几十次。
 * @note 请在创建 action 之前调用 setMode()：MainWindow 在 ribbonThemeChanged 里完成切换，
 *       之后 action 会保留新的 QIcon。
 * \endif
 */
namespace AppIcons
{
enum class Mode
{
    Light,
    Dark
};

// Set the icon mode used by icon()/galleryIcon()
void setMode(Mode mode);

// Set the icon mode from a light/dark flag
void setDark(bool dark);

// Current icon mode
Mode mode();

// True when the dark icon set is active
bool isDark();

// Resource path of one named icon in the active mode
QString resourcePath(const QString& name);

// Themed QIcon for a name; returns a null icon when the name does not exist
QIcon icon(const QString& name);

// Themed QIcon for a name in an explicit mode
// Used for the caption rows of a "dark header, light content" theme, where the chrome needs the
// light glyphs while the ribbon content keeps the dark ones.
QIcon icon(const QString& name, Mode mode);

// Themed pixmap for a name, rendered at side x side logical pixels
QPixmap pixmap(const QString& name, int side, qreal devicePixelRatio = 1.0);

// Themed gallery tile icon (icon/gallery set)
QIcon galleryIcon(const QString& name);

// Application / window icon
QIcon applicationIcon();

// True when the active mode provides this icon name
bool contains(const QString& name);

// Drop the cached icons (call after setMode())
void clearCache();
}  // namespace AppIcons

#endif  // APPICONS_H
