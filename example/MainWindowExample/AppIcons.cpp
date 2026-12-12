#include "AppIcons.h"

#include <QFile>
#include <QGuiApplication>
#include <QHash>
#include <QPainter>
#include <QPixmap>
#include <QScreen>
#include <QStringList>
#include <QtGlobal>

/**
 * \if ENGLISH
 * @brief Implementation details of the themed icon access layer
 * @details Resource layout. tools/gen_example_icons.py writes one light and one dark variant of
 *          every icon and lists them in resouce.qrc. Two layouts are accepted here so that the
 *          helper keeps working whether the qrc carries aliases or the plain generated paths:
 *          `:/icons/light/file-save.svg` (alias form) and
 *          `:/icons/light/icon/light/file-save.svg` (plain `prefix + relative file` form).
 *          Gallery tiles follow the same rule under `:/gallery-icons`.
 *
 *          Caching. A ribbon rebuild asks for the same icon name dozens of times and QIcon holds a
 *          lazily created engine, so the resolved QIcon is cached per name and invalidated when the
 *          mode changes. Missing names are cached as null icons too: a negative answer is just as
 *          expensive to compute and the answer cannot change while the mode is stable.
 * @note Nothing in here asserts or warns on an unknown name; a missing icon is a normal state while
 *       the icon set is being regenerated.
 * \endif
 *
 * \if CHINESE
 * @brief 主题图标访问层的内部实现
 * @details 资源布局。tools/gen_example_icons.py 为每个图标生成浅色与深色两个变体并写进
 *          resouce.qrc。这里同时接受两种布局，使本层在 qrc 使用别名或原始生成路径时都能工作：
 *          `:/icons/light/file-save.svg`（别名形式）与
 *          `:/icons/light/icon/light/file-save.svg`（`前缀 + 相对文件` 形式）。
 *          gallery 图标按同样规则位于 `:/gallery-icons` 下。
 *
 *          缓存。一次 ribbon 重建会重复请求同一个图标名几十次，而 QIcon 内部引擎是惰性创建的，
 *          因此按名字缓存解析后的 QIcon，并在模式切换时失效。缺失的名字同样缓存为空图标：
 *          否定结果的计算代价相同，而模式不变时该结果不会改变。
 * @note 这里对未知名字既不 assert 也不告警；在图标集重新生成期间，图标缺失是正常状态。
 * \endif
 */
namespace
{

/// Icon mode shared by every call site
AppIcons::Mode gMode = AppIcons::Mode::Light;

/**
 * \if ENGLISH
 * @brief Per-mode icon cache
 * @details Kept in a function-local static so the cache is created on first use and destroyed with
 *          the application instead of during static destruction.
 * \endif
 *
 * \if CHINESE
 * @brief 按模式区分的图标缓存
 * @details 放在函数内静态变量中：首次使用时创建，随应用退出销毁，避免静态析构顺序问题。
 * \endif
 */
struct IconCache
{
    QHash< QString, QIcon > icons;         ///< Themed icons by name
    QHash< QString, QIcon > galleryIcons;  ///< Themed gallery tiles by name
    QIcon applicationIcon;                 ///< Application / window icon
};

// The process wide icon cache
IconCache& cache()
{
    static IconCache instance;
    return instance;
}

// Folder name of the active mode
QString modeFolder(AppIcons::Mode mode)
{
    return mode == AppIcons::Mode::Dark ? QStringLiteral("dark") : QStringLiteral("light");
}

// Strip a trailing .svg extension from an icon name
QString baseName(const QString& name)
{
    QString key = name.trimmed();
    if (key.endsWith(QLatin1String(".svg"), Qt::CaseInsensitive)) {
        key.chop(4);
    }
    return key;
}

// True when the reference already is a resource path or a plain file reference
bool isReference(const QString& reference)
{
    return reference.startsWith(QLatin1String(":/")) || reference.contains(QLatin1Char('/'))
           || reference.contains(QLatin1Char('\\'));
}

// Candidate resource paths of one icon in one mode, most specific first
QStringList candidates(const QString& root, const QString& setFolder, const QString& name, AppIcons::Mode mode)
{
    const QString folder = modeFolder(mode);
    const QString base   = root + QLatin1Char('/') + folder + QLatin1Char('/');
    QStringList list;
    // Alias form written by a qrc that carries aliases
    list.append(base + name + QStringLiteral(".svg"));
    // Plain form produced by gen_example_icons.py: prefix + relative file
    if (setFolder.isEmpty()) {
        list.append(base + QStringLiteral("icon/") + folder + QLatin1Char('/') + name + QStringLiteral(".svg"));
    } else {
        list.append(base + QStringLiteral("icon/") + setFolder + QLatin1Char('/') + folder + QLatin1Char('/') + name
                    + QStringLiteral(".svg"));
    }
    return list;
}

// Resolve one icon name in one mode; empty when neither layout provides the file
QString resolvePath(const QString& root, const QString& setFolder, const QString& name, AppIcons::Mode mode)
{
    if (name.isEmpty()) {
        return QString();
    }
    if (isReference(name)) {
        // A caller may pass a resource path or a plain file; pass it through untouched.
        return name;
    }
    const QString key = baseName(name);
    if (key.isEmpty()) {
        return QString();
    }
    const QStringList paths = candidates(root, setFolder, key, mode);
    for (const QString& path : paths) {
        if (QFile::exists(path)) {
            return path;
        }
    }
    return QString();
}

// Render one icon file into a pixmap of side x side logical pixels
QPixmap renderPixmap(const QString& path, int side, qreal devicePixelRatio)
{
    if (path.isEmpty() || side <= 0) {
        return QPixmap();
    }
    const QIcon source(path);
    if (source.isNull()) {
        return QPixmap();
    }
    const qreal ratio      = devicePixelRatio > 0.0 ? devicePixelRatio : 1.0;
    const int deviceSide   = qMax(1, qRound(side * ratio));
    QPixmap pixmap(deviceSide, deviceSide);
    pixmap.setDevicePixelRatio(ratio);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    source.paint(&painter, QRect(0, 0, side, side), Qt::AlignCenter, QIcon::Normal, QIcon::Off);
    painter.end();
    return pixmap;
}

// The device pixel ratio of the primary screen, 1.0 when there is no screen
qreal primaryDevicePixelRatio()
{
    if (const QScreen* screen = QGuiApplication::primaryScreen()) {
        const qreal ratio = screen->devicePixelRatio();
        if (ratio > 0.0) {
            return ratio;
        }
    }
    return 1.0;
}

}  // namespace

