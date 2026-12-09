#include "SARibbonCoreUtil.h"
#include <QDebug>
#include <QGuiApplication>
#include <QStyleHints>
#include <QSettings>
#include <QProcess>

// 计划 02 S1：函数体自 src/widgets/SARibbonUtil.cpp 纯 move（仅 saIsRTL 的
// widgets 版的 QApplication 调用换成行为等价的 QGuiApplication 调用）。
namespace SA
{

/**
 * @brief makeColorVibrant 让颜色鲜艳
 * @param c 原来的颜色
 * @param saturationDelta 增加饱和度（上限255）
 * @param valueDelta 增加明度（上限255）
 * @return
 */
QColor makeColorVibrant(const QColor& c, int saturationDelta, int valueDelta)
{
    int h, s, v, a;
    c.getHsv(&h, &s, &v, &a);  // 分解HSV分量

    // 增加饱和度（上限255）
    s = qMin(s + saturationDelta, 255);
    // 增加明度（上限255）
    v = qMin(v + valueDelta, 255);

    return QColor::fromHsv(h, s, v, a);  // 重新生成颜色
}

/**
 * @brief 按照指定的新高度，保持宽高比缩放 QSize
 *
 * 此函数根据原始尺寸的宽高比，计算出在指定新高度下的对应宽度，
 * 并返回一个新的 QSize 对象。
 *
 * @param originalSize 原始尺寸。
 * @param newHeight    缩放后的新高度。
 * @return             按比例缩放后的 QSize。
 *
 * @par 示例：
 * @code
 * QSize original(800, 600);
 * QSize scaled = scaleSizeByHeight(original, 300);
 * // scaled 将是 (400, 300)
 * @endcode
 */
QSize scaleSizeByHeight(const QSize& originalSize, int newHeight)
{
    // 检查原始尺寸高度、宽度是否有效，以及目标高度是否有效
    if (originalSize.height() <= 0 || originalSize.width() < 0 || newHeight <= 0) {
        return QSize(0, 0);  // 无效输入返回零尺寸
    }

    // 计算宽高比并缩放
    float aspectRatio = static_cast< float >(originalSize.width()) / static_cast< float >(originalSize.height());
    int newWidth      = static_cast< int >(newHeight * aspectRatio);
    return QSize(newWidth, newHeight);
}

/**
 * @brief 按照指定的新高度，宽高比为1:factor缩放 QSize。
 *
 * 此函数根据原始尺寸的宽高比，计算出在指定新高度下的对应宽度，
 * 并返回一个新的 QSize 对象。
 *
 * @param originalSize 原始尺寸。
 * @param newHeight    缩放后的新高度。
 * @param factor    宽高比 1:factor factor=1时，此函数和scaleSizeByHeight的两参数版本一样，如果factor=0.5，则宽高比为1:0.5，也就是高度扩充2倍，宽度扩充1倍
 * @return             按比例缩放后的 QSize。
 *
 * @par 示例：
 * @code
 * QSize original(800, 600);
 * QSize scaled = scaleSizeByHeight(original, 300, 2);
 * // scaled 将是 (600, 300)
 * @endcode
 */
QSize scaleSizeByHeight(const QSize& originalSize, int newHeight, qreal factor)
{
    // 1. 参数合法性检查
    if (originalSize.height() <= 0 || originalSize.width() < 0 || newHeight <= 0 || qFuzzyIsNull(factor)) {
        return QSize(0, 0);
    }

    // 2. 计算原始宽高比
    const qreal originalAspect = static_cast< qreal >(originalSize.width()) / static_cast< qreal >(originalSize.height());

    // 3. 把用户提供的 1:factor 转换成真正的目标宽高比
    //    目标宽高比 = originalAspect / factor
    const qreal targetAspect = originalAspect / factor;

    // 4. 根据新高度反推宽度
    const int newWidth = qRound(newHeight * targetAspect);

    return QSize(newWidth, newHeight);
}

/**
 * @brief 按照指定的新宽度，保持宽高比缩放 QSize。
 *
 * 此函数根据原始尺寸的宽高比，计算出在指定新宽度下的对应高度，
 * 并返回一个新的 QSize 对象。
 *
 * @param originalSize 原始尺寸。
 * @param newWidth     缩放后的新宽度。
 * @return             按比例缩放后的 QSize。
 *
 * @par 示例：
 * @code
 * QSize original(800, 600);
 * QSize scaled = scaleSizeByWidth(original, 400);
 * // scaled 将是 (400, 300)
 * @endcode
 */
QSize scaleSizeByWidth(const QSize& originalSize, int newWidth)
{
    // 检查原始尺寸宽度、高度是否有效，以及目标宽度是否有效
    if (originalSize.width() <= 0 || originalSize.height() < 0 || newWidth <= 0) {
        return QSize(0, 0);  // 无效输入返回零尺寸
    }

    // 计算高宽比并缩放
    float aspectRatio = static_cast< float >(originalSize.height()) / static_cast< float >(originalSize.width());
    int newHeight     = static_cast< int >(newWidth * aspectRatio);
    return QSize(newWidth, newHeight);
}

/**
 * @brief 为 QIcon 生成指定 devicePixelRatio 的高分辨率 pixmap
 *
 * 之所以提供此函数，是因为 Qt5 的 QIcon::pixmap() 没有 devicePixelRatio 参数，而Qt6做了适配，为此专门提供一个兼容函数
 *
 * @param icon   图标源
 * @param size   期望的逻辑像素大小（控件坐标系）
 * @param devicePixelRatio    目标屏幕的实时 devicePixelRatio（可用 QWindow::devicePixelRatio() 获取）
 * @param mode   图标模式（Normal/Disabled/Active/Selected）
 * @param state  图标状态（On/Off）
 * @return 已设置好 devicePixelRatio 的 QPixmap，可直接 drawPixmap 使用
 */
QPixmap iconToPixmap(const QIcon& icon, const QSize& size, qreal devicePixelRatio, QIcon::Mode mode, QIcon::State state)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return icon.pixmap(size, devicePixelRatio, mode, state);
#else
    Q_UNUSED(devicePixelRatio);
    return icon.pixmap(size, mode, state);
#endif
}

