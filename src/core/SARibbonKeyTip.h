#ifndef SARIBBONKEYTIP_H
#define SARIBBONKEYTIP_H
#include <SARibbonCore/SARibbonCoreGlobal.h>
#include <QRectF>
#include <QSizeF>
#include <QString>
#include <QVector>

namespace SARibbon
{
namespace Core
{

/**
 * \if ENGLISH
 * @brief Placement of a Key Tip badge relative to its target
 * @endif
 *
 * \if CHINESE
 * @brief Key Tip 徽标相对目标的放置方式
 * \endif
 */
enum class SARibbonKeyTipPlacement
{
    BottomCenterInside,  ///< Horizontally centred, inside the bottom edge
    TopCenterInside      ///< Horizontally centred, inside the top edge
};

/**
 * \if ENGLISH
 * @brief Pure data for one Key Tip candidate or resolved item
 * @details Core never stores target pointers or invokes callbacks. The front ends
 * own the id-to-target lookup and UI feedback.
 * @endif
 *
 * \if CHINESE
 * @brief 一个 Key Tip 候选或已解析条目的纯数据
 * @details Core 不保存目标指针，也不执行回调；id 到目标对象的回查与界面反馈由两个前端负责。
 * \endif
 */
struct SARibbonKeyTipItem
{
    QString id;                 ///< Front-end allocated identifier used to look up the target
    QString keyTip;             ///< Normalised label after resolve() (may be empty on rejection)
    QRectF anchor;              ///< Target rectangle in window coordinates
    bool enabled { true };      ///< Disabled visible targets stay listed with a muted badge
    bool opensScope { false };  ///< True for entries that open a child scope
    SARibbonKeyTipPlacement placement { SARibbonKeyTipPlacement::BottomCenterInside };
    bool autoNumbered { false };  ///< Ask the resolver for the next free QAT digit (1-9)
};

/**
 * \if ENGLISH
 * @brief Reason a Key Tip candidate was rejected by resolve()
 * @endif
 *
 * \if CHINESE
 * @brief resolve() 拒绝一个 Key Tip 候选的原因
 * \endif
 */
enum class SARibbonKeyTipRejectReason
{
    InvalidLabel,        ///< Empty, too long or containing non-ASCII/non-alphanumeric text
    DuplicateLabel,      ///< Another accepted explicit entry already owns the label
    PrefixConflict,      ///< The label and an accepted explicit label are prefixes of each other
    AutoNumberExhausted  ///< No free digit remains in 1-9 for an auto-numbered entry
};

/**
 * \if ENGLISH
 * @brief One rejected candidate returned for front-end warning reporting
 * @endif
 *
 * \if CHINESE
 * @brief 一个被拒绝的候选，供前端集中告警
 * \endif
 */
struct SARibbonKeyTipRejection
{
    QString id;
    QString keyTip;  ///< Original raw label text
    SARibbonKeyTipRejectReason reason { SARibbonKeyTipRejectReason::InvalidLabel };
};

/**
 * \if ENGLISH
 * @brief Result of resolving one scope's candidates
 * @endif
 *
 * \if CHINESE
 * @brief 解析一个作用域候选集合的结果
 * \endif
 */
struct SARibbonKeyTipResolveResult
{
    QVector< SARibbonKeyTipItem > items;  ///< Accepted items in candidate input order
    QVector< SARibbonKeyTipRejection > rejected;
};

/**
 * \if ENGLISH
 * @brief Key Tip label normalisation and same-scope conflict resolution
 * @details Explicit labels are accepted in input order and must stay prefix-free.
 * Auto-numbered entries (the quick access bar) receive the smallest free digit
 * in 1-9 after every explicit label has been accepted. The algorithm is pure
 * and shared by the widgets and QML front ends.
 * @endif
 *
 * \if CHINESE
 * @brief Key Tip 标签规范化与同作用域冲突消解
 * @details 显式标签按输入顺序先到先得，并要求作用域内前缀无歧义；
 * 可自动编号的条目（快速访问栏）在全部显式标签接受后，从 1-9 取最小可用数字。
 * 算法为纯函数，由 widgets 与 QML 两个前端共用。
 * \endif
 */
class SA_RIBBON_CORE_EXPORT SARibbonKeyTip
{
public:
    // Normalise a label; empty means clear. Returns false for invalid text.
    static bool normalize(const QString& input, QString* normalized = nullptr);
    // Resolve one scope's candidates into accepted items and rejections
    static SARibbonKeyTipResolveResult resolve(const QVector< SARibbonKeyTipItem >& candidates);
    // English warning text for a rejection reason
    static QString rejectReasonText(SARibbonKeyTipRejectReason reason);
};

}
}

#endif  // SARIBBONKEYTIP_H
