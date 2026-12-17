#include <QtTest>
#include <QGuiApplication>
#include <SARibbonCore/SARibbonPanelLayoutEngine.h>
#include <SARibbonCore/SARibbonCategoryLayoutEngine.h>
#include <SARibbonCore/SARibbonBarGeometryEngine.h>

/**
 * @brief Engine-level golden tests with FakeItem (plan-02 S5.2-4 / S8)
 * @details Pure in-memory contract items with EXPLICIT sizeHint inputs — zero
 * font/platform dependency, deterministic on every platform. Locks the engine
 * input->output mapping (FakeItem values hand-fixed, derived from the recorded
 * widgets baseline scenario shape).
 */
namespace {

class FakePanelItem : public SARibbon::Core::SARibbonAbstractLayoutItem
{
public:
    FakePanelItem(const QSize& hint, SARibbon::Core::SARibbonRowProportion rp, Qt::Orientations exp = Qt::Orientations())
        : mHint(hint), mExp(exp)
    {
        // the engine reads the contract field, mirrors createItem in the widgets adapter
        rowProportion = rp;
    }
    QSize sizeHint() const override { return mHint; }
    bool isHidden() const override { return mHidden; }
    Qt::Orientations expandingDirections() const override { return mExp; }
    int maximumWidth() const override { return mMaxWidth; }
    void applyGeometry(const QRect& rect) override { mApplied = rect; }
    QString debugName() const override { return mName; }

    QSize mHint;
    Qt::Orientations mExp;
    int mMaxWidth = SARibbon::Core::SARibbonAbstractLayoutItem::UnlimitedWidth;
    bool mHidden = false;
    QString mName;
    QRect mApplied;
};

class FakeCategoryItem : public SARibbon::Core::SARibbonAbstractCategoryItem
{
public:
    explicit FakeCategoryItem(int panelWidth) : mPanelHint(panelWidth, 90)
    {
    }
    QSize sizeHint() const override { return mPanelHint; }
    bool isHidden() const override { return mHidden; }
    Qt::Orientations expandingDirections() const override { return mExp; }
    int maximumExpandedWidth() const override { return mMaxExpandedWidth; }
    void applyGeometry(const QRect& rect) override { mApplied = rect; }
    QString debugName() const override { return mName; }

    QSize mPanelHint;
    Qt::Orientations mExp;
    int mMaxExpandedWidth = 0;
    bool mHidden = false;
    QString mName;
    QRect mApplied;
};

// Mirrors SARibbonCategoryLayout::PrivateData::collectSizeHints() so the engine
// Input carries exactly what the widgets adapter would feed it (separator width 1,
// margins added once into totalWidth)
SARibbon::Core::SARibbonCategorySizeHints collectFakeCategoryHints(const QVector< SARibbon::Core::SARibbonAbstractCategoryItem* >& items,
                                                                   const QMargins& margins)
{
    SARibbon::Core::SARibbonCategorySizeHints hints;
    hints.panelSizes.resize(items.size());
    hints.separatorSizes.resize(items.size());
    if (!margins.isNull()) {
        hints.totalWidth += (margins.left() + margins.right());
    }
    for (int i = 0; i < items.size(); ++i) {
        if (items[ i ]->isHidden()) {
            continue;
        }
        hints.panelSizes[ i ]     = items[ i ]->sizeHint();
        hints.separatorSizes[ i ] = QSize(1, 90);
        hints.totalWidth += hints.panelSizes[ i ].width();
        hints.totalWidth += hints.separatorSizes[ i ].width();
    }
    return hints;
}

/**
 * @brief Run the category engine with synthetic compression inputs
 * @details Builds FakeCategoryItems (separator width 0, no margins) so the collapse decision only
 *          depends on the injected widths; previous state is fed through isCompressed because the
 *          real front end applies resultCompressed after every pass.
 * @return resultCompressed per item, in item order
 */
QVector< bool > runCategoryCompression(const QVector< int >& naturalWidths,
                                       const QVector< int >& compressedWidths,
                                       int categoryWidth,
                                       int hysteresis,
                                       const QVector< int >& order,
                                       const QVector< bool >& previous)
{
    using namespace SARibbon::Core;
    QVector< SARibbonAbstractCategoryItem* > items;
    for (int w : naturalWidths) {
        items << new FakeCategoryItem(w);
    }
    SARibbonCategoryLayoutEngine::Input input;
    input.categoryWidth = categoryWidth;
    input.height        = 90;
    input.alignment     = SARibbonAlignment::AlignLeft;
    input.isRTL         = false;
    input.xBase         = 0;
    input.sizeHints.panelSizes.resize(naturalWidths.size());
    input.sizeHints.separatorSizes.resize(naturalWidths.size());
    input.sizeHints.compressedPanelWidths.resize(naturalWidths.size());
    input.sizeHints.canCompress.resize(naturalWidths.size());
    for (int i = 0; i < naturalWidths.size(); ++i) {
        input.sizeHints.panelSizes[ i ]              = QSize(naturalWidths[ i ], 90);
        input.sizeHints.separatorSizes[ i ]          = QSize(0, 0);
        input.sizeHints.compressedPanelWidths[ i ]   = compressedWidths.value(i, 0);
        input.sizeHints.canCompress[ i ]             = compressedWidths.value(i, 0) > 0;
        input.sizeHints.totalWidth += naturalWidths[ i ];
        items[ i ]->isCompressed = previous.value(i, false);
    }
    input.compressionEnabled    = true;
    input.compressionHysteresis = hysteresis;
    input.compressionOrder      = order;

    SARibbonCategoryLayoutEngine engine;
    engine.layout(items, input);

    QVector< bool > result;
    result.reserve(items.size());
    for (SARibbonAbstractCategoryItem* item : items) {
        result.append(item->resultCompressed);
    }
    qDeleteAll(items);
    return result;
}

QString compressionSignature(const QVector< bool >& states)
{
    QString s;
    for (bool compressed : states) {
        s += compressed ? QLatin1Char('1') : QLatin1Char('0');
    }
    return s;
}

}  // namespace