/**
 * \if ENGLISH
 * @brief Check if the application layout direction is Right-to-Left (RTL)
 * @return true if layout direction is Qt::RightToLeft, false otherwise
 * \endif
 *
 * \if CHINESE
 * @brief 检查应用程序布局方向是否为从右到左（RTL）
 * @return 如果布局方向为 Qt::RightToLeft 返回 true，否则返回 false
 * \endif
 */
bool saIsRTL()
{
    return QGuiApplication::layoutDirection() == Qt::RightToLeft;
}

/**
 * \if ENGLISH
 * @brief Mirror X coordinate for RTL layout support
 * @param x The original X coordinate
 * @param containerWidth The width of the container
 * @param elementWidth The width of the element
 * @return containerWidth - x - elementWidth when RTL, x unchanged when LTR
 * \endif
 *
 * \if CHINESE
 * @brief 为 RTL 布局支持镜像 X 坐标
 * @param x 原始 X 坐标
 * @param containerWidth 容器宽度
 * @param elementWidth 元素宽度
 * @return RTL 时返回 containerWidth - x - elementWidth，LTR 时返回 x 不变
 * \endif
 */
int saMirrorX(int x, int containerWidth, int elementWidth)
{
    if (saIsRTL()) {
        return containerWidth - x - elementWidth;
    }
    return x;
}

/**
 * @brief Check if the operating system uses dark mode
 *
 * Detects dark mode via three tiers:
 * 1. Qt 6.5+: Uses QGuiApplication::styleHints()->colorScheme()
 * 2. Qt < 6.5 Windows: Reads registry AppsUseLightTheme
 * 3. Qt < 6.5 macOS: Runs 'defaults read -g AppleInterfaceStyle'
 * 4. Qt < 6.5 Linux: Runs 'gsettings get org.gnome.desktop.interface color-scheme'
 * 5. All other cases: Returns false (assume light mode)
 *
 * @return true if OS dark mode is active, false otherwise
 */
bool isOperatingSystemInDarkMode()
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    // Qt 6.5+ has native cross-platform API
    return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