/**
 * \if ENGLISH
 * @brief Switch the icon set used by icon() and galleryIcon()
 * @details The mode is process wide because the ribbon and the chrome ask for icons at different
 *          times and must agree on the variant. Changing the mode drops the cache, so already
 *          created QIcons keep their pixmaps while new lookups resolve the new variant.
 * @param mode Icon mode to use from now on
 * \endif
 *
 * \if CHINESE
 * @brief 切换 icon()/galleryIcon() 使用的图标集
 * @details 模式是进程级的：ribbon 与外壳在不同时刻取图标，必须使用同一个变体。切换模式会清空缓存，
 *          已创建的 QIcon 保留自己的 pixmap，之后的查询才解析新变体。
 * @param mode 之后使用的图标模式
 * \endif
 */
void AppIcons::setMode(Mode mode)
{
    if (gMode == mode) {
        return;
    }
    gMode = mode;
    clearCache();
}

/**
 * \if ENGLISH
 * @brief Switch the icon set from a boolean light/dark flag
 * @param dark True for the dark variant
 * \endif
 *
 * \if CHINESE
 * @brief 通过浅色/深色布尔标记切换图标集
 * @param dark true 使用深色变体
 * \endif
 */
void AppIcons::setDark(bool dark)
{
    setMode(dark ? Mode::Dark : Mode::Light);
}

/**
 * \if ENGLISH
 * @brief Icon mode currently in use
 * @return The active icon mode
 * \endif
 *
 * \if CHINESE
 * @brief 当前使用的图标模式
 * @return 当前图标模式
 * \endif
 */
AppIcons::Mode AppIcons::mode()
{
    return gMode;
}

/**
 * \if ENGLISH
 * @brief Whether the dark icon set is active
 * @return True when the active mode is the dark variant
 * \endif
 *
 * \if CHINESE
 * @brief 当前是否为深色图标集
 * @return 当前模式为深色变体时返回 true
 * \endif
 */
bool AppIcons::isDark()
{
    return gMode == Mode::Dark;
}

/**
 * \if ENGLISH
 * @brief Resource path of one named icon in the active mode
 * @details Returns an empty string when neither accepted layout provides the file, which is the
 *          normal state while the icon set is being regenerated. A name that already looks like a
 *          resource path is returned unchanged, so callers may mix names and plain files.
 * @param name Icon name from the design manifest, e.g. "file-save"
 * @return The resolved resource path, or an empty string
 * \endif
 *
 * \if CHINESE
 * @brief 当前模式下某个图标名的资源路径
 * @details 两种布局都找不到文件时返回空字符串，这在图标集重新生成期间是正常状态。形如资源路径的名字
 *          会原样返回，因此调用方可以混用图标名与普通文件。
 * @param name 设计清单里的图标名，例如 "file-save"
 * @return 解析出的资源路径；不存在时返回空字符串
 * \endif
 */
