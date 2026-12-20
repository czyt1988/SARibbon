#ifndef SARIBBONKEYTIPLAYOUT_H
#define SARIBBONKEYTIPLAYOUT_H
#include <SARibbonCore/SARibbonCoreGlobal.h>
#include <SARibbonCore/SARibbonKeyTip.h>
#include <QRectF>
#include <QSizeF>
#include <QVector>

namespace SARibbon
{
namespace Core
{

/**
 * \if ENGLISH
 * @brief One layout input entry: target anchor, badge size and placement
 * @endif
 *
 * \if CHINESE
 * @brief 一条布局输入：目标锚点、徽标尺寸与放置方式
 * \endif
 */
struct SARibbonKeyTipLayoutEntry
{
    QRectF anchor;
    QSizeF badgeSize;
    SARibbonKeyTipPlacement placement { SARibbonKeyTipPlacement::BottomCenterInside };
};

/**
 * \if ENGLISH
 * @brief Pure badge geometry for the two supported Key Tip placements
 * @details Badges are horizontally centred inside their target and clamped to
 * the supplied window bounds. Both placements are direction-neutral, so no RTL
 * mirroring branch exists.
 * @endif
 *
 * \if CHINESE
 * @brief 首版两种 Key Tip 放置的纯徽标几何算法
 * @details 徽标在目标内水平居中，并 clamp 到给定窗口边界；两种放置都不含方向语义，
 * 因此没有 RTL 镜像分支。
 * \endif
 */
class SA_RIBBON_CORE_EXPORT SARibbonKeyTipLayout
{
public:
    // Inset between the badge and the target edge in logical pixels
    static qreal badgeInset();
    // Place one badge inside bounds without allowing it to cross the edge
    static QRectF place(const QRectF& anchor, const QSizeF& badgeSize, const QRectF& bounds, SARibbonKeyTipPlacement placement);
    // Place every entry in input order
    static QVector< QRectF > layout(const QVector< SARibbonKeyTipLayoutEntry >& entries, const QRectF& bounds);
};

}
}

#endif  // SARIBBONKEYTIPLAYOUT_H