#elif defined(Q_OS_WIN32)
    // Windows: Read registry AppsUseLightTheme
    // DWORD value 0 = dark mode, 1 = light mode
    // Registry path: HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize
    QSettings settings("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                       QSettings::NativeFormat);
    bool ok   = false;
    int value = settings.value("AppsUseLightTheme", 1).toInt(&ok);
    return (ok && value == 0);
#elif defined(Q_OS_MACOS)
    // macOS: Run 'defaults read -g AppleInterfaceStyle'
    // Returns "Dark" if dark mode is active, empty otherwise
    QProcess process;
    process.start("/usr/bin/defaults", QStringList() << "read" << "-g" << "AppleInterfaceStyle");
    process.waitForFinished(3000);
    QString output = QString::fromUtf8(process.readAllStandardOutput()).trimmed();
    return output.contains("Dark", Qt::CaseInsensitive);
#elif defined(Q_OS_LINUX)
    // Linux: Try gsettings for GNOME 42+
    // Returns "dark" or "prefer-dark" in dark mode
    QProcess process;
    process.start("gsettings", QStringList() << "get" << "org.gnome.desktop.interface" << "color-scheme");
    process.waitForFinished(3000);
    QString output = QString::fromUtf8(process.readAllStandardOutput()).trimmed();
    return output.contains("dark", Qt::CaseInsensitive);
#else
    // Unknown platform or headless: assume light mode
    return false;
#endif
}

/**
 * @brief 系统暗色模式自动切换开关的存储
 *
 * 使用函数内静态变量而非全局静态变量，避免静态初始化顺序问题
 * @return 开关变量的引用
 */
static bool& systemDarkModeAutoSwitchFlag()
{
    static bool enable = true;
    return enable;
}

/**
 * \if ENGLISH
 * @brief Enable or disable automatic theme switching by system dark mode
 * @details SARibbonMainWindow and SARibbonWidget check the operating system color scheme
 * during construction: when the system is in dark mode and the theme is still the default
 * RibbonThemeModernLight, the theme is automatically switched to RibbonThemeModernDark.
 * Call this function with @c false before constructing the window to keep the default
 * theme regardless of the system color scheme.
 * @param on true to enable the automatic switching (default), false to disable it
 * @sa isEnableSystemDarkModeAutoSwitch()
 * \endif
 *
 * \if CHINESE
 * @brief 开启或关闭系统暗色模式触发的自动主题切换
 * @details SARibbonMainWindow 和 SARibbonWidget 在构造时会检测操作系统的颜色模式：
 * 当系统处于暗色模式且主题仍为默认的 RibbonThemeModernLight 时，会自动把主题切换为
 * RibbonThemeModernDark。若不希望此行为，可在构造窗口之前调用本函数并传入 @c false，
 * 此后无论系统处于何种颜色模式，默认主题都保持 RibbonThemeModernLight 不变。
 * @param on true 开启自动切换（默认），false 关闭自动切换
 * @sa isEnableSystemDarkModeAutoSwitch()
 * \endif
 */
void setEnableSystemDarkModeAutoSwitch(bool on)
{
    systemDarkModeAutoSwitchFlag() = on;
}

/**
 * \if ENGLISH
 * @brief Query whether automatic theme switching by system dark mode is enabled
 * @return true if the automatic switching is enabled (default), false otherwise
 * @sa setEnableSystemDarkModeAutoSwitch()
 * \endif
 *
 * \if CHINESE
 * @brief 查询系统暗色模式触发的自动主题切换是否处于开启状态
 * @return 开启返回true（默认），关闭返回false
 * @sa setEnableSystemDarkModeAutoSwitch()
 * \endif
 */
bool isEnableSystemDarkModeAutoSwitch()
{
    return systemDarkModeAutoSwitchFlag();
}

/**
 * \if ENGLISH
 * @brief Gallery grid cell size shared by both front ends
 * @details Body moved verbatim from SARibbonGalleryGroup::recalcGridSize
 *          (grid size part); the icon-size part stays in the widgets group
 *          because it depends on widget fontMetrics.
 * \endif
 *
 * \if CHINESE
 * @brief 画廊网格单元尺寸（双前端共用）
 * @details 函数体自 SARibbonGalleryGroup::recalcGridSize 纯 move（网格
 *          尺寸部分）；图标尺寸部分依赖 widgets 侧 fontMetrics，留在原处。
 * \endif
 */
QSize calcGalleryGridCellSize(int galleryHeight, int displayRow, int gridMinimumWidth, int gridMaximumWidth)
{
    // 首先通过DisplayRow计算GridSize
    int dr = displayRow;
    if (dr < 1) {
        dr = 1;
    } else if (dr > 3) {
        dr = 3;
    }
    int h = galleryHeight / dr;
    if (h <= 1) {
        h = galleryHeight;
    }
    int w = h;
    if (gridMinimumWidth > 0) {
        if (w < gridMinimumWidth) {
            w = gridMinimumWidth;
        }
    }
    if (gridMaximumWidth > 0) {
        if (w > gridMaximumWidth) {
            w = gridMaximumWidth;
        }
    }
    return QSize(w, h);
}

