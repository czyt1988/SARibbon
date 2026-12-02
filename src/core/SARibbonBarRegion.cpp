#include <SARibbonCore/SARibbonBarRegion.h>

namespace SARibbon
{
namespace Core
{

namespace
{

struct ItemGeometry
{
    QVector< QRect > leadingRects;
    QVector< QRect > trailingRects;
    QRect tabBarRect;
    QRect middleRect;  ///< Free band between the leading and trailing groups
};

int entryHeight(const SARibbonBarRegionLayoutEngine::Item& item, int rowHeight, int spanHeight, int inset)
{
    const int total = (item.rowSpan >= 2) ? spanHeight : rowHeight;
    return qMax(total - 2 * inset, 0);
}

QVector< int > entryHeights(const QVector< SARibbonBarRegionLayoutEngine::Item >& items,
                            int rowHeight,
                            int spanHeight,
                            int inset)
{
    QVector< int > heights;
    heights.reserve(items.size());
    for (const SARibbonBarRegionLayoutEngine::Item& item : items) {
        heights.append(entryHeight(item, rowHeight, spanHeight, inset));
    }
    return heights;
}

QVector< int > entryTops(const QVector< SARibbonBarRegionLayoutEngine::Item >& items,
                         int rowTop,
                         int spanTop,
                         int inset)
{
    QVector< int > tops;
    tops.reserve(items.size());
    for (const SARibbonBarRegionLayoutEngine::Item& item : items) {
        tops.append(item.rowSpan >= 2 ? spanTop : rowTop + inset);
    }
    return tops;
}

/// Lay a leading list from the leading edge, never crossing `limitRight`
QVector< QRect > placeLeading(const QVector< SARibbonBarRegionLayoutEngine::Item >& items,
                              const QVector< int >& heights,
                              const QVector< int >& tops,
                              int left,
                              int limitRight,
                              int spacing)
{
    QVector< QRect > rects;
    rects.reserve(items.size());
    int cursor = left;
    for (int i = 0; i < items.size(); ++i) {
        int w           = qMax(items.at(i).size.width(), 0);
        const int avail = qMax(0, limitRight - cursor);
        if (w > avail) {
            w = avail;
        }
        rects.append(QRect(cursor, tops.value(i), w, heights.value(i)));
        cursor += w;
        if (i + 1 < items.size()) {
            cursor += spacing;
        }
    }
    return rects;
}

/// Lay a trailing list from its trailing edge backwards; the last entry stays flush
QVector< QRect > placeTrailing(const QVector< SARibbonBarRegionLayoutEngine::Item >& items,
                               const QVector< int >& heights,
                               const QVector< int >& tops,
                               int left,
                               int rightExclusive,
                               int spacing)
{
    QVector< QRect > rects;
    rects.resize(items.size());
    int cursor = rightExclusive;
    for (int i = items.size() - 1; i >= 0; --i) {
        int w           = qMax(items.at(i).size.width(), 0);
        const int avail = qMax(0, cursor - left);
        if (w > avail) {
            w = avail;
        }
        cursor -= w;
        rects[ i ] = QRect(cursor, tops.value(i), w, heights.value(i));
        if (i > 0) {
            cursor -= spacing;
        }
    }
    return rects;
}

ItemGeometry layoutRow(const QVector< SARibbonBarRegionLayoutEngine::Item >& leading,
                       const QVector< SARibbonBarRegionLayoutEngine::Item >& trailing,
                       const QRect& rowRect,
                       int rowHeight,
                       int spanHeight,
                       int spanTop,
                       int spacing,
                       int inset,
                       bool tabBarVisible,
                       int tabBarMinimumWidth,
                       SARibbonBarTabBarScalePolicy tabBarScale,
                       Qt::Alignment tabBarAlignment,
                       int tabBarHeight)
{
    ItemGeometry result;
    const QVector< int > leadingHeights  = entryHeights(leading, rowHeight, spanHeight, inset);
    const QVector< int > trailingHeights = entryHeights(trailing, rowHeight, spanHeight, inset);
    const QVector< int > leadingTops     = entryTops(leading, rowRect.top(), spanTop, inset);
    const QVector< int > trailingTops    = entryTops(trailing, rowRect.top(), spanTop, inset);

    result.trailingRects = placeTrailing(trailing, trailingHeights, trailingTops, rowRect.left(), rowRect.right() + 1, spacing);

    // The trailing group owns the far end; the leading group may only use what is left.
    int leadingLimit = rowRect.right() + 1;
    if (!result.trailingRects.isEmpty()) {
        leadingLimit = result.trailingRects.first().left() - spacing;
    }
    result.leadingRects = placeLeading(leading, leadingHeights, leadingTops, rowRect.left(), leadingLimit, spacing);

    int leadingEnd = rowRect.left();
    if (!result.leadingRects.isEmpty()) {
        leadingEnd = result.leadingRects.last().right() + 1;
    }
    int trailingStart = rowRect.right() + 1;
    if (!result.trailingRects.isEmpty()) {
        trailingStart = result.trailingRects.first().left();
    }

    int tabLeft = leadingEnd;
    if (!result.leadingRects.isEmpty()) {
        tabLeft += spacing;
    }
    int tabRight = trailingStart;
    if (!result.trailingRects.isEmpty()) {
        tabRight -= spacing;
    }
    if (tabRight < tabLeft) {
        tabRight = tabLeft;
    }
    result.middleRect = QRect(tabLeft, rowRect.top(), tabRight - tabLeft, rowHeight);

    if (tabBarVisible) {
        int tabWidth = tabRight - tabLeft;
        if (tabBarScale == SARibbonBarTabBarScalePolicy::FitContent) {
            tabWidth = qMin(tabWidth, qMax(tabBarMinimumWidth, 0));
        }
        tabWidth        = qMax(tabWidth, 0);
        int tabX        = tabLeft;
        const int extra = (tabRight - tabLeft) - tabWidth;
        if (extra > 0) {
            if (tabBarAlignment & Qt::AlignRight) {
                tabX = tabRight - tabWidth;
            } else if (tabBarAlignment & Qt::AlignHCenter) {
                tabX = tabLeft + extra / 2;
            }
        }
        result.tabBarRect = QRect(tabX, rowRect.top() + (rowHeight - tabBarHeight) / 2, tabWidth, tabBarHeight);
    }
    return result;
}

/// Mirror a rectangle horizontally inside `row` (right-to-left layouts)
QRect mirrorRect(const QRect& rect, const QRect& row)
{
    if (rect.isNull()) {
        return rect;
    }
    QRect mirrored = rect;
    mirrored.moveLeft(row.left() + row.right() - rect.right());
    return mirrored;
}

void mirrorRects(QVector< QRect >& rects, const QRect& row)
{
    for (QRect& rect : rects) {
        rect = mirrorRect(rect, row);
    }
}

}  // namespace

SARibbonBarRegionLayoutEngine::Output SARibbonBarRegionLayoutEngine::solve(const Input& input)
{
    Output output;
    const int width = qMax(input.barRect.width() - input.border.left() - input.border.right(), 0);
    const QRect contentRect(input.barRect.left() + input.border.left(),
                            input.barRect.top() + input.border.top(),
                            width,
                            qMax(input.barRect.height() - input.border.top() - input.border.bottom(), 0));
    const bool merged = input.tabsOnTitleRow;
    const bool rtl    = input.rightToLeft;
    const int spacing = qMax(input.spacing, 0);
    const int inset   = qMax(input.verticalInset, 0);
    const int titleH  = qMax(input.titleRowHeight, 0);
    const int tabH    = qMax(input.tabRowHeight, 0);
    const int spanH   = titleH + tabH;

    const QRect titleRow(contentRect.left(), contentRect.top(), contentRect.width(), titleH);
    const QRect tabRow(contentRect.left(), contentRect.top() + titleH, contentRect.width(), tabH);

    if (merged) {
        // One shared row: [title leading][tab leading][tab bar][tab trailing][title trailing]
        QVector< Item > leading = input.items[ int(SARibbonBarRegion::TitleRowLeading) ];
        leading += input.items[ int(SARibbonBarRegion::TabRowLeading) ];
        QVector< Item > trailing = input.items[ int(SARibbonBarRegion::TabRowTrailing) ];
        trailing += input.items[ int(SARibbonBarRegion::TitleRowTrailing) ];

        const int tabBarHeight = qMin(tabH, qMax(titleH - 2 * inset, 0));
        ItemGeometry row       = layoutRow(leading,
                                           trailing,
                                           titleRow,
                                           titleH,
                                           titleH,
                                           titleRow.top() + inset,
                                           spacing,
                                           inset,
                                           input.tabBarVisible,
                                           input.tabBarMinimumWidth,
                                           input.tabBarScale,
                                           input.tabBarAlignment,
                                           tabBarHeight);
        // The window title uses the space between the tab bar and the trailing
        // group. Compute it in LTR coordinates first, then mirror it once — using
        // already-mirrored rects would produce an empty band in RTL.
        QRect titleRect;
        const QRect middle = row.middleRect;
        if (middle.isEmpty()) {
            titleRect = QRect();
        } else if (!input.tabBarVisible || row.tabBarRect.isNull()) {
            titleRect = middle;
        } else {
            const int left  = row.tabBarRect.right() + 1;
            const int right = middle.right() + 1;
            if (right > left) {
                titleRect = QRect(left, titleRow.top(), right - left, titleRow.height());
            }
        }

        if (rtl) {
            mirrorRects(row.leadingRects, titleRow);
            mirrorRects(row.trailingRects, titleRow);
            row.tabBarRect = mirrorRect(row.tabBarRect, titleRow);
            row.middleRect = mirrorRect(row.middleRect, titleRow);
        }
        auto assign = [&](int region, const QVector< QRect >& rects, int offset) {
            QVector< QRect >& dst = output.itemRects[ region ];
            const int count       = input.items[ region ].size();
            dst.reserve(count);
            for (int i = 0; i < count; ++i) {
                dst.append(rects.value(offset + i));
            }
        };
        assign(int(SARibbonBarRegion::TitleRowLeading), row.leadingRects, 0);
        assign(int(SARibbonBarRegion::TabRowLeading),
               row.leadingRects,
               input.items[ int(SARibbonBarRegion::TitleRowLeading) ].size());
        assign(int(SARibbonBarRegion::TabRowTrailing), row.trailingRects, 0);
        assign(int(SARibbonBarRegion::TitleRowTrailing),
               row.trailingRects,
               input.items[ int(SARibbonBarRegion::TabRowTrailing) ].size());

        output.tabBarRect     = row.tabBarRect;
        output.titleTextRect  = rtl ? mirrorRect(titleRect, titleRow) : titleRect;
    } else {
        // Loose style: the title row and the tab row are independent.
        ItemGeometry titleRowResult = layoutRow(input.items[ int(SARibbonBarRegion::TitleRowLeading) ],
                                                input.items[ int(SARibbonBarRegion::TitleRowTrailing) ],
                                                titleRow,
                                                titleH,
                                                spanH,
                                                titleRow.top() + inset,
                                                spacing,
                                                inset,
                                                false,
                                                input.tabBarMinimumWidth,
                                                input.tabBarScale,
                                                input.tabBarAlignment,
                                                tabH);
        if (rtl) {
            mirrorRects(titleRowResult.leadingRects, titleRow);
            mirrorRects(titleRowResult.trailingRects, titleRow);
            titleRowResult.middleRect = mirrorRect(titleRowResult.middleRect, titleRow);
        }
        output.itemRects[ int(SARibbonBarRegion::TitleRowLeading) ]  = titleRowResult.leadingRects;
        output.itemRects[ int(SARibbonBarRegion::TitleRowTrailing) ] = titleRowResult.trailingRects;
        output.titleTextRect = titleRowResult.middleRect;
        if (!output.titleTextRect.isEmpty()) {
            output.titleTextRect.setTop(titleRow.top());
            output.titleTextRect.setHeight(titleRow.height());
        }

        ItemGeometry tabRowResult = layoutRow(input.items[ int(SARibbonBarRegion::TabRowLeading) ],
                                              input.items[ int(SARibbonBarRegion::TabRowTrailing) ],
                                              tabRow,
                                              tabH,
                                              spanH,
                                              tabRow.top() - titleH + inset,
                                              spacing,
                                              inset,
                                              input.tabBarVisible,
                                              input.tabBarMinimumWidth,
                                              input.tabBarScale,
                                              input.tabBarAlignment,
                                              tabH);
        if (rtl) {
            mirrorRects(tabRowResult.leadingRects, tabRow);
            mirrorRects(tabRowResult.trailingRects, tabRow);
            tabRowResult.tabBarRect = mirrorRect(tabRowResult.tabBarRect, tabRow);
        }
        output.itemRects[ int(SARibbonBarRegion::TabRowLeading) ]  = tabRowResult.leadingRects;
        output.itemRects[ int(SARibbonBarRegion::TabRowTrailing) ] = tabRowResult.trailingRects;
        output.tabBarRect = tabRowResult.tabBarRect;
    }

    // Minimum width: every entry is accounted for, but only entries that share a
    // row constrain the width together. The loose style has two independent rows,
    // so its minimum is max(title row, tab row) instead of the sum of both rows;
    // the compact style merges everything into one row (plan 08 rule 6, defect D).
    auto rowMinimum = [&](int regionA, int regionB, bool includeTabBar) {
        int total = 0;
        int count = 0;
        auto addRegion = [&](int region) {
            for (const Item& item : input.items[ region ]) {
                total += qMax(item.size.width(), 0);
                ++count;
            }
        };
        addRegion(regionA);
        if (regionB >= 0) {
            addRegion(regionB);
        }
        if (includeTabBar && input.tabBarVisible) {
            total += qMax(input.tabBarMinimumWidth, 0);
            ++count;
        }
        if (count > 1) {
            total += spacing * (count - 1);
        }
        return total;
    };

    int minimumWidth = input.border.left() + input.border.right();
    if (merged) {
        // Leading order and trailing order are adjacent inside the one shared row.
        int total = 0;
        int count = 0;
        for (int region = 0; region < 4; ++region) {
            for (const Item& item : input.items[ region ]) {
                total += qMax(item.size.width(), 0);
                ++count;
            }
        }
        if (input.tabBarVisible) {
            total += qMax(input.tabBarMinimumWidth, 0);
            ++count;
        }
        if (count > 1) {
            total += spacing * (count - 1);
        }
        minimumWidth += total;
    } else {
        const int titleRow = rowMinimum(int(SARibbonBarRegion::TitleRowLeading),
                                        int(SARibbonBarRegion::TitleRowTrailing),
                                        false);
        const int tabRow   = rowMinimum(int(SARibbonBarRegion::TabRowLeading),
                                        int(SARibbonBarRegion::TabRowTrailing),
                                        true);
        minimumWidth += qMax(titleRow, tabRow);
    }
    output.minimumWidth = qMax(minimumWidth, 0);
    return output;
}

}
}