QString AppIcons::resourcePath(const QString& name)
{
    return resolvePath(QStringLiteral(":/icons"), QString(), name, gMode);
}

/**
 * \if ENGLISH
 * @brief Themed QIcon for a name
 * @details Cached per name and mode. An unknown name yields a null QIcon and never crashes or
 *          asserts, because the demo has to survive a partially regenerated icon set.
 * @param name Icon name from the design manifest
 * @return The themed icon, or a null icon when the name does not exist
 * \endif
 *
 * \if CHINESE
 * @brief 某个图标名的主题 QIcon
 * @details 按名字与模式缓存。未知名字返回空 QIcon，绝不崩溃或断言，因为示例必须能在图标集只生成了一部分时
 *          正常运行。
 * @param name 设计清单里的图标名
 * @return 主题图标；名字不存在时返回空图标
 * \endif
 */
QIcon AppIcons::icon(const QString& name)
{
    if (name.isEmpty()) {
        return QIcon();
    }
    IconCache& icons = cache();
    const auto it    = icons.icons.constFind(name);
    if (it != icons.icons.constEnd()) {
        return it.value();
    }
    const QString path = resourcePath(name);
    QIcon resolved;
    if (!path.isEmpty()) {
        resolved = QIcon(path);
    }
    icons.icons.insert(name, resolved);
    return resolved;
}

/**
 * \if ENGLISH
 * @brief Themed QIcon for a name in an explicit mode
 * @details Exists for one real case: a theme with a dark header and light content (Office 2016
 *          Blue/Green, Modern Blue, Classic Blue, Tonal Light). The ribbon content keeps the light
 *          icon set while the caption rows - quick access bar, right button group, window button bar
 *          - need the light glyphs, i.e. the dark icon set. Those views are few and their icons are
 *          resolved once per theme change, so this path does not use the per-mode cache.
 * @param name Icon name from the design manifest
 * @param mode Icon set to resolve against, independent of the active mode
 * @return The themed icon, or a null icon when the name does not exist in that mode
 * \endif
 *
 * \if CHINESE
 * @brief 指定模式下的主题 QIcon
 * @details 只为一个真实场景存在：深色标题栏 + 浅色内容区的主题（Office 2016 蓝/绿、Modern Blue、
 *          Classic Blue、Tonal Light）。ribbon 内容区保持浅色图标集，而标题行——快速访问栏、右侧按钮组、
 *          窗口按钮栏——需要浅色图形，也就是深色图标集。这些视图数量很少，且只在主题切换时解析一次，
 *          因此本路径不使用按模式区分的缓存。
 * @param name 设计清单里的图标名
 * @param mode 要解析的图标集，独立于当前模式
 * @return 主题图标；该模式下不存在时返回空图标
 * \endif
 */
QIcon AppIcons::icon(const QString& name, Mode mode)
{
    if (mode == gMode) {
        return icon(name);
    }
    const QString path = resolvePath(QStringLiteral(":/icons"), QString(), name, mode);
    return path.isEmpty() ? QIcon() : QIcon(path);
}

/**
 * \if ENGLISH
 * @brief Themed pixmap for a name
 * @details The SVG is rendered once into a pixmap whose device pixel ratio matches the requested
 *          one, so text and hairlines stay crisp on high-DPI screens. Returns a null pixmap for an
 *          unknown name; callers paint the widget without an icon in that case.
 * @param name Icon name from the design manifest
 * @param side Requested side in logical pixels
 * @param devicePixelRatio Target device pixel ratio, 1.0 when omitted
 * @return The themed pixmap, or a null pixmap
 * \endif
 *
 * \if CHINESE
 * @brief 某个图标名的主题 QPixmap
 * @details SVG 只按请求的设备像素比渲染一次，因此高 DPI 屏上文字与发丝线仍然清晰。未知名字返回空
 *          pixmap；此时调用方绘制不带图标的控件。
 * @param name 设计清单里的图标名
 * @param side 请求的逻辑边长
 * @param devicePixelRatio 目标设备像素比，省略时为 1.0
 * @return 主题 pixmap；不存在时返回空 pixmap
 * \endif
 */
QPixmap AppIcons::pixmap(const QString& name, int side, qreal devicePixelRatio)
{
    if (name.isEmpty() || side <= 0) {
        return QPixmap();
    }
    const QString path = resourcePath(name);
    if (path.isEmpty()) {
        return QPixmap();
    }
    const qreal ratio = devicePixelRatio > 0.0 ? devicePixelRatio : primaryDevicePixelRatio();
    return renderPixmap(path, side, ratio);
}