/**
 * \if ENGLISH
 * @brief Split a gallery grid cell into its icon box and caption band
 * @details Body moved from SARibbonGalleryGroup::recalcGridSize (icon-size
 *          part): the three style branches, the 4px hover-shift reserve and
 *          the too-short-cell fallbacks are unchanged.
 * \endif
 *
 * \if CHINESE
 * @brief 把一个画廊网格单元切分为图标盒与标题带
 * @details 函数体自 SARibbonGalleryGroup::recalcGridSize（图标尺寸部分）纯
 *          move：三个样式分支、4px 悬停位移预留与单元过矮时的回退均未改动。
 * \endif
 */
GalleryCellMetrics
calcGalleryCellMetrics(int cellWidth, int cellHeight, int lineSpacing, int spacing, GalleryCaptionStyle captionStyle)
{
    // 鼠标悬停时图标会有轻微位移，布局过满会超出显示范围，因此预留一点缩放余量
    const int shiftpix = 4;
    const int iconW    = cellWidth - 2 * spacing - shiftpix;
    GalleryCellMetrics m;
    switch (captionStyle) {
    case GalleryCaptionStyle::SingleLine: {
        m.captionHeight = lineSpacing;
        const int iconH = cellHeight - m.captionHeight - 2 * spacing - shiftpix;
        m.iconSize      = iconH > 0 ? QSize(iconW, iconH) : QSize(iconW, cellHeight - 2 * spacing - shiftpix);
        break;
    }
    case GalleryCaptionStyle::WordWrap: {
        m.captionHeight = lineSpacing * 2;
        const int iconH = cellHeight - m.captionHeight;
        m.iconSize      = iconH > 0 ? QSize(iconW, iconH - 2 * spacing - shiftpix)
                                    : QSize(iconW, cellHeight - 2 * spacing - shiftpix);
        break;
    }
    case GalleryCaptionStyle::None:
    default: {
        m.captionHeight = 0;
        m.iconSize      = QSize(iconW, cellHeight - 2 * spacing - shiftpix);
        break;
    }
    }
    return m;
}

namespace
{
/**
 * \if ENGLISH
 * @brief Total natural content height of all groups at one grid width
 * \endif
 *
 * \if CHINESE
 * @brief 指定网格宽度下所有组的自然内容总高度
 * \endif
 */
int galleryPopupContentHeight(const QList< GalleryPopupGroupMetrics >& groups, int gridWidth, int chromeHeight)
{
    int h = qMax(chromeHeight, 0);
    for (const GalleryPopupGroupMetrics& g : groups) {
        const int cellW = qMax(g.cellWidth, 1);
        const int cellH = qMax(g.cellHeight, 1);
        const int count = qMax(g.itemCount, 0);
        // 组的边框会吃掉横向像素，列数必须按组内 viewport 宽度计算，
        // 否则 2px 边框就足以让 5 列退化成 4 列、内容多出一整行
        const int viewW = qMax(gridWidth - qMax(g.viewportInset, 0), 1);
        const int cols  = qMax(viewW / cellW, 1);
        const int rows  = (count + cols - 1) / cols;
        h += qMax(g.titleHeight, 0) + rows * cellH;
    }
    return h;
}
}

GalleryPopupFit calcGalleryPopupFit(const QList< GalleryPopupGroupMetrics >& groups,
                                    int chromeWidth,
                                    int chromeHeight,
                                    int minWidth,
                                    int maxWidth,
                                    int heightBudget)
{
    GalleryPopupFit fit;
    const int lo = qMax(minWidth, 1);
    const int hi = qMax(maxWidth, lo);
    // 宽度越大列数越多、总高度单调不增，因此可在 [lo, hi] 上二分最小可容纳宽度
    auto contentHeightAt = [ &groups, chromeWidth, chromeHeight ](int popupWidth) {
        return galleryPopupContentHeight(groups, qMax(popupWidth - chromeWidth, 1), chromeHeight);
    };
    int chosen = hi;
    if (contentHeightAt(lo) <= heightBudget) {
        chosen = lo;
    } else if (contentHeightAt(hi) <= heightBudget) {
        int a = lo;
        int b = hi;
        while (a < b) {
            const int mid = a + (b - a) / 2;
            if (contentHeightAt(mid) <= heightBudget) {
                b = mid;
            } else {
                a = mid + 1;
            }
        }
        chosen = a;
    }
    fit.width  = chosen;
    fit.height = contentHeightAt(chosen);
    fit.fits   = fit.height <= heightBudget;
    return fit;
}

