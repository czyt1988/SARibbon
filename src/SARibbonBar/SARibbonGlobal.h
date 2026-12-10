#ifndef SARIBBONGLOBAL_H
#define SARIBBONGLOBAL_H
#include <memory>
#include <QtGlobal>
#include <QObject>
#include "SARibbonBarVersionInfo.h"
class QWidget;

#ifndef SA_RIBBON_BAR_NO_EXPORT
#if defined(SA_RIBBON_BAR_MAKE_LIB)  // 定义此宏将构建library
#define SA_RIBBON_EXPORT Q_DECL_EXPORT
#else
#define SA_RIBBON_EXPORT Q_DECL_IMPORT
#endif
#endif
#ifndef SA_RIBBON_EXPORT
#define SA_RIBBON_EXPORT
#endif

/**
 * \if ENGLISH
 * @def SA_RIBBON_DECLARE_PRIVATE
 * @brief Similar to Q_DECLARE_PRIVATE, but uses an internal class instead of forward declaration
 * @code
 * //header
 * class A
 * {
 *  SA_RIBBON_DECLARE_PRIVATE(A)
 * };
 * @endcode
 * @code
 * // Expanded result:
 * class A{
 *  class PrivateData;
 *  friend class A::PrivateData;
 *  std::unique_ptr< PrivateData > d_ptr;
 * }
 * @endcode
 * @code
 * //cpp
 * class A::PrivateData{
 *  DA_DECLARE_PUBLIC(A)
 *  PrivateData(A* p):q_ptr(p){
 *  }
 * };
 *
 * A::A():d_ptr(new PrivateData(this)){
 * }
 * @endcode
 * \endif
 *
 * \if CHINESE
 * @def SA_RIBBON_DECLARE_PRIVATE
 * @brief 模仿Q_DECLARE_PRIVATE，但不用前置声明而是作为一个内部类
 * @code
 * //header
 * class A
 * {
 *  SA_RIBBON_DECLARE_PRIVATE(A)
 * };
 * @endcode
 * @code
 * // 其展开效果为：
 * class A{
 *  class PrivateData;
 *  friend class A::PrivateData;
 *  std::unique_ptr< PrivateData > d_ptr;
 * }
 * @endcode
 * @code
 * //cpp
 * class A::PrivateData{
 *  DA_DECLARE_PUBLIC(A)
 *  PrivateData(A* p):q_ptr(p){
 *  }
 * };
 *
 * A::A():d_ptr(new PrivateData(this)){
 * }
 * @endcode
 * \endif
 */
#ifndef SA_RIBBON_DECLARE_PRIVATE
#define SA_RIBBON_DECLARE_PRIVATE(classname)                                                                           \
    class PrivateData;                                                                                                 \
    friend class classname::PrivateData;                                                                               \
    std::unique_ptr< PrivateData > d_ptr;
#endif

/**
 * \if ENGLISH
 * @def SA_RIBBON_DECLARE_PUBLIC
 * @brief Similar to Q_DECLARE_PUBLIC
 * @details Used with SA_RIBBON_DECLARE_PRIVATE
 * \endif
 *
 * \if CHINESE
 * @def SA_RIBBON_DECLARE_PUBLIC
 * @brief 模仿Q_DECLARE_PUBLIC
 * @details 配套SA_RIBBON_DECLARE_PRIVATE使用
 * \endif
 */
#ifndef SA_RIBBON_DECLARE_PUBLIC
#define SA_RIBBON_DECLARE_PUBLIC(classname)                                                                            \
    friend class classname;                                                                                            \
    classname* q_ptr { nullptr };                                                                                      \
    PrivateData(const PrivateData&)            = delete;                                                               \
    PrivateData& operator=(const PrivateData&) = delete;
#endif

/**
 * \if ENGLISH
 * @def SA_RIBBON_IMPL_CONSTRUCT
 * @brief Used with SA_RIBBON_DECLARE_PRIVATE to construct PrivateData in constructor
 * \endif
 *
 * \if CHINESE
 * @def SA_RIBBON_IMPL_CONSTRUCT
 * @brief 配套SA_RIBBON_DECLARE_PRIVATE使用,在构造函数中构建PrivateData
 * \endif
 */
