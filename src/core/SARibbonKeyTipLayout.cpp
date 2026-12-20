#include <SARibbonCore/SARibbonKeyTipLayout.h>
#include <QtGlobal>

namespace SARibbon
{
namespace Core
{

/**
 * \if ENGLISH
 * @brief Return the shared inset between a badge and its target edge
 * \endif
 *
 * \if CHINESE
 * @brief 返回徽标与目标边之间的共用内缩量
 * \endif
 */
qreal SARibbonKeyTipLayout::badgeInset()
{
    return 2.0;
}

/**
 * \if ENGLISH
 * @brief Place one badge horizontally centred and clamped to window bounds
 * @details A badge larger than the available bounds is shrunk to the bounds so
 * the returned rectangle can never cross an edge. Anchors smaller than the
 * badge still clamp against the window rather than the anchor.
 * \endif
 *
 * \if CHINESE
 * @brief 将一个水平居中的徽标 clamp 到窗口边界内
 * @details 徽标大于可用边界时收缩到边界尺寸，保证返回矩形不越界；
 * 锚点小于徽标时仍相对窗口而非锚点 clamp。
 * \endif
 */
QRectF SARibbonKeyTipLayout::place(const QRectF& anchor,
                                   const QSizeF& badgeSize,
                                   const QRectF& bounds,
                                   SARibbonKeyTipPlacement placement)
{
    const QRectF safeBounds = bounds.normalized();
    const QRectF safeAnchor = anchor.normalized();
    if (safeBounds.width() <= 0.0 || safeBounds.height() <= 0.0) {
        return QRectF(safeBounds.topLeft(), QSizeF(0.0, 0.0));
    }
    qreal width  = qMin(qMax< qreal >(0.0, badgeSize.width()), safeBounds.width());
    qreal height = qMin(qMax< qreal >(0.0, badgeSize.height()), safeBounds.height());
    qreal x      = safeAnchor.center().x() - width / 2.0;
    qreal y      = placement == SARibbonKeyTipPlacement::TopCenterInside ? safeAnchor.top() + badgeInset()
                                                                         : safeAnchor.bottom() - badgeInset() - height;
    x            = qBound(safeBounds.left(), x, safeBounds.right() - width);
    y            = qBound(safeBounds.top(), y, safeBounds.bottom() - height);
    return QRectF(QPointF(x, y), QSizeF(width, height));
}

/**
 * \if ENGLISH
 * @brief Lay out all entries in input order
 * \endif
 *
 * \if CHINESE
 * @brief 按输入顺序布局全部条目
 * \endif
 */
QVector< QRectF > SARibbonKeyTipLayout::layout(const QVector< SARibbonKeyTipLayoutEntry >& entries, const QRectF& bounds)
{
    QVector< QRectF > rects;
    rects.reserve(entries.size());
    for (const SARibbonKeyTipLayoutEntry& entry : entries) {
        rects.append(place(entry.anchor, entry.badgeSize, bounds, entry.placement));
    }
    return rects;
}

}
}