/**
 * \if ENGLISH
 * @brief Themed gallery tile icon
 * @details Gallery tiles are authored at a larger scale than command icons, so they resolve through
 *          the `:/gallery-icons` set instead of `:/icons`. Cached per name and mode like icon().
 * @param name Gallery tile name, e.g. "tile-docx"
 * @return The themed tile icon, or a null icon when the name does not exist
 * \endif
 *
 * \if CHINESE
 * @brief gallery 磁贴的主题图标
 * @details gallery 磁贴的设计尺度大于命令图标，因此走 `:/gallery-icons` 而不是 `:/icons`。
 *          与 icon() 一样按名字和模式缓存。
 * @param name gallery 磁贴名，例如 "tile-docx"
 * @return 主题磁贴图标；名字不存在时返回空图标
 * \endif
 */
QIcon AppIcons::galleryIcon(const QString& name)
{
    if (name.isEmpty()) {
        return QIcon();
    }
    IconCache& icons = cache();
    const auto it    = icons.galleryIcons.constFind(name);
    if (it != icons.galleryIcons.constEnd()) {
        return it.value();
    }
    const QString path = resolvePath(QStringLiteral(":/gallery-icons"), QStringLiteral("gallery"), name, gMode);
    QIcon resolved;
    if (!path.isEmpty()) {
        resolved = QIcon(path);
    }
    icons.galleryIcons.insert(name, resolved);
    return resolved;
}

/**
 * \if ENGLISH
 * @brief Application / window icon
 * @details The window icon must not change with the ribbon theme: it is shown by the task bar and
 *          the window system, both of which have their own background. The light app-logo variant is
 *          therefore used for every size, and the pixmaps are pre-rendered at the sizes the platform
 *          asks for so the task bar gets a crisp raster instead of a scaled one.
 * @return The application icon, or a null icon when app-logo.svg is missing
 * \endif
 *
 * \if CHINESE
 * @brief 应用/窗口图标
 * @details 窗口图标不应跟随 ribbon 主题：它由任务栏和窗口系统绘制，而有自己的背景。因此所有尺寸都用
 *          浅色 app-logo 变体，并预先按平台常用尺寸渲染好位图，让任务栏拿到清晰的像素而不是缩放结果。
 * @return 应用图标；app-logo.svg 缺失时返回空图标
 * \endif
 */
QIcon AppIcons::applicationIcon()
{
    IconCache& icons = cache();
    if (!icons.applicationIcon.isNull()) {
        return icons.applicationIcon;
    }
    const QString lightPath = resolvePath(QStringLiteral(":/icons"), QString(), QStringLiteral("app-logo"), Mode::Light);
    const QString darkPath  = resolvePath(QStringLiteral(":/icons"), QString(), QStringLiteral("app-logo"), Mode::Dark);
    const QString source    = lightPath.isEmpty() ? darkPath : lightPath;
    if (source.isEmpty()) {
        return QIcon();
    }
    QIcon appIcon;
    const int sizes[] = { 16, 20, 24, 32, 40, 48, 64, 96, 128, 256 };
    for (int side : sizes) {
        const QPixmap pixmap = renderPixmap(source, side, 1.0);
        if (!pixmap.isNull()) {
            appIcon.addPixmap(pixmap, QIcon::Normal, QIcon::Off);
        }
    }
    if (appIcon.isNull()) {
        // Rendering failed although the file exists: let QIcon parse the file itself.
        appIcon = QIcon(source);
    }
    icons.applicationIcon = appIcon;
    return appIcon;
}

/**
 * \if ENGLISH
 * @brief Whether the active mode provides this icon name
 * @param name Icon name from the design manifest
 * @return True when the name resolves to an existing resource
 * \endif
 *
 * \if CHINESE
 * @brief 当前模式是否提供该图标名
 * @param name 设计清单里的图标名
 * @return 名字能解析到已有资源时返回 true
 * \endif
 */
bool AppIcons::contains(const QString& name)
{
    return !resourcePath(name).isEmpty();
}

/**
 * \if ENGLISH
 * @brief Drop every cached icon
 * @details Called by setMode(); call it directly only when the resource contents changed without a
 *          mode switch, for example after regenerating the icon set.
 * \endif
 *
 * \if CHINESE
 * @brief 清空所有缓存的图标
 * @details 由 setMode() 调用；只有在资源内容变化但没有切换模式时才需要直接调用，例如重新生成了图标集。
 * \endif
 */
void AppIcons::clearCache()
{
    IconCache& icons = cache();
    icons.icons.clear();
    icons.galleryIcons.clear();
    icons.applicationIcon = QIcon();
}