#ifndef SA_RIBBON_IMPL_CONSTRUCT
#define SA_RIBBON_IMPL_CONSTRUCT d_ptr(std::make_unique< PrivateData >(this))
#endif

/**
 * \if ENGLISH
 * @def SA_D
 * @brief Get impl pointer, similar to Q_D
 * \endif
 *
 * \if CHINESE
 * @def SA_D
 * @brief impl获取指针，参考Q_D
 * \endif
 */
#ifndef SA_D
#define SA_D(pointerName) PrivateData* pointerName = d_ptr.get()
#endif

/**
 * \if ENGLISH
 * @def SA_DC
 * @brief Get const impl pointer, similar to Q_DC
 * \endif
 *
 * \if CHINESE
 * @def SA_DC
 * @brief impl获取指针，参考Q_DC
 * \endif
 */
#ifndef SA_DC
#define SA_DC(pointerName) const PrivateData* pointerName = d_ptr.get()
#endif

/**
 * \if ENGLISH
 * @def SA_Q
 * @brief Get pointer in impl, similar to Q_Q
 * \endif
 *
 * \if CHINESE
 * @def SA_Q
 * @brief impl获取指针，参考Q_Q
 * \endif
 */
#ifndef SA_Q
#define SA_Q(pointerName) auto* pointerName = q_ptr
#endif

/**
 * \if ENGLISH
 * @def SA_QC
 * @brief Get const pointer in impl, similar to Q_QC
 * \endif
 *
 * \if CHINESE
 * @def SA_QC
 * @brief impl获取指针，参考Q_QC
 * \endif
 */
#ifndef SA_QC
#define SA_QC(pointerName) const auto* pointerName = q_ptr
#endif

/**
 * \if ENGLISH
 * @brief Define the alignment mode of Ribbon, supports left alignment, center alignment and right alignment
 * @note If your compiler reports: the qualified name of the member declaration is illegal, then check if the file line
 * break is LF, if so, change the file line break to CRLF \endif
 *
 * \if CHINESE
 * @brief 定义 Ribbon 的对其方式，支持左对齐、居中对其和右对齐
 * @note 如果你编译器提示：成员声明的限定名称非法，那么留意一下文件换行是否为 LF，如果是把文件换行改为 CRLF
 * \endif
 */
enum class SARibbonAlignment
{
    AlignLeft,    ///< Left alignment, tab bar left aligned, category also left aligned
    AlignCenter,  ///< Center alignment, tab bar center aligned, category also center aligned
    AlignRight    ///< Right alignment, tab bar right aligned, category also right aligned
};
Q_DECLARE_METATYPE(SARibbonAlignment)

/**
 * \if ENGLISH
 * @brief Ribbon theme family
 * @details A family is one structural design language: its themes share a QSS template and differ
 *          only by palette (and, where documented, header treatment). Family membership is never
 *          encoded in the theme value; resolve it with SA::SARibbonThemeData::themeFamily().
 * @note The family enum is additive: 2.x keeps its historical themes and gains the 3.0 families,
 *       so a family can contain both a historical variant and its 3.0 successors.
 * \endif
 *
 * \if CHINESE
 * @brief ribbon主题系列
 * @details 一个系列是一种结构设计语言：同系列主题共用一份 QSS 模板，仅调色板不同（部分系列
 *         还有标题栏处理差异）。系列归属不编码进主题数值，统一用
 *          SA::SARibbonThemeData::themeFamily() 解析。
 * @note 该枚举是增量式的：2.x 保留历史主题并新增 3.0 系列，因此同一系列里可能同时存在
 *       历史变体与 3.0 后继变体。
 * \endif
 */
enum class SARibbonThemeFamily
{
    Modern = 0,     ///< Fluent-like flat chrome with an accent tab indicator
    Engineering,    ///< Dense square industrial toolstrip
    HighContrast,   ///< Accessibility-first black/yellow or black/cyan palettes
    Windows7,       ///< Aero-era glossy ribbon
    Office2013,     ///< Metro-era flat Office ribbon
    Office2016,     ///< Colored-header Office ribbon
    Classic,        ///< Glossy classic ribbon (2007-era orb and gradient tabs)
    Tonal           ///< Tonal elevated surfaces with a pill tab indicator
};
Q_DECLARE_METATYPE(SARibbonThemeFamily)