class TestPanelLayoutEngine : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void threeRowMixed();
    void hiddenItemSkipped();
    void panelMaximumExpandedWidthCeiling();
    void categoryExpandingPanelStopsAtContentCeiling();
    void categoryScrollFlagsAndClamp();
    void categoryLayoutKeepsScrollBaseWhenScrolling();
    void categoryLayoutResetsScrollBaseWhenContentFits();
    void categoryCompressionCompressesMinimumCount();
    void categoryCompressionHysteresis();
    void barTitleRectCompactLtr();
};

void TestPanelLayoutEngine::threeRowMixed()
{
    // Same shape as the widgets golden baseline scenario: Large, Small, Small, Medium, Small
    SARibbon::Core::SARibbonPanelLayoutEngine engine;
    SARibbon::Core::SARibbonPanelLayoutEngine::Input input;
    input.rowCount        = 3;
    input.showPanelTitle  = true;
    input.hasTitleLabel   = true;
    input.hasOptionAction = false;
    input.isRTL           = false;
    input.contentsMargins = QMargins(1, 1, 1, 1);
    input.spacing         = 2;
    input.titleTextWidth  = -1;
    input.titleHeight     = 15;
    input.titleSpace      = 2;

    QVector< SARibbon::Core::SARibbonAbstractLayoutItem* > items;
    items << new FakePanelItem(QSize(50, 100), SARibbon::Core::SARibbonRowProportion::Large);
    items << new FakePanelItem(QSize(50, 30), SARibbon::Core::SARibbonRowProportion::Small);
    items << new FakePanelItem(QSize(50, 30), SARibbon::Core::SARibbonRowProportion::Small);
    items << new FakePanelItem(QSize(50, 30), SARibbon::Core::SARibbonRowProportion::Medium);
    items << new FakePanelItem(QSize(50, 30), SARibbon::Core::SARibbonRowProportion::Small);

    auto r = engine.layout(items, QRect(0, 0, 500, 160), input);

    // Derived heights (formulas verbatim from 2.x): largeHeight = 160-1-1-15-2 = 141
    QCOMPARE(r.largeHeight, 141);
    // Box layout mirrors the widgets behavior: col0 = Large, col1 = Small/Small, col2 = Medium+Small
    QCOMPARE(items[ 0 ]->rowIndex, 0);
    QCOMPARE(items[ 0 ]->columnIndex, 0);
    QCOMPARE(items[ 0 ]->resultGeometry, QRect(1, 1, 50, 141));
    QCOMPARE(items[ 1 ]->rowIndex, 0);
    QCOMPARE(items[ 1 ]->columnIndex, 1);
    QCOMPARE(items[ 2 ]->rowIndex, 1);
    QCOMPARE(items[ 2 ]->columnIndex, 1);
    // Small pair occupies the same column: 2.x-derived heights
    const int smallHeight = qMax((141 - 2) / 3, 1);
    QCOMPARE(items[ 1 ]->resultGeometry.height(), smallHeight);
    QCOMPARE(items[ 3 ]->columnIndex, 2);
    QCOMPARE(r.columnCount, 3);
    QVERIFY(r.sizeHint.width() > 0);

    qDeleteAll(items);
}

