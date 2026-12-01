#include <QtTest>
#include <QApplication>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QFontMetrics>
#include <QSignalSpy>
#include "SARibbonParamGrid.h"
#include "SARibbonBar.h"
#include "SARibbonCategory.h"
#include "SARibbonContextCategory.h"
#include "SARibbonPanel.h"

namespace
{
// Combo box with a stable minimum width so the field column width is predictable
QComboBox* makeField(QWidget* parent, int minWidth = 90)
{
    QComboBox* c = new QComboBox(parent);
    c->setMinimumWidth(minWidth);
    c->addItem(QStringLiteral("item"));
    return c;
}

// Fill a grid with count rows, each row is "Row<i>" + combo
void addRows(SARibbonParamGrid& grid, int count)
{
    for (int i = 0; i < count; ++i) {
        grid.addRow(QStringLiteral("Row%1").arg(i), makeField(&grid));
    }
}

int expectedAutoLabelWidth(const QWidget& w, const QString& text)
{
    const int textW = QFontMetrics(w.font()).horizontalAdvance(text);
    return qBound(0, textW + 10, 200);
}
}  // namespace

class SARibbonParamGridTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void testAutoLabelColumnWidth();
    void testLabelSpacing();
    void testRowsDoNotStretchOutsidePanel();
    void testLabelColumnWidthOverride();
    void testLeadingAlignment();
    void testTrailingAlignment();
    void testBothSidesAlignment();
    void testBalancedFlow();
    void testColumnFirstFlow();
    void testSpanRowWidth();
    void testPerBlockLabelWidth();
    void testSpanRowGetsOwnFullWidthRow();
    void testNoVerticalOverlap();
    void testTextChangeRecomputesWidth();
    void testHeightDerivedBudgetWithoutPanel();
    void testRowBudgetFollowsPanel();
    void testContextCategoryInheritsRibbonStyle();
    void testRibbonStyleReappliedToExistingCategories();
    void testPanelDestructionWithGrid();
};

void SARibbonParamGridTest::testAutoLabelColumnWidth()
{
    SARibbonParamGrid grid;
    QComboBox* field = makeField(&grid);
    const int rowId = grid.addRow(QStringLiteral("Channel"), field);

    QVERIFY(rowId >= 1);
    QCOMPARE(grid.rowCount(), 1);
    QCOMPARE(grid.labelColumnWidth(), expectedAutoLabelWidth(grid, QStringLiteral("Channel")));

    // Short labels must not be padded up to a wide fixed column: the automatic width stays tight
    SARibbonParamGrid shortGrid;
    shortGrid.addRow(QStringLiteral("AB"), makeField(&shortGrid));
    QCOMPARE(shortGrid.labelColumnWidth(), expectedAutoLabelWidth(shortGrid, QStringLiteral("AB")));
    QVERIFY(shortGrid.labelColumnWidth() < 60);
}

void SARibbonParamGridTest::testLabelSpacing()
{
    SARibbonParamGrid grid;
    grid.setMaxRows(3);
    QComboBox* field = makeField(&grid);
    grid.addRow(QStringLiteral("Channel"), field);
    grid.resize(400, 60);

    const int before = field->x();
    QCOMPARE(grid.labelSpacing(), 4);
    grid.setLabelSpacing(20);
    QCOMPARE(grid.labelSpacing(), 20);
    QCOMPARE(field->x(), before + 16);
}

void SARibbonParamGridTest::testRowsDoNotStretchOutsidePanel()
{
    SARibbonParamGrid grid;
    grid.setMaxRows(0);
    QComboBox* field = makeField(&grid);
    grid.addRow(QStringLiteral("Row"), field);
    // A very tall grid outside a ribbon panel keeps the natural row height instead of stretching the row
    grid.resize(400, 300);
    QVERIFY(field->height() <= field->sizeHint().height() + 1);
    QVERIFY(field->height() < 100);
}

void SARibbonParamGridTest::testLabelColumnWidthOverride()
{
    SARibbonParamGrid grid;
    QComboBox* field = makeField(&grid);
    grid.addRow(QStringLiteral("Channel"), field);

    grid.setLabelColumnWidth(150);
    QCOMPARE(grid.labelColumnWidth(), 150);

    grid.setLabelColumnWidth(-1);
    QCOMPARE(grid.labelColumnWidth(), expectedAutoLabelWidth(grid, QStringLiteral("Channel")));

    // A longer label widens the automatic column, the clamp keeps it inside the configured range
    grid.setLabelColumnWidthRange(40, 120);
    grid.setRowText(1, QStringLiteral("A very very very long label text"));
    QCOMPARE(grid.labelColumnWidth(), 120);
}