/**
 * \if ENGLISH
 * @brief Selected-tab indicator painted by the ribbon tab bar
 * @details Part of the structural identity of a theme family, not a palette color: Modern carries
 *          an underline, Tonal a pill, Engineering fills the tab, and the legacy families leave the
 *          indicator to their QSS.
 * \endif
 *
 * \if CHINESE
 * @brief ribbon 标签栏绘制的选中标签指示器
 * @details 属于主题系列的结构特征而非调色板颜色：Modern 使用下划线，Tonal 使用胶囊，
 *          Engineering 由 QSS 填充选中标签，经典系列交给主题 QSS。
 * \endif
 */
enum class SARibbonTabIndicator
{
    None = 0,   ///< No indicator; the theme QSS draws the selected tab
    Underline,  ///< Short rounded rule at the tab bottom
    Pill        ///< Centered rounded pill at the tab bottom
};
Q_DECLARE_METATYPE(SARibbonTabIndicator)

/**
 * \if ENGLISH
 * @brief Ribbon theme
 * @note Some QSS sizes cannot be obtained in C++ code, so for user-defined QSS themes, some sizes need to be set manually
 * @note For example, ribbon tab margin information cannot be obtained from QTabBar, which affects the drawing of SARibbonContextCategory
 * @note Therefore, after setting QSS, you need to reset the margin information into SARibbonTabBar
 * @note Values 0-9 are the historical 2.x themes and must keep their values for source and binary
 *       compatibility. The families added from 3.0 are allocated in blocks of ten above them, so a
 *       new variant can join a family without renumbering the others.
 * \endif
 *
 * \if CHINESE
 * @brief ribbon主题
 * @note 由于有些qss的尺寸，在C++代码中无法获取到，因此针对用户自定义的qss主题，有些尺寸是需要手动设置进去的
 * @note 例如ribbon tab的margin信息，在QTabBar是无法获取到，而这个影响了SARibbonContextCategory的绘制，
 * @note 因此，在设置qss后需要针对margin信息重新设置进SARibbonTabBar中
 * @note 0-9 是 2.x 的历史主题，必须保持数值不变以保证源码与二进制兼容；3.0 新增系列从它们之上
 *       以十个为一组分配，新变体加入系列时无需重排其他值。
 * \endif
 */
enum class SARibbonTheme
{
    // ---- Historical 2.x themes (values are part of the 2.x API contract) ----
    RibbonThemeWindows7 = 0,     ///< Windows 7 theme
    RibbonThemeOffice2013,       ///< Office 2013 theme
    RibbonThemeOffice2016Blue,   ///< Office 2016 - Blue theme
    RibbonThemeOffice2016Green,  ///< Office 2016 - Green theme
    RibbonThemeOffice2016Dark,   ///< Office 2016 - Dark theme
    RibbonThemeOffice2021Blue,   ///< Office 2021 - Blue theme
    RibbonThemeOffice2021Green,  ///< Office 2021 - Green theme
    RibbonThemeOffice2021Dark,   ///< Office 2021 - Dark theme
    RibbonThemeDark,             ///< Dark theme
    RibbonThemeDark2,            ///< Dark theme 2

    // ---- Modern family: flat chrome + accent tab underline ---------------
    RibbonThemeModernLight = 100,   ///< Modern Light: neutral light header, blue accent
    RibbonThemeModernBlue,          ///< Modern Blue: brand-blue header, light content
    RibbonThemeModernGreen,         ///< Modern Green: green-tinted header, green accent
    RibbonThemeModernDark,          ///< Modern Dark: near-black header, cyan accent
    RibbonThemeModernMidnight,      ///< Modern Midnight: blue-grey dark chrome

    // ---- Engineering family: dense square industrial toolstrip -----------
    RibbonThemeEngineeringLight = 200,   ///< Engineering Light: white MATLAB-like toolstrip
    RibbonThemeEngineeringDark,          ///< Engineering Dark: graphite header, steel-blue accent
    RibbonThemeEngineeringSilver,        ///< Engineering Silver: silver-blue header, light workbench
    RibbonThemeEngineeringAmber,         ///< Engineering Amber: control-room dark with amber accent
    RibbonThemeEngineeringBlueprint,     ///< Engineering Blueprint: deep navy with cyan accent
    RibbonThemeEngineeringDrafting,      ///< Engineering Drafting: warm drafting-paper light