void TestPanelLayoutEngine::hiddenItemSkipped()
{
    SARibbon::Core::SARibbonPanelLayoutEngine engine;
    SARibbon::Core::SARibbonPanelLayoutEngine::Input input;
    input.rowCount       = 3;
    input.contentsMargins = QMargins(0, 0, 0, 0);
    input.spacing        = 2;
    input.titleHeight    = 0;
    input.titleSpace     = 0;

    QVector< SARibbon::Core::SARibbonAbstractLayoutItem* > items;
    auto* visible = new FakePanelItem(QSize(40, 30), SARibbon::Core::SARibbonRowProportion::Small);
    auto* hidden  = new FakePanelItem(QSize(40, 30), SARibbon::Core::SARibbonRowProportion::Small);
    hidden->mHidden = true;
    items << visible << hidden;

    auto r = engine.layout(items, QRect(0, 0, 200, 60), input);
    // hidden item: rowIndex/columnIndex -1, geometry unchanged (default)
    QCOMPARE(hidden->rowIndex, -1);
    QCOMPARE(hidden->columnIndex, -1);
    QVERIFY(!hidden->resultGeometry.isValid());
    QCOMPARE(visible->rowIndex, 0);
    qDeleteAll(items);
}

/**
 * @brief Regression: the panel engine reports how wide its content can get (2.x
 *        SARibbonPanelLayout::maximumExpandedWidth semantics)
 * @details Zero when an expandable column is unlimited (keeps "eat all leftover width"),
 *          sizeHint + growth when every expandable column has a ceiling, and the plain
 *          sizeHint when the content cannot grow at all.
 */
void TestPanelLayoutEngine::panelMaximumExpandedWidthCeiling()
{
    using namespace SARibbon::Core;
    SARibbonPanelLayoutEngine engine;
    SARibbonPanelLayoutEngine::Input input;
    input.rowCount        = 3;
    input.showPanelTitle  = true;
    input.hasTitleLabel   = true;
    input.hasOptionAction = false;
    input.isRTL           = false;
    input.contentsMargins = QMargins(1, 1, 1, 1);
    input.spacing         = 2;
    input.titleTextWidth  = -1;
    input.titleHeight     = 15;
    input.titleSpace      = 2;

    QVector< SARibbonAbstractLayoutItem* > items;
    auto* item = new FakePanelItem(QSize(50, 100), SARibbonRowProportion::Large, Qt::Horizontal);
    item->mMaxWidth = 400;
    items << item;

    auto r = engine.layout(items, QRect(0, 0, 200, 160), input);
    // 单列且内容上限 400：可用宽度 = 布局提示宽度 + 该列还能增长的 350
    QCOMPARE(r.maximumExpandedWidth, r.sizeHint.width() + (400 - 50));

    // 内容不受限（契约默认值）：返回 0，调用方保持“吃满剩余宽度”
    item->mMaxWidth = SARibbonAbstractLayoutItem::UnlimitedWidth;
    r               = engine.layout(items, QRect(0, 0, 200, 160), input);
    QCOMPARE(r.maximumExpandedWidth, 0);

    // 上限等于提示宽度（内容无法再扩展）：返回布局提示宽度本身
    item->mMaxWidth = 50;
    r               = engine.layout(items, QRect(0, 0, 200, 160), input);
    QCOMPARE(r.maximumExpandedWidth, r.sizeHint.width());

    qDeleteAll(items);
}

/**
 * @brief Regression: an expanding panel is not stretched past its content ceiling
 * @details 2.x fix on the dev-2.0 line: SARibbonCategoryLayout truncated the expand share
 *          by SARibbonPanel::maximumExpandedWidth(); the core category engine must apply
 *          the same truncation through the contract (0 keeps the legacy full-stretch).
 */
