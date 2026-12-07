#ifndef SARIBBONENUMS_H
#define SARIBBONENUMS_H
#include <QMetaType>
#include <QFlags>
// 计划 02 S1：公共枚举与属性名常量下沉 core（原 src/widgets/SARibbonGlobal.h 与 SARibbonPanelItem.h 的内容，
// 值序与字符串值一字不改）。三个自由枚举维持全局命名空间（2.x 用户零改名）；
// core 新增类型名放 namespace SARibbon::Core（v2 §3.5）。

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
 * @details A family is one structural design language: its themes share a QSS
 *          template and differ only by palette and (where documented) header
 *          treatment. Family membership is never encoded in the theme value;
 *          resolve it with SARibbon::Core::SARibbonThemeData::themeFamily().
 * \endif
 *
 * \if CHINESE
 * @brief ribbon 主题系列
 * @details 一个系列是一种结构设计语言：系列内主题共用一份 QSS 模板，仅调色板与
 *          （有文档说明的）标题栏处理不同。系列归属不编码进主题数值，统一用
 *          SARibbon::Core::SARibbonThemeData::themeFamily() 解析。
 * \endif
 */
enum class SARibbonThemeFamily
{
    Modern = 0,     ///< Fluent-like flat chrome with an accent tab underline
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
 * @details Part of the structural identity of a theme family, not a palette color:
 *          Modern carries an underline, Tonal a pill, Engineering fills the tab,
 *          and the legacy families leave the indicator to their QSS.
 * \endif
 *
 * \if CHINESE
 * @brief 由 ribbon 标签栏绘制的选中标签指示器
 * @details 属于主题族的结构身份而非调色板颜色：Modern 使用下划线，Tonal 使用胶囊，
 *          Engineering 使用选中页签填充，经典主题族则交给各自的 QSS。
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
 * @brief Ribbon theme, grouped by family
 * @details Values are allocated in blocks of ten per family so a new variant can
 *          join a family without renumbering the others. Use
 *          SARibbon::Core::SARibbonThemeData to resolve the family, the display
 *          name and the themes of a family; do not derive the family from the
 *          numeric value.
 * @note The 3.0 theme reorganisation is a breaking change: the former
 *       RibbonThemeOffice2021* / RibbonThemeDark / RibbonThemeDark2 values were
 *       merged into the Modern family and the CAD / HMI / Blueprint /
 *       DraftingPaper values were renamed into the Engineering family.
 * @note Some QSS sizes cannot be read back in C++ (for example the ribbon tab
 *       margins that SARibbonContextCategory depends on), so a user-defined QSS
 *       theme must push those sizes into SARibbonTabBar manually.
 * \endif
 *
 * \if CHINESE
 * @brief ribbon 主题，按系列分组
 * @details 每个系列预留十个编号，新变体加入系列时无需重排其他值。系列、显示名和
 *          系列内主题列表统一由 SARibbon::Core::SARibbonThemeData 解析，禁止从数值
 *          反推系列。
 * @note 3.0 主题体系重组是破坏性改动：原 RibbonThemeOffice2021* /
 *       RibbonThemeDark / RibbonThemeDark2 已并入 Modern 系列，CAD / HMI /
 *       Blueprint / DraftingPaper 已改名为 Engineering 系列。
 * @note 有些 QSS 尺寸无法在 C++ 中读回（例如 SARibbonContextCategory 依赖的
 *       ribbon tab 边距），用户自定义 QSS 主题必须手动把这些尺寸写回 SARibbonTabBar。
 * \endif
 */
enum class SARibbonTheme
{
    // ---- Modern family: flat chrome + accent tab underline ----------------
    RibbonThemeModernLight = 0,     ///< Modern Light: neutral light header, blue accent
    RibbonThemeModernBlue,          ///< Modern Blue: brand-blue header, light content
    RibbonThemeModernGreen,         ///< Modern Green: green-tinted header, green accent
    RibbonThemeModernDark,          ///< Modern Dark: near-black header, cyan accent
    RibbonThemeModernMidnight,      ///< Modern Midnight: blue-grey dark chrome

    // ---- Engineering family: dense square industrial toolstrip -----------
    RibbonThemeEngineeringLight = 10,    ///< Engineering Light: white MATLAB-like toolstrip
    RibbonThemeEngineeringDark,          ///< Engineering Dark: graphite header, steel-blue accent
    RibbonThemeEngineeringSilver,        ///< Engineering Silver: silver-blue header, light workbench
    RibbonThemeEngineeringAmber,         ///< Engineering Amber: control-room dark with amber accent
    RibbonThemeEngineeringBlueprint,     ///< Engineering Blueprint: deep navy with cyan accent
    RibbonThemeEngineeringDrafting,      ///< Engineering Drafting: warm drafting-paper light