void SARibbonParamGridTest::testLeadingAlignment()
{
    SARibbonParamGrid grid;
    grid.setMaxRows(3);
    QComboBox* a = makeField(&grid);
    QComboBox* b = makeField(&grid);
    grid.addRow(QStringLiteral("Channel"), a);
    grid.addRow(QStringLiteral("Resolution"), b);
    grid.resize(600, 80);

    QCOMPARE(a->x(), b->x());
    QCOMPARE(grid.leadingLabel(1)->x(), grid.leadingLabel(2)->x());
    QCOMPARE(grid.leadingLabel(1)->width(), grid.labelColumnWidth());
    QVERIFY(a->x() > grid.leadingLabel(1)->x());
}

void SARibbonParamGridTest::testTrailingAlignment()
{
    SARibbonParamGrid grid;
    grid.setMaxRows(3);
    QDoubleSpinBox* spin = new QDoubleSpinBox(&grid);
    spin->setMinimumWidth(90);
    spin->setSuffix(QStringLiteral(" Hz"));
    grid.addRow(spin, SARibbonParamGrid::LabelTrailing, QString(), QStringLiteral("Hz"));
    grid.resize(400, 40);

    QCOMPARE(grid.labelColumnWidth(), 0);
    QCOMPARE(spin->x(), 0);
    QLabel* trailing = grid.trailingLabel(1);
    QVERIFY(trailing != nullptr);
    QVERIFY(!trailing->isHidden());
    QCOMPARE(trailing->x(), spin->x() + spin->width() + 4);
}

void SARibbonParamGridTest::testBothSidesAlignment()
{
    SARibbonParamGrid grid;
    grid.setMaxRows(3);
    QDoubleSpinBox* spin = new QDoubleSpinBox(&grid);
    spin->setMinimumWidth(90);
    grid.addRow(QStringLiteral("Window"), spin, QStringLiteral("ms"));
    grid.resize(400, 40);

    QVERIFY(grid.labelColumnWidth() > 0);
    QCOMPARE(spin->x(), grid.leadingLabel(1)->x() + grid.leadingLabel(1)->width() + 4);
    QCOMPARE(grid.trailingLabel(1)->x(), spin->x() + spin->width() + 4);
    // Leading and trailing columns are sized independently from their own texts
    QCOMPARE(grid.trailingLabel(1)->width(), expectedAutoLabelWidth(grid, QStringLiteral("ms")));
}

void SARibbonParamGridTest::testBalancedFlow()
{
    SARibbonParamGrid grid;
    grid.setMaxRows(3);
    addRows(grid, 4);
    grid.resize(800, 80);

    QCOMPARE(grid.currentColumns(), 2);
    QCOMPARE(grid.currentRows(), 2);

    QWidget* r1 = grid.fieldAt(1);
    QWidget* r2 = grid.fieldAt(2);
    QWidget* r3 = grid.fieldAt(3);
    QWidget* r4 = grid.fieldAt(4);
    QCOMPARE(r1->x(), r2->x());
    QCOMPARE(r3->x(), r4->x());
    QVERIFY(r1->x() != r3->x());
}

void SARibbonParamGridTest::testColumnFirstFlow()
{
    SARibbonParamGrid grid;
    grid.setMaxRows(3);
    grid.setFlowPolicy(SARibbonParamGrid::ColumnFirstFlow);
    addRows(grid, 4);
    grid.resize(800, 80);

    QCOMPARE(grid.currentColumns(), 2);
    QCOMPARE(grid.currentRows(), 3);
    QCOMPARE(grid.fieldAt(1)->x(), grid.fieldAt(2)->x());
    QCOMPARE(grid.fieldAt(2)->x(), grid.fieldAt(3)->x());
    QVERIFY(grid.fieldAt(4)->x() != grid.fieldAt(3)->x());
}

void SARibbonParamGridTest::testSpanRowWidth()
{
    SARibbonParamGrid grid;
    grid.setMaxRows(3);
    QLabel* hint = new QLabel(QStringLiteral("delta f = 12.5 Hz"), &grid);
    grid.addSpanRow(hint);
    grid.resize(400, 40);

    // A grid with only a span row is a single block sized by the span content
    QCOMPARE(grid.currentColumns(), 1);
    QCOMPARE(hint->width(), grid.sizeHint().width());
}