void TestPanelLayoutEngine::categoryExpandingPanelStopsAtContentCeiling()
{
    using namespace SARibbon::Core;
    SARibbonCategoryLayoutEngine engine;

    auto* expanding = new FakeCategoryItem(200);
    expanding->mExp = Qt::Horizontal;
    expanding->mMaxExpandedWidth = 300;  // 内容最多用到 300
    auto* fixed = new FakeCategoryItem(100);

    QVector< SARibbonAbstractCategoryItem* > items;
    items << expanding << fixed;

    SARibbonCategoryLayoutEngine::Input input;
    input.categoryWidth      = 1000;
    input.height             = 90;
    input.y                  = 0;
    input.margins            = QMargins(1, 1, 1, 1);
    input.alignment          = SARibbonAlignment::AlignLeft;
    input.isRTL              = false;
    input.xBase              = 0;
    input.sizeHints          = collectFakeCategoryHints(items, input.margins);
    input.sizeHints.canExpandingCount = 1;  // collectFakeCategoryHints 只收集尺寸，可扩展个数由适配器统计

    auto r = engine.layout(items, input);
    QCOMPARE(expanding->resultGeometry.width(), 300);
    QCOMPARE(fixed->resultGeometry.width(), 100);

    // 上限放宽到不限宽：恢复“吃满剩余宽度”
    expanding->mMaxExpandedWidth = 0;
    r                            = engine.layout(items, input);
    const int expandWidth        = (input.categoryWidth - input.sizeHints.totalWidth) / 1;
    QCOMPARE(expanding->resultGeometry.width(), 200 + expandWidth);

    qDeleteAll(items);
}

void TestPanelLayoutEngine::categoryScrollFlagsAndClamp()
{
    using namespace SARibbon::Core;
    // Converged pure function (2.x dual implementation semantics):
    // no scrolling -> both off
    auto f = scrollButtonFlags(100, 200, 0, false);
    QVERIFY(!f.showLeft && !f.showRight);
    // LTR scrolling at start (xBase 0): right only
    f = scrollButtonFlags(300, 200, 0, false);
    QVERIFY(f.showRight && !f.showLeft);
    // LTR at end (xBase <= 200-300): left only
    f = scrollButtonFlags(300, 200, -100, false);
    QVERIFY(!f.showRight && f.showLeft);
    // LTR in between: both
    f = scrollButtonFlags(300, 200, -50, false);
    QVERIFY(f.showRight && f.showLeft);
    // RTL at start (0): left only
    f = scrollButtonFlags(300, 200, 0, true);
    QVERIFY(!f.showRight && f.showLeft);
    // RTL at end (>= 100): right only
    f = scrollButtonFlags(300, 200, 100, true);
    QVERIFY(f.showRight && !f.showLeft);

    // clamp (2.x semantics): LTR range [viewport-total, 0]; RTL [0, total-viewport]
    QCOMPARE(clampScrollOffset(-999, 300, 200, false), -100);
    QCOMPARE(clampScrollOffset(50, 300, 200, false), 0);
    QCOMPARE(clampScrollOffset(-999, 300, 200, true), 0);
    QCOMPARE(clampScrollOffset(999, 300, 200, true), 100);
    // no scrolling case: LTR collapses to 0
    QCOMPARE(clampScrollOffset(50, 100, 200, false), 0);
}

/**
 * @brief Regression: the scrolling branch must carry input.xBase through Result::newXBase
 * @details 2.x never wrote mXBase when scrolling was needed, and the placement origin was
 *          computed from the live value. After the move into the core engine the widgets
 *          adapter unconditionally writes r.newXBase back, so a default 0 turned every
 *          geometry recalculation (resize, arrow show/hide invalidation) into a silent
 *          scroll reset while the placed geometries stayed offset — the dev-3.0 middle-
 *          wheel overflow blank / cannot-scroll-back-to-left bug. newXBase and the
 *          placement origin must be the very same value.
 */
