#include <SARibbonCore/SARibbonCategoryLayoutEngine.h>

// 计划 02 S6 Step B：函数体自 src/widgets/SARibbonCategoryLayout.cpp 的
// updateGeometryArr() 纯 move。机械替换表（其余一字不改）：
//   SARibbonCategoryLayoutItem* -> SARibbonAbstractCategoryItem*
//   item->isEmpty()             -> item->isHidden()
//   item->mWillSetGeometry      -> item->resultGeometry
//   item->mWillSetSeparatorGeometry -> item->resultSeparatorGeometry
//   item->separatorWidget->hide()（widget 操作）-> 输出 isSeparatorHidden（适配器执行）
//   SARibbonCategoryLayout 私有字段（mXBase/mTotalWidth/mIs*ScrollBtnShow/
//   mCachedSizeHint/mCachedMinSizeHint）-> Result 带回（引擎不直写适配器状态）
//   SA::saIsRTL()               -> input.isRTL
//   SA::saMirrorX(...)          -> 内联镜像算术（w - x - width）
//   滚动按钮标志双实现           -> scrollButtonFlags() 单一纯函数（NOTES B12-1/S6-3）
//   调试打印宏块不随迁
namespace SARibbon
{
namespace Core
{

SARibbonCategoryLayoutEngine::SARibbonCategoryLayoutEngine()
{
}

SARibbonCategoryLayoutEngine::Result SARibbonCategoryLayoutEngine::layout(QVector< SARibbonAbstractCategoryItem* > items,
                                                                         const Input& input)
{
    Result result;

    int categoryWidth = input.categoryWidth;
    QMargins mag      = input.margins;
    int height        = input.height;
    int y             = input.y;

    if (!mag.isNull()) {
        y = mag.top();
        height -= (mag.top() + mag.bottom());
        // categoryWidth不能把mag减去，减去后会导致categoryWidth不是实际的categoryWidth
        // categoryWidth -= (mag.right() + mag.left());
    }
    // total 是总宽，不是x坐标系，x才是坐标系
    // 单次遍历收集 sizeHint，避免后续重复调用
    const SARibbonCategorySizeHints& hints = input.sizeHints;

    const int itemCount = items.size();
    QVector< int > naturalPanelWidths(itemCount, 0);
    QVector< int > separatorWidths(itemCount, 0);
    QVector< int > compressedWidths(itemCount, 0);
    QVector< int > compressionSavings(itemCount, 0);
    QVector< bool > compressed(itemCount, false);

    // 自然总宽（含 margins）用于压缩决策；压缩面板在 category 中被隐藏，但 isHidden() 已按
    // 前端的“已应用压缩态”放行，因此这里仍能拿到面板的原始 sizeHint
    const int naturalTotal = hints.totalWidth;
    for (int i = 0; i < itemCount; ++i) {
        if (items[ i ]->isHidden()) {
            continue;
        }
        naturalPanelWidths[ i ] = hints.panelSizes.value(i).width();
        separatorWidths[ i ]    = hints.separatorSizes.value(i).width();
    }

    // == 面板压缩决策 ==
    // 与 dev-2.0 的 SARibbonCategoryLayout 语义一致：按优先顺序逐个压缩到装得下，全部压缩仍
    // 装不下时保留滚动；展开回弹需要额外死区，避免临界宽度抖动。决策阶段只写 resultCompressed，
    // 显隐由前端在应用阶段处理。
    if (input.compressionEnabled && (categoryWidth > 0) && (itemCount > 0)) {
        QVector< int > candidates;
        QVector< bool > used(itemCount, false);
        auto tryAppendCandidate = [ & ](int index) {
            if ((index < 0) || (index >= itemCount) || used[ index ]) {
                return;
            }
            SARibbonAbstractCategoryItem* item = items[ index ];
            if ((nullptr == item) || item->isHidden()) {
                return;
            }
            if (!hints.canCompress.value(index, false)) {
                return;
            }
            const int compressedWidth = hints.compressedPanelWidths.value(index, 0);
            const int saving          = naturalPanelWidths[ index ] - compressedWidth;
            // 压缩后不比原来窄就没有意义，避免“压缩反而更占宽”
            if ((compressedWidth <= 0) || (saving <= 0)) {
                return;
            }
            used[ index ]              = true;
            compressedWidths[ index ]  = compressedWidth;
            compressionSavings[ index ] = saving;
            candidates.append(index);
        };
        for (int index : input.compressionOrder) {
            tryAppendCandidate(index);
        }
        for (int i = itemCount - 1; i >= 0; --i) {
            tryAppendCandidate(i);
        }

        if (!candidates.isEmpty()) {
            auto collapsedCountForWidth = [ & ](int width) -> int {
                int w = naturalTotal;
                int n = 0;
                for (int index : candidates) {
                    if (w <= width) {
                        break;
                    }
                    w -= compressionSavings[ index ];
                    ++n;
                }
                return n;
            };
            int target = collapsedCountForWidth(categoryWidth);
            // 已应用压缩态中位于候选顺序前缀的数量，用于回弹死区判断
            int previous = 0;
            for (int index : candidates) {
                if (!items[ index ]->isCompressed) {
                    break;
                }
                ++previous;
            }
            if (target < previous) {
                target = qMin(previous,
                              collapsedCountForWidth(qMax(0, categoryWidth - input.compressionHysteresis)));
            }
            for (int i = 0; i < target; ++i) {
                compressed[ candidates[ i ] ] = true;
            }
        }
    }

    // 应用压缩状态得到有效总宽
    int total = naturalTotal;
    for (int i = 0; i < itemCount; ++i) {
        items[ i ]->resultCompressed = compressed[ i ];
        if (items[ i ]->isHidden() || !compressed[ i ]) {
            continue;
        }
        total -= compressionSavings[ i ];
    }

    // 扩展的宽度
    int expandWidth = 0;

    // 判断是否需要滚动：压缩到极限仍放不下时保留原有滚动策略（先压缩、后滚动）
    bool needsScrolling = (total > categoryWidth);

    result.scrollFlags = scrollButtonFlags(total, categoryWidth, input.xBase, input.isRTL);

    // 有效滚动基：需要滚动时原值携带（2.x 该分支从不写 mXBase）；不需要滚动时先复位
    // 为 0 再参与摆放起点计算（2.x 的复位发生在 x 计算之前，缩小的内容不会停在旧偏移）。
    // Result.newXBase 与摆放起点必须同源——适配器无条件回写 r.newXBase，若滚动分支的
    // newXBase 留默认 0，每次几何重算都会把滚动位置悄悄归零，状态与已摆放几何脱钩
    // （dev-3.0 滚轮中键越界空白/回滚不到最左的根因）
    int xBase = input.xBase;

    if (!needsScrolling) {
        // 说明total 小于 categoryWidth
        // 这个是避免一开始totalWidth > categorySize.width()，通过滚动按钮调整了m_d->mBaseX
        // 随之调整了窗体尺寸，调整后totalWidth < categorySize.width()导致category在原来位置
        // 无法显示，必须这里把mBaseX设置为0
        xBase = 0;

        // 计算可扩展的宽度：只有未压缩且允许扩展的项参与分摊（canExpandingCount 由适配器收集，
        // 但压缩项不应再吃剩余宽度）
        int expandingCount = 0;
        for (int i = 0; i < itemCount; ++i) {
            if (items[ i ]->isHidden() || compressed[ i ]) {
                continue;
            }
            if (items[ i ]->expandingDirections() & Qt::Horizontal) {
                ++expandingCount;
            }
        }
        if (expandingCount > 0) {
            expandWidth = (categoryWidth - total) / expandingCount;
        } else {
            expandWidth = 0;
        }
    }
    result.newXBase = xBase;
    int x = xBase + mag.left();
    if (!needsScrolling && (0 == expandWidth)) {
        // Alignment offset when no scrolling needed and no expanding panels
        SARibbonAlignment align = input.alignment;
        if (align == SARibbonAlignment::AlignCenter) {
            // Center alignment: panels centered within category width
            x = (categoryWidth - total) / 2;
        } else if (align == SARibbonAlignment::AlignRight) {
            // Right alignment: panels start from right edge
            x = categoryWidth - total;
        }
        // AlignLeft: x = xBase (default, starts from left edge)
    }
    total = 0;  // total重新计算
    // 先按照sizeHint设置所有的尺寸，使用 collectSizeHints 收集的结果避免重复调用
    for (int i = 0; i < items.size(); ++i) {
        SARibbonAbstractCategoryItem* item = items[ i ];
        if (item->isHidden()) {
            // 如果是hide就直接跳过
            // panel hide分割线也要hide（widget 操作经输出标志交适配器执行）
            item->isSeparatorHidden = true;
            item->resultGeometry          = QRect(0, 0, 0, 0);
            item->resultSeparatorGeometry = QRect(0, 0, 0, 0);
            continue;
        }
        // 使用 collectSizeHints 收集的 sizeHint，避免重复调用
        QSize panelSize = compressed[ i ] ? QSize(compressedWidths[ i ], hints.panelSizes.value(i).height())
                                          : hints.panelSizes.value(i);
        QSize SeparatorSize = hints.separatorSizes.value(i);
        if (!compressed[ i ] && (item->expandingDirections() & Qt::Horizontal)) {
            // 可扩展，就把panel扩展到最大（2.x 经 SARibbonPanel::isExpanding 判定，
            // 经契约 expandingDirections 泛化——仅 widgets 适配器实现该语义）
            // 但内容可能有宽度上限（如限宽的 gallery），超过内容上限的部分只会在 panel
            // 内部留白，所以增量要按内容能吸收的上限截断（maximumExpandedWidth() 返回 0
            // 表示内容不受限，保持原有的“吃满剩余宽度”行为）
            int extraWidth = expandWidth;
            if (const int maximumWidth = item->maximumExpandedWidth()) {
                extraWidth = qBound(0, maximumWidth - panelSize.width(), expandWidth);
            }
            panelSize.setWidth(panelSize.width() + extraWidth);
        }
        int w = panelSize.width();

        item->resultGeometry = QRect(x, y, w, height);
        x += w;
        total += w;
        w                               = SeparatorSize.width();
        item->resultSeparatorGeometry = QRect(x, y, w, height);
        x += w;
        total += w;
    }
    result.totalWidth  = total;
    result.sizeHint    = QSize(total, height);
    result.minSizeHint = QSize(categoryWidth, height);

    // RTL mirroring: mirror panel and separator x-coordinates
    if (input.isRTL) {
        for (SARibbonAbstractCategoryItem* item : items) {
            if (!item->isHidden()) {
                // Mirror panel geometry
                QRect panelGeo           = item->resultGeometry;
                int mirroredX            = categoryWidth - panelGeo.x() - panelGeo.width();
                item->resultGeometry = QRect(mirroredX, panelGeo.y(), panelGeo.width(), panelGeo.height());

                // Mirror separator geometry
                QRect sepGeo             = item->resultSeparatorGeometry;
                int mirroredSepX         = categoryWidth - sepGeo.x() - sepGeo.width();
                item->resultSeparatorGeometry = QRect(mirroredSepX, sepGeo.y(), sepGeo.width(), sepGeo.height());
            }
        }
    }
    return result;
}

}
}
