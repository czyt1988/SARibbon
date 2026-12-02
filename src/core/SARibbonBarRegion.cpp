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

/// Lay a leading list from the leading edge, never crossing `limitRight`
QVector< QRect > placeLeading(const QVector< SARibbonBarRegionLayoutEngine::Item >& items,
                              const QVector< int >& heights,
                              int left,
                              int limitRight,
                              int y,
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
        rects.append(QRect(cursor, y, w, heights.value(i)));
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
                               int left,
                               int rightExclusive,
                               int y,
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
        rects[ i ] = QRect(cursor, y, w, heights.value(i));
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
    const int y                          = rowRect.top() + inset;

    result.trailingRects = placeTrailing(trailing, trailingHeights, rowRect.left(), rowRect.right() + 1, y, spacing);

    // The trailing group owns the far end; the leading group may only use what is left.
    int leadingLimit = rowRect.right() + 1;
    if (!result.trailingRects.isEmpty()) {
        leadingLimit = result.trailingRects.first().left() - spacing;
    }
    result.leadingRects = placeLeading(leading, leadingHeights, rowRect.left(), leadingLimit, y, spacing);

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

int totalWidth(const QVector< SARibbonBarRegionLayoutEngine::Item >& items)
{
    int total = 0;
    for (const SARibbonBarRegionLayoutEngine::Item& item : items) {
        total += qMax(item.size.width(), 0);
    }
    return total;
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
                                           spacing,
                                           inset,
                                           input.tabBarVisible,
                                           input.tabBarMinimumWidth,
                                           input.tabBarScale,
                                           input.tabBarAlignment,
                                           tabBarHeight);
        if (rtl) {
            mirrorRects(row.leadingRects, titleRow);
            mirrorRects(row.trailingRects, titleRow);
            row.tabBarRect  = mirrorRect(row.tabBarRect, titleRow);
            row.middleRect  = mirrorRect(row.middleRect, titleRow);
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

        output.tabBarRect = row.tabBarRect;
        // The window title uses the space between the tab bar and the trailing group.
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
        output.titleTextRect = rtl ? mirrorRect(titleRect, titleRow) : titleRect;
    } else {
        // Loose style: the title row and the tab row are independent.
        ItemGeometry titleRowResult = layoutRow(input.items[ int(SARibbonBarRegion::TitleRowLeading) ],
                                                input.items[ int(SARibbonBarRegion::TitleRowTrailing) ],
                                                titleRow,
                                                titleH,
                                                spanH,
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
                                              tabH,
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

    // Minimum width: every entry of all four regions is accounted for (plan 08 rule 6).
    int minimumWidth = input.border.left() + input.border.right();
    int entryCount   = 0;
    for (int region = 0; region < 4; ++region) {
        minimumWidth += totalWidth(input.items[ region ]);
        entryCount += input.items[ region ].size();
    }
    if (input.tabBarVisible) {
        minimumWidth += qMax(input.tabBarMinimumWidth, 0);
        ++entryCount;
    }
    if (entryCount > 1) {
        minimumWidth += spacing * (entryCount - 1);
    }
    output.minimumWidth = qMax(minimumWidth, 0);
    return output;
}

}
}