    // ---- High Contrast family: accessibility -----------------------------
    RibbonThemeHighContrastYellow = 20,  ///< High Contrast Yellow: black surface, yellow accent
    RibbonThemeHighContrastCyan,         ///< High Contrast Cyan: black surface, cyan accent
    RibbonThemeHighContrastWhite,        ///< High Contrast White: white surface, black ink

    // ---- Windows 7 family -------------------------------------------------
    RibbonThemeWindows7Aero = 30,        ///< Windows 7 Aero: glossy light chrome

    // ---- Office 2013 family ----------------------------------------------
    RibbonThemeOffice2013White = 40,     ///< Office 2013 White: flat white chrome

    // ---- Office 2016 family ----------------------------------------------
    RibbonThemeOffice2016Blue = 50,      ///< Office 2016 Blue: deep-blue header
    RibbonThemeOffice2016Green,          ///< Office 2016 Green: deep-green header
    RibbonThemeOffice2016Dark,           ///< Office 2016 Dark: dark chrome

    // ---- Classic family: glossy 2007-era ribbon ---------------------------
    RibbonThemeClassicBlue = 60,         ///< Classic Blue: glossy blue header and orb
    RibbonThemeClassicSilver,            ///< Classic Silver: glossy silver header

    // ---- Tonal family: elevated flat surfaces + pill indicator ------------
    RibbonThemeTonalLight = 70,          ///< Tonal Light: purple-tinted primary header
    RibbonThemeTonalDark,                ///< Tonal Dark: dark tonal surfaces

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

namespace SARibbon
{
namespace Core
{
// 提升自 SARibbonPanelItem::RowProportion（SARibbonPanelItem.h L36-42），保持 unscoped：
// SARibbonCustomizeWidget.cpp 依赖枚举到 int 的隐式转换；放命名空间避免 None/Large 泄漏到全局（X11 None 宏）。
// widgets 侧 SARibbonPanelItem 以类型别名 + static constexpr 成员保持 SARibbonPanelItem::Large 等拼写兼容（NOTES B21）。
enum SARibbonRowProportion
{
    None,   ///< Undefined proportion, at this time it will be judged based on expandingDirections
    Large,  ///< Large proportion, the height of a widget will fill the entire panel
    Medium, ///< Medium proportion, only works in ThreeRowMode
    Small   ///< Small proportion, occupies one row of SARibbonPanel
};

/**
 * \if ENGLISH
 * @brief Preset tag values of the customize registry (plan 04 WS-C1)
 * @details Lifted from SARibbonActionsManager::ActionTag so the QML registry
 *          (SARibbonQml) can share one set of tag values with the widgets
 *          manager. Keep unscoped: both front ends rely on the implicit
 *          conversion to int, and the values are the persistence format of
 *          customize records. The widgets enum keeps its spelling through a
 *          type alias plus static constexpr members (same pattern as
 *          SARibbonPanelItem::RowProportion, NOTES B21).
 * \endif
 *
 * \if CHINESE
 * @brief 定制注册表的预置标签值（计划 04 WS-C1）
 * @details 自 SARibbonActionsManager::ActionTag 提升，使 QML 注册表
 *          （SARibbonQml）与 widgets 管理器共用同一套标签值。保持 unscoped：
 *          两个前端都依赖到 int 的隐式转换，且这些值是定制记录的持久化格式。
 *          widgets 枚举通过类型别名 + static constexpr 成员保持原拼写
 *          （与 SARibbonPanelItem::RowProportion 同一手法，NOTES B21）。
 * \endif
 */
enum SARibbonActionTag
{
    UnknowActionTag                 = 0,     ///< Unknown tag
    CommonlyUsedActionTag           = 0x01,  ///< Preset tag - commonly used commands
    NotInFunctionalAreaActionTag    = 0x02,  ///< Preset tag - commands not in functional area
    AutoCategoryDistinguishBeginTag = 0x1000,  ///< Auto category distinguish begin tag
    AutoCategoryDistinguishEndTag   = 0x2000,  ///< Auto category distinguish end tag
    NotInRibbonCategoryTag          = 0x2001,  ///< Tag for actions not in ribbon category
    UserDefineActionTag             = 0x8000   ///< User defined tag, all custom tags should be greater than this
};
}  // namespace Core
}  // namespace SARibbon

#endif  // SARIBBONENUMS_H