/**
 * \if ENGLISH
 * @brief The ten standard colors of the office-like color picker
 * @details 列表内容自 colorWidgets 模块原样搬移，顺序即色板的列顺序。
 * \endif
 *
 * \if CHINESE
 * @brief office 风格取色器的十个标准色
 * @details 列表内容自 colorWidgets 模块原样搬移，顺序即色板的列顺序。
 * \endif
 */
QList< QColor > getStandardColorList()
{
    static QList< QColor > s_standardColorList({ QColor(192, 0, 0),
                                                 QColor(255, 0, 0),
                                                 QColor(255, 192, 0),
                                                 QColor(255, 255, 0),
                                                 QColor(146, 208, 80),
                                                 QColor(0, 176, 80),
                                                 QColor(0, 176, 240),
                                                 QColor(0, 112, 192),
                                                 QColor(0, 32, 96),
                                                 QColor(112, 48, 160) });
    return s_standardColorList;
}

/**
 * \if ENGLISH
 * @brief Default shade factors of a color palette grid
 * \endif
 *
 * \if CHINESE
 * @brief 色板网格的默认深浅因子
 * \endif
 */
QList< int > defaultColorPaletteFactors()
{
    static const QList< int > s_factors { 180, 160, 140, 75, 50 };
    return s_factors;
}

/**
 * \if ENGLISH
 * @brief Derive the shade rows of a color palette from its base colors
 * @details 函数体自 SAColorPaletteGridWidget::PrivateData::makeColorPalette 纯
 *          move，仅把 sacolor_as_const 换成直接遍历（core 不依赖 colorWidgets
 *          的兼容宏），并补一次 reserve。因子在外层、颜色在内层的次序未改动，
 *          因为网格按行优先填充。
 * \endif
 *
 * \if CHINESE
 * @brief 由基准色推导出色板的深浅行
 * @details 函数体自 SAColorPaletteGridWidget::PrivateData::makeColorPalette 纯
 *          move，仅把 sacolor_as_const 换成直接遍历（core 不依赖 colorWidgets
 *          的兼容宏），并补一次 reserve。因子在外层、颜色在内层的次序未改动，
 *          因为网格按行优先填充。
 * \endif
 */
QList< QColor > colorPaletteShades(const QList< QColor >& base, const QList< int >& factors)
{
    QList< QColor > res;
    res.reserve(base.size() * factors.size());
    for (int f : factors) {
        for (const QColor& c : base) {
            res.append(c.lighter(f));
        }
    }
    return res;
}

/**
 * \if ENGLISH
 * @brief Height of the color band under an icon
 * @details 算式自 SARibbonColorToolButton::PrivateData::createIconPixmap 纯 move。
 * \endif
 *
 * \if CHINESE
 * @brief 图标下方色带的高度
 * @details 算式自 SARibbonColorToolButton::PrivateData::createIconPixmap 纯 move。
 * \endif
 */
int colorBandHeight(int iconSlotHeight)
{
    namespace Constants = ColorToolButtonConstants;
    if (iconSlotHeight <= 0) {
        return 0;
    }
    // 色带高度随图标槽等比缩放，保证大按钮和小按钮下都清晰可见；同时不超过槽高的一半
    int h = qMax(Constants::COLOR_BLOCK_MIN_HEIGHT, qRound(iconSlotHeight * Constants::COLOR_BLOCK_RATIO));
    return qMin(h, iconSlotHeight / 2);
}

/**
 * \if ENGLISH
 * @brief Split an icon slot into the icon box and the color band under it
 * @details 摆放算式自 SARibbonColorToolButton::PrivateData::createIconPixmap 纯
 *          move（只取几何，不涉及 pixmap 缓存与 dpr）。图标缩放进剩余区域那一
 *          步留在调用方：widgets 侧的缩放结果来自带 devicePixelRatio 的
 *          QPixmap，QML 侧来自已发布的 iconSide，两边输入口径不同但摆放规则必
 *          须一致，故只下沉摆放。与 widgets 原版有一处刻意的差异：原版在图标为
 *          空时提前返回空 pixmap、根本不算几何，该提前返回留在 widgets 侧，本
 *          函数把"没有图标"定义为色带占满整个槽宽（对齐 SAColorToolButton 的
 *          ToolButtonIconOnly 无图标语义），QML 前端由此不需要图标也能显示颜色。
 * \endif
 *
 * \if CHINESE
 * @brief 把图标槽切分为图标盒与其下方的色带
 * @details 摆放算式自 SARibbonColorToolButton::PrivateData::createIconPixmap 纯
 *          move（只取几何，不涉及 pixmap 缓存与 dpr）。图标缩放进剩余区域那一
 *          步留在调用方：widgets 侧的缩放结果来自带 devicePixelRatio 的
 *          QPixmap，QML 侧来自已发布的 iconSide，两边输入口径不同但摆放规则必
 *          须一致，故只下沉摆放。与 widgets 原版有一处刻意的差异：原版在图标为
 *          空时提前返回空 pixmap、根本不算几何，该提前返回留在 widgets 侧，本
 *          函数把"没有图标"定义为色带占满整个槽宽（对齐 SAColorToolButton 的
 *          ToolButtonIconOnly 无图标语义），QML 前端由此不需要图标也能显示颜色。
 * \endif
 */