    // ---- High Contrast family: accessibility -----------------------------
    RibbonThemeHighContrastYellow = 300,  ///< High Contrast Yellow: black surface, yellow accent
    RibbonThemeHighContrastCyan,          ///< High Contrast Cyan: black surface, cyan accent
    RibbonThemeHighContrastWhite,         ///< High Contrast White: white surface, black ink

    // ---- Classic family: glossy 2007-era ribbon --------------------------
    RibbonThemeClassicBlue = 400,    ///< Classic Blue: glossy blue header and orb
    RibbonThemeClassicSilver,        ///< Classic Silver: glossy silver header

    // ---- Tonal family: elevated flat surfaces + pill indicator -----------
    RibbonThemeTonalLight = 500,     ///< Tonal Light: purple-tinted primary header
    RibbonThemeTonalDark,            ///< Tonal Dark: dark tonal surfaces

    // ---- Windows 7 / Office 2013 additions -------------------------------
    // These two families already exist at values 0 and 1, so their 3.0
    // additions get their own blocks above the historical range.
    RibbonThemeWindows7Aero = 600,   ///< Windows 7 Aero: glossy light chrome
    RibbonThemeOffice2013White = 700,  ///< Office 2013 White: flat white chrome

    RibbonThemeUserDefine = 1000
};
Q_DECLARE_METATYPE(SARibbonTheme)

/**
 * \if ENGLISH
 * @brief RibbonMainWindow style
 * \endif
 *
 * \if CHINESE
 * @brief RibbonMainWindow的样式
 * \endif
 */
enum class SARibbonMainWindowStyleFlag : int
{
    UseRibbonFrame   = 1,  ///< Use ribbon frame, which is more compact
    UseNativeFrame   = 2,  ///< Use operating system frame
    UseRibbonMenuBar = 4,  ///< Use ribbon menu bar
    UseNativeMenuBar = 8   ///< Use native menu bar
};
Q_DECLARE_FLAGS(SARibbonMainWindowStyles, SARibbonMainWindowStyleFlag)
Q_DECLARE_OPERATORS_FOR_FLAGS(SARibbonMainWindowStyles)

/**
 * \if ENGLISH
 * @def SA_RIBBON_BAR_PROP_CAN_CUSTOMIZE
 * @brief Property used to mark if customization is allowed, dynamically set to @ref SARibbonCategory and @ref SARibbonPanel
 * @details Value is bool, when true, the layout of SARibbonCategory and SARibbonPanel can be changed through @ref SARibbonCustomizeWidget
 * @details By default, this property does not exist, only when this property exists and is true will it be displayed as configurable in SARibbonCustomizeWidget
 * \endif
 *
 * \if CHINESE
 * @def SA_RIBBON_BAR_PROP_CAN_CUSTOMIZE
 * @brief 属性，用于标记是否可以进行自定义，用于动态设置到@ref SARibbonCategory 和@ref SARibbonPanel
 * @details 值为bool，在为true时，可以通过@ref SARibbonCustomizeWidget 改变这个SARibbonCategory和SARibbonPanel的布局，
 * @details 默认不会有此属性，仅在有此属性且为true时才会在SARibbonCustomizeWidget中能显示为可设置
 * \endif
 */
#ifndef SA_RIBBON_BAR_PROP_CAN_CUSTOMIZE
#define SA_RIBBON_BAR_PROP_CAN_CUSTOMIZE "_sa_isCanCustomize"
#endif

#if (__cplusplus >= 201703L) || (defined(_MSVC_LANG) && _MSVC_LANG >= 201703L)
#ifndef sa_as_const
#define sa_as_const std::as_const
#endif
#else
// C++14 及以下版本使用 Qt 的 qwt_as_const
#ifndef sa_as_const
#define sa_as_const qAsConst
#endif
#endif

#endif  // SARIBBONGLOBAL_H