void TestPanelLayoutEngine::categoryLayoutKeepsScrollBaseWhenScrolling()
{
    using namespace SARibbon::Core;
    SARibbonCategoryLayoutEngine engine;

    QVector< SARibbonAbstractCategoryItem* > items;
    items << new FakeCategoryItem(120) << new FakeCategoryItem(120) << new FakeCategoryItem(120) << new FakeCategoryItem(120);

    SARibbonCategoryLayoutEngine::Input input;
    input.categoryWidth = 300;
    input.height        = 100;
    input.y             = 0;
    input.margins       = QMargins(1, 1, 1, 1);
    input.alignment     = SARibbonAlignment::AlignLeft;
    input.isRTL         = false;
    input.xBase         = -200;
    input.sizeHints     = collectFakeCategoryHints(items, input.margins);

    // total = 4 panels + 4 separators + margins = 484+2+2 > 300 -> needs scrolling
    QVERIFY(input.sizeHints.totalWidth > input.categoryWidth);

    auto r = engine.layout(items, input);
    // the scrolled base survives the layout pass (2.x: the scrolling branch never wrote it)
    QCOMPARE(r.newXBase, -200);
    // placement origin derives from the SAME base: first panel sits at xBase + margin.left()
    QCOMPARE(items[ 0 ]->resultGeometry.x(), -200 + 1);
    // moving the base shifts the placement, not the state
    input.xBase = -100;
    r           = engine.layout(items, input);
    QCOMPARE(r.newXBase, -100);
    QCOMPARE(items[ 0 ]->resultGeometry.x(), -100 + 1);

    qDeleteAll(items);
}

/**
 * @brief Regression: the non-scrolling branch resets the base to 0 BEFORE placement
 * @details 2.x resets mXBase inside the !needsScrolling branch and the placement origin
 *          is computed after it, so content that no longer overflows never stays visually
 *          stuck at the old offset. The reset and the placement origin must be the same
 *          value, otherwise state and placed geometries desynchronize.
 */
void TestPanelLayoutEngine::categoryLayoutResetsScrollBaseWhenContentFits()
{
    using namespace SARibbon::Core;
    SARibbonCategoryLayoutEngine engine;

    QVector< SARibbonAbstractCategoryItem* > items;
    items << new FakeCategoryItem(60) << new FakeCategoryItem(60);

    SARibbonCategoryLayoutEngine::Input input;
    input.categoryWidth = 400;
    input.height        = 100;
    input.y             = 0;
    input.margins       = QMargins(1, 1, 1, 1);
    input.alignment     = SARibbonAlignment::AlignLeft;
    input.isRTL         = false;
    input.xBase         = -200;  // stale offset from a previously wider content
    input.sizeHints     = collectFakeCategoryHints(items, input.margins);

    // total = 2 panels + 2 separators + margins = 124 < 400 -> fits
    QVERIFY(input.sizeHints.totalWidth <= input.categoryWidth);

    auto r = engine.layout(items, input);
    // the stale base is reset in the state...
    QCOMPARE(r.newXBase, 0);
    // ...and the placement origin derives from the reset value, not the stale one
    QCOMPARE(items[ 0 ]->resultGeometry.x(), 0 + 1);
    QVERIFY(!r.scrollFlags.showLeft && !r.scrollFlags.showRight);

    qDeleteAll(items);
}

/**
 * @brief Regression: panel compression must collapse the FEWEST panels that free enough width
 * @details The old greedy prefix walk collapsed the right-most panel, then its left neighbour and
 *          so on until the category fit. With widths A=2, B=7, C=2, D=2 and a category width of 10
 *          it collapsed B, C and D even though collapsing B alone (7 -> 1) is enough. The engine
 *          must minimise the collapse count first; the priority order (explicit list, then right to
 *          left) only breaks ties between equally small choices.
 */