ColorUnderIconMetrics calcColorUnderIconMetrics(const QSize& iconSlot, const QSize& fittedIconSize)
{
    ColorUnderIconMetrics m;
    const int slotW = iconSlot.width();
    const int slotH = iconSlot.height();
    if (slotW <= 0 || slotH <= 0) {
        return m;
    }
    const int colorHeight    = colorBandHeight(slotH);
    const int margin         = ColorToolButtonConstants::COLOR_BLOCK_MARGIN;
    const int iconAreaHeight = slotH - colorHeight - margin;
    if (colorHeight <= 0 || iconAreaHeight <= 0) {
        return m;
    }
    const int iconW = fittedIconSize.width();
    const int iconH = fittedIconSize.height();
    if (iconW > 0 && iconH > 0) {
        // 图标水平居中、底部与图标区域底边对齐
        m.iconRect = QRect((slotW - iconW) / 2, iconAreaHeight - iconH, iconW, iconH);
    }
    // 色带位于图标正下方，上边缘与图标下边缘间隔 margin 像素
    const int bandWidth = (iconW > 0) ? iconW : slotW;
    const int bandX     = (slotW - bandWidth) / 2;
    m.colorRect         = QRect(bandX, iconAreaHeight + margin, bandWidth, colorHeight);
    return m;
}

/**
 * \if ENGLISH
 * @brief Diagonal of the "no color" swatch
 * @details 算式自 SAColorToolButton::paintNoneColor 纯 move：红色斜线自
 *          (left + w/3, bottom) 到 (right - w/3, top)，外框黑线即整个矩形。
 * \endif
 *
 * \if CHINESE
 * @brief “无颜色”色块的对角斜线
 * @details 算式自 SAColorToolButton::paintNoneColor 纯 move：红色斜线自
 *          (left + w/3, bottom) 到 (right - w/3, top)，外框黑线即整个矩形。
 * \endif
 */
QLine noneColorSlashLine(const QRect& colorRect)
{
    const int ss = colorRect.width() / ColorToolButtonConstants::INVALID_COLOR_LINE_RATIO;
    return QLine(QPoint(colorRect.x() + ss, colorRect.bottom()), QPoint(colorRect.right() - ss, colorRect.top()));
}

/**
 * \if ENGLISH
 * @brief Cell size of one entry of a color grid
 * @details QGridLayout gives a cell the larger of its size hint (icon box plus
 *          twice the margin) and its minimum size hint (icon box plus the
 *          QToolButton surplus). Measured against SAColorGridWidget on every
 *          Qt style shipped here, the surplus is a constant 16x15 regardless of
 *          icon size, font or style.
 * \endif
 *
 * \if CHINESE
 * @brief 颜色网格中一个单元的尺寸
 * @details QGridLayout 分给单元的是 sizeHint（图标盒加两倍边距）与
 *          minimumSizeHint（图标盒加 QToolButton 的增量）中较大的那个。对本项目
 *          涉及的每一种 Qt 样式实测，该增量恒为 16x15，与图标尺寸、字体、样式
 *          均无关。
 * \endif
 */
QSize colorGridCellSize(const QSize& iconSize, int cellMargin)
{
    const int hintW = iconSize.width() + 2 * cellMargin;
    const int hintH = iconSize.height() + 2 * cellMargin;
    const int minW  = iconSize.width() + ColorToolButtonConstants::ICON_ONLY_MIN_HINT_EXTRA_WIDTH;
    const int minH  = iconSize.height() + ColorToolButtonConstants::ICON_ONLY_MIN_HINT_EXTRA_HEIGHT;
    return QSize(qMax(hintW, minW), qMax(hintH, minH));
}

}