void SARibbonParamGridTest::testPerBlockLabelWidth()
{
    SARibbonParamGrid grid;
    grid.setMaxRows(2);
    grid.addRow(QStringLiteral("A"), makeField(&grid));
    grid.addRow(QStringLiteral("B"), makeField(&grid));
    grid.addRow(QStringLiteral("Amplitude"), makeField(&grid));
    grid.addRow(QStringLiteral("Resolution"), makeField(&grid));
    grid.resize(900, 80);

    QCOMPARE(grid.currentColumns(), 2);
    // Block 1 keeps the tight width of its own short labels, it is not padded by block 2's long label
    const int shortWidth =
        qMax(expectedAutoLabelWidth(grid, QStringLiteral("A")), expectedAutoLabelWidth(grid, QStringLiteral("B")));
    QCOMPARE(grid.fieldAt(1)->x(), shortWidth + 4);
    QCOMPARE(grid.fieldAt(2)->x(), shortWidth + 4);
    QVERIFY(grid.fieldAt(3)->x() > grid.fieldAt(1)->x());
}

void SARibbonParamGridTest::testSpanRowGetsOwnFullWidthRow()
{
    SARibbonParamGrid grid;
    grid.setMaxRows(3);
    addRows(grid, 3);
    QLabel* hint = new QLabel(QStringLiteral("delta f = 10.0 Hz"), &grid);
    grid.addSpanRow(hint);
    grid.resize(900, 120);

    // A span row takes part in the row distribution like an ordinary row: 4 rows over a budget of 3
    // split into 2 + 2, so the hint sits in the second block, second row, spanning that block only
    QCOMPARE(grid.currentColumns(), 2);
    QCOMPARE(grid.currentRows(), 2);
    QVERIFY(hint->x() > grid.fieldAt(1)->x());
    QVERIFY(hint->width() < grid.sizeHint().width());
    QVERIFY(hint->y() > grid.fieldAt(3)->y());
}

void SARibbonParamGridTest::testNoVerticalOverlap()
{
    SARibbonParamGrid grid;
    grid.setMaxRows(2);
    addRows(grid, 4);
    grid.resize(800, 90);

    QCOMPARE(grid.currentColumns(), 2);
    QCOMPARE(grid.currentRows(), 2);
    QWidget* row1 = grid.fieldAt(1);
    QWidget* row2 = grid.fieldAt(2);
    QWidget* row3 = grid.fieldAt(3);
    QWidget* row4 = grid.fieldAt(4);
    QVERIFY(row1->y() + row1->height() <= row2->y());
    QVERIFY(row3->y() + row3->height() <= row4->y());
    QVERIFY(row1->height() > 0);
}

void SARibbonParamGridTest::testTextChangeRecomputesWidth()
{
    SARibbonParamGrid grid;
    grid.setMaxRows(3);
    const int rowId = grid.addRow(QStringLiteral("A"), makeField(&grid));
    const int before = grid.labelColumnWidth();
    grid.setRowText(rowId, QStringLiteral("Channel name"));
    const int after = grid.labelColumnWidth();
    QVERIFY(after >= before);
    QCOMPARE(after, expectedAutoLabelWidth(grid, QStringLiteral("Channel name")));
}

void SARibbonParamGridTest::testHeightDerivedBudgetWithoutPanel()
{
    SARibbonParamGrid grid;
    grid.setMaxRows(0);
    addRows(grid, 4);
    grid.resize(800, 300);
    QVERIFY(grid.currentColumns() >= 1);
    QVERIFY(grid.currentRows() >= 1);
}

void SARibbonParamGridTest::testRowBudgetFollowsPanel()
{
    SARibbonBar bar;
    SARibbonCategory* category = bar.addCategoryPage(QStringLiteral("Main"));
    QVERIFY(category != nullptr);
    SARibbonPanel* panel = category->addPanel(QStringLiteral("Spectrum"));
    QVERIFY(panel != nullptr);

    SARibbonParamGrid* grid = new SARibbonParamGrid(panel);
    for (int i = 0; i < 4; ++i) {
        grid->addRow(QStringLiteral("Row%1").arg(i), makeField(grid));
    }
    panel->addLargeWidget(grid);

    // Three-row mode: 4 rows spread over two blocks of two
    bar.setRibbonStyle(SARibbonBar::RibbonStyleLooseThreeRow);
    QCoreApplication::processEvents();
    QCOMPARE(grid->currentRows(), 2);
    QCOMPARE(grid->currentColumns(), 2);

    // Two-row mode: same 2 + 2 layout
    bar.setRibbonStyle(SARibbonBar::RibbonStyleLooseTwoRow);
    QCoreApplication::processEvents();
    QCOMPARE(grid->currentRows(), 2);
    QCOMPARE(grid->currentColumns(), 2);

    // Single-row mode: one row per block, so four blocks
    bar.setRibbonStyle(SARibbonBar::RibbonStyleLooseSingleRow);
    QCoreApplication::processEvents();
    QCOMPARE(grid->currentRows(), 1);
    QCOMPARE(grid->currentColumns(), 4);
}