void TestPanelLayoutEngine::categoryCompressionCompressesMinimumCount()
{
    // A=2, B=7, C=2, D=2, every panel collapses to width 1 (the reported layout)
    const QVector< int > widths { 2, 7, 2, 2 };
    const QVector< int > compressedWidths { 1, 1, 1, 1 };
    const QVector< bool > none { false, false, false, false };

    // Natural width is 13: no collapse at all
    QCOMPARE(compressionSignature(runCategoryCompression(widths, compressedWidths, 13, 0, {}, none)),
             QStringLiteral("0000"));

    // Width 12: deficit 1, the right-most panel is the cheapest single collapse
    QCOMPARE(compressionSignature(runCategoryCompression(widths, compressedWidths, 12, 0, {}, none)),
             QStringLiteral("0001"));

    // Width 11 / 10 (the reported case): deficit 2 / 3, a single 1px collapse is not enough, but
    // collapsing B alone frees 6px, so B is the only minimal-count choice — C and D stay visible
    QCOMPARE(compressionSignature(runCategoryCompression(widths, compressedWidths, 11, 0, {}, none)),
             QStringLiteral("0100"));
    QCOMPARE(compressionSignature(runCategoryCompression(widths, compressedWidths, 10, 0, {}, none)),
             QStringLiteral("0100"));

    // Explicit order breaks ties between minimal-count choices: A wins over D at width 12
    QCOMPARE(compressionSignature(runCategoryCompression(widths, compressedWidths, 12, 0, QVector< int > { 0 }, none)),
             QStringLiteral("1000"));

    // Equal-sized panels (3 -> 1, saving 2 each), natural total 12, width 8 (deficit 4):
    // one collapse is not enough, two are needed and the right-most pair wins the tie
    const QVector< int > equalWidths { 3, 3, 3, 3 };
    QCOMPARE(compressionSignature(runCategoryCompression(equalWidths, compressedWidths, 8, 0, {}, none)),
             QStringLiteral("0011"));

    // Even collapsing everything does not fit (compressed total 4 > width 3): collapse all and scroll
    QCOMPARE(compressionSignature(runCategoryCompression(widths, compressedWidths, 3, 0, {}, none)),
             QStringLiteral("1111"));
}

/**
 * @brief Regression: the expansion dead band must apply to the new selection algorithm too
 * @details A panel must not pop back the moment the category grows by one pixel; expansion waits
 *          until the category is wider than the content by the hysteresis. Shrinking is immediate
 *          and a currently applied set that no longer fits is replaced at once.
 */
void TestPanelLayoutEngine::categoryCompressionHysteresis()
{
    const QVector< int > widths { 2, 7, 2, 2 };
    const QVector< int > compressedWidths { 1, 1, 1, 1 };
    const QVector< bool > none { false, false, false, false };

    QVector< bool > state = runCategoryCompression(widths, compressedWidths, 12, 24, {}, none);
    QCOMPARE(compressionSignature(state), QStringLiteral("0001"));

    // Growing but still inside the dead band keeps the applied collapse
    state = runCategoryCompression(widths, compressedWidths, 20, 24, {}, state);
    QCOMPARE(compressionSignature(state), QStringLiteral("0001"));
    state = runCategoryCompression(widths, compressedWidths, 36, 24, {}, state);
    QCOMPARE(compressionSignature(state), QStringLiteral("0001"));

    // 13 + 24: even at width - hysteresis everything fits, so the panel expands
    state = runCategoryCompression(widths, compressedWidths, 37, 24, {}, state);
    QCOMPARE(compressionSignature(state), QStringLiteral("0000"));

    // Shrinking is immediate even at the same collapse count: the applied D no longer fits at 11
    state                 = runCategoryCompression(widths, compressedWidths, 12, 24, {}, none);
    state                 = runCategoryCompression(widths, compressedWidths, 11, 24, {}, state);
    QCOMPARE(compressionSignature(state), QStringLiteral("0100"));
}

void TestPanelLayoutEngine::barTitleRectCompactLtr()
{
    SARibbon::Core::SARibbonBarGeometryEngine::TitleRectInput input;
    input.isRTL               = false;
    input.isCompactStyle      = true;
    input.ribbonWidth         = 400;
    input.border              = QMargins(1, 1, 1, 1);
    input.validTitleBarHeight = 30;
    input.tabBarGeometry      = QRect(10, 31, 200, 20);
    input.hasQuickAccessBar   = true;
    input.quickAccessBarGeometry = QRect(250, 1, 80, 28);
    input.systemButtonSize    = QSize(90, 28);
    input.hasContextTabs      = false;

    auto title = SARibbon::Core::SARibbonBarGeometryEngine::layoutTitleRect(input);
    // compact LTR: titleStart = tabbar right (209), width = qab.x() - start = 41
    QCOMPARE(title, QRect(209, 1, 41, 30));

    // too small -> empty
    input.quickAccessBarGeometry = QRect(215, 1, 80, 28);
    title = SARibbon::Core::SARibbonBarGeometryEngine::layoutTitleRect(input);
    QVERIFY(title.isNull());
}

QTEST_MAIN(TestPanelLayoutEngine)
#include "tst_panelLayoutEngine.moc"