void SARibbonParamGridTest::testContextCategoryInheritsRibbonStyle()
{
    // Plugins add their context tabs after the host already applied the ribbon style. Those pages must
    // inherit the row mode and the word-wrap state instead of keeping the category defaults
    SARibbonBar bar;
    bar.setRibbonStyle(SARibbonBar::RibbonStyleCompactTwoRow);

    SARibbonContextCategory* context = bar.addContextCategory(QStringLiteral("Context"));
    QVERIFY(context != nullptr);
    SARibbonCategory* page = context->addCategoryPage(QStringLiteral("Analysis"));
    QVERIFY(page != nullptr);

    QCOMPARE(page->panelLayoutMode(), SARibbonPanel::TwoRowMode);
    QVERIFY(!page->isEnableWordWrap());
    QVERIFY(!page->isEnableShowPanelTitle());
}

void SARibbonParamGridTest::testRibbonStyleReappliedToExistingCategories()
{
    // Setting the style again with the same value must still push the state to categories that were created
    // while the bar-level property already equalled the target value
    SARibbonBar bar;
    SARibbonContextCategory* context = bar.addContextCategory(QStringLiteral("Context"));
    QVERIFY(context != nullptr);
    SARibbonCategory* page = context->addCategoryPage(QStringLiteral("Analysis"));
    QVERIFY(page != nullptr);
    QCOMPARE(page->panelLayoutMode(), SARibbonPanel::ThreeRowMode);

    const SARibbonBar::RibbonStyles twoRow = SARibbonBar::RibbonStyleCompactTwoRow;
    bar.setRibbonStyle(twoRow);
    QCOMPARE(page->panelLayoutMode(), SARibbonPanel::TwoRowMode);
    // Applying the very same style a second time must keep the category in sync as well
    bar.setRibbonStyle(twoRow);
    QCOMPARE(page->panelLayoutMode(), SARibbonPanel::TwoRowMode);
    QVERIFY(!page->isEnableWordWrap());
}

void SARibbonParamGridTest::testPanelDestructionWithGrid()
{
    // 退出崩溃回归：SARibbonPanel 的 PrivateData 是成员，先于子控件释放；而 SARibbonPanelLayout
    // 析构时 QWidgetAction::releaseWidget() 会把网格 setParent(nullptr)，Qt 随之派发 StyleChange。
    // 网格若在那个窗口里回查 panel->panelLayout() 去刷尺寸缓存，读到的就是已释放的 PrivateData，
    // 表现为退出程序时崩在 SARibbonPanel::PrivateData::panelLayout()（Debug 下指针为 0xDD...）。
    SARibbonPanel* panel      = new SARibbonPanel(QStringLiteral("Params"));
    // 丝带实际运行时会带主题样式表（SARibbonThemeManager），子控件因此继承 QStyleSheetStyle；
    // 被 releaseWidget 摘成顶层窗口时样式会变回去，Qt 正是借此派发 StyleChange。这里显式铺一层样式，
    // 让用例覆盖到「析构期 StyleChange 回调」这条真实路径
    panel->setStyleSheet(QStringLiteral("QWidget { color: #123456; }"));
    SARibbonParamGrid* grid   = new SARibbonParamGrid(panel);
    // 四行参数在 3 行模式下会分成两个列块；面板 PrivateData 释放后行预算取不到，列块划分随之变化，
    // 网格重算出的总宽与上次通知值不同 —— 崩溃正是发生在「总宽变了就去清面板的 sizeHint 缓存」这一步
    for (int i = 0; i < 4; ++i) {
        grid->addRow(QStringLiteral("Row%1").arg(i), makeField(grid));
    }
    panel->addLargeWidget(grid);
    // 真实运行时网格由 showEvent / LayoutRequest 自动挂到面板；这里直接调用公开接口把状态摆好，
    // 并完成一次列宽通知（此时面板还活着，回调是安全的）
    grid->attachToPanel(panel);
    panel->resize(420, 140);
    QVERIFY(panel->layout() != nullptr);
    panel->layout()->setGeometry(QRect(0, 0, 420, 140));
    panel->layout()->activate();
    QCoreApplication::processEvents();

    delete panel;  // 修复前：这里访问违例，进程直接退出
    QVERIFY(true);
}

QTEST_MAIN(SARibbonParamGridTest)
#include "SARibbonParamGridTest.moc"