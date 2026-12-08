#include <QtTest>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QIcon>
#include <QLineEdit>
#include <QMenu>
#include <QPixmap>
#include <QToolButton>
#include <QWidgetAction>
#include "SARibbonAccessoryBar.h"
#include "SARibbonBar.h"
#include "SARibbonButtonRow.h"
#include "SARibbonQuickAccessBar.h"
#include "SARibbonToolButton.h"

/**
 * @brief Tests for SARibbonButtonRow (plan 08 S2)
 * @details Covers the QToolBar API subset the customization system depends on,
 *          the SARibbonToolButton(SmallButton) view creation, QWidgetAction
 *          hosting (no button generated), ActionChanged updates and the
 *          toolbar rendering default (icon only, caption when the command has
 *          no icon).
 */
namespace
{

QIcon makeTestIcon()
{
    QPixmap pixmap(16, 16);
    pixmap.fill(Qt::red);
    return QIcon(pixmap);
}

QList< int > widgetXsInActionOrder(SARibbonButtonRow* row)
{
    QList< int > xs;
    for (QAction* action : row->actions()) {
        if (QWidget* w = row->widgetForAction(action)) {
            xs.append(w->x());
        } else {
            xs.append(-1);
        }
    }
    return xs;
}

bool isStrictlyIncreasing(const QList< int >& xs)
{
    for (int i = 1; i < xs.count(); ++i) {
        if (xs.at(i) <= xs.at(i - 1)) {
            return false;
        }
    }
    return true;
}

}  // namespace

class TestButtonRow : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void testAppendOrder();
    void testInsertOrder();
    void testRemoveOrder();
    void testAddWidgetHostsWidgetWithoutButton();
    void testMoveKeepsCustomWidgetState();
    void testMenuActionPopupMode();
    void testActionChangedUpdatesButton();
    void testDefaultToolButtonStyle();
    void testStyleFollowsIconAvailability();
    void testExplicitStyleIsNotOverwritten();
    void testEmptyRowTakesNoSpace();
    void testQuickAccessAndAccessoryBar();
    void testIconSizeAppliesToCreatedButtons();
    void testRtlChildOrder();
    void testMinimumWidthWidgetIsNotClipped();
    void testTitleRowGrowsForTallWidget();
};

void TestButtonRow::testAppendOrder()
{
    SARibbonButtonRow row;
    row.resize(800, 30);
    QAction* a1 = new QAction(QStringLiteral("A1"), &row);
    QAction* a2 = new QAction(QStringLiteral("A2"), &row);
    QAction* a3 = new QAction(QStringLiteral("A3"), &row);
    row.addAction(a1);
    row.addActions({ a2, a3 });
    row.show();
    QApplication::processEvents();

    QCOMPARE(row.actions(), QList< QAction* >({ a1, a2, a3 }));
    QVERIFY(isStrictlyIncreasing(widgetXsInActionOrder(&row)));
    for (QAction* action : row.actions()) {
        QVERIFY(qobject_cast< SARibbonToolButton* >(row.widgetForAction(action)) != nullptr);
    }
    row.hide();
}

void TestButtonRow::testInsertOrder()
{
    SARibbonButtonRow row;
    row.resize(800, 30);
    QAction* a0 = new QAction(QStringLiteral("A0"), &row);
    QAction* a1 = new QAction(QStringLiteral("A1"), &row);
    QAction* a2 = new QAction(QStringLiteral("A2"), &row);
    QAction* a3 = new QAction(QStringLiteral("A3"), &row);
    row.addActions({ a0, a1, a2, a3 });
    QAction* a15 = new QAction(QStringLiteral("A15"), &row);
    row.insertAction(a3, a15);
    QAction* a05 = new QAction(QStringLiteral("A05"), &row);
    row.insertAction(a0, a05);
    row.show();
    QApplication::processEvents();

    QCOMPARE(row.actions(), QList< QAction* >({ a05, a0, a1, a2, a15, a3 }));
    QVERIFY(isStrictlyIncreasing(widgetXsInActionOrder(&row)));
    row.hide();
}

void TestButtonRow::testRemoveOrder()
{
    SARibbonButtonRow row;
    row.resize(800, 30);
    QAction* a0 = new QAction(QStringLiteral("A0"), &row);
    QAction* a1 = new QAction(QStringLiteral("A1"), &row);
    QAction* a2 = new QAction(QStringLiteral("A2"), &row);
    row.addActions({ a0, a1, a2 });
    row.show();
    QApplication::processEvents();
    row.removeAction(a1);
    QApplication::processEvents();

    QCOMPARE(row.actions(), QList< QAction* >({ a0, a2 }));
    QVERIFY(row.widgetForAction(a1) == nullptr);
    QVERIFY(isStrictlyIncreasing(widgetXsInActionOrder(&row)));
    row.hide();
}

void TestButtonRow::testAddWidgetHostsWidgetWithoutButton()
{
    SARibbonButtonRow row;
    row.resize(800, 30);
    QComboBox* combo = new QComboBox(&row);
    combo->addItems({ "x", "y", "z" });
    const int buttonsBefore = row.findChildren< SARibbonToolButton* >().size();
    QAction* widgetAction   = row.addWidget(combo);
    row.show();
    QApplication::processEvents();

    QVERIFY(widgetAction != nullptr);
    QVERIFY(qobject_cast< QWidgetAction* >(widgetAction) != nullptr);
    QCOMPARE(row.findChildren< SARibbonToolButton* >().size(), buttonsBefore);
    QCOMPARE(row.widgetForAction(widgetAction), static_cast< QWidget* >(combo));
    QCOMPARE(combo->currentIndex(), 0);
    row.hide();
}

void TestButtonRow::testMoveKeepsCustomWidgetState()
{
    // Moving a QWidgetAction is expressed as removeAction + addAction; the hosted
    // widget must keep its identity and state (GitHub #60 API conclusion).
    SARibbonButtonRow row;
    row.resize(900, 30);
    QAction* a1      = new QAction(QStringLiteral("A1"), &row);
    QComboBox* combo = new QComboBox(&row);
    combo->setObjectName(QStringLiteral("myCombo"));
    combo->addItems({ "x", "y", "z" });
    combo->setCurrentIndex(2);
    QAction* a3 = new QAction(QStringLiteral("A3"), &row);
    row.addAction(a1);
    QAction* wa = row.addWidget(combo);
    row.addAction(a3);
    row.show();
    QApplication::processEvents();
    QCOMPARE(row.actions(), QList< QAction* >({ a1, wa, a3 }));

    row.removeAction(wa);
    row.addAction(wa);
    QApplication::processEvents();
    QCOMPARE(row.actions(), QList< QAction* >({ a1, a3, wa }));
    QWidget* movedWidget = row.widgetForAction(wa);
    QVERIFY2(movedWidget != nullptr, "hosted widget missing after move");
    QCOMPARE(movedWidget->objectName(), QStringLiteral("myCombo"));
    QCOMPARE(qobject_cast< QComboBox* >(movedWidget)->currentIndex(), 2);
    row.hide();
}

void TestButtonRow::testMenuActionPopupMode()
{
    SARibbonButtonRow row;
    QMenu menu(&row);
    menu.addAction(QStringLiteral("Item"));
    QAction* menuAction = new QAction(QStringLiteral("Menu"), &row);
    menuAction->setMenu(&menu);
    row.addMenuAction(menuAction, QToolButton::MenuButtonPopup);
    row.show();
    QApplication::processEvents();

    QToolButton* button = qobject_cast< QToolButton* >(row.widgetForAction(menuAction));
    QVERIFY(button != nullptr);
    QCOMPARE(button->popupMode(), QToolButton::MenuButtonPopup);
    row.hide();
}

void TestButtonRow::testActionChangedUpdatesButton()
{
    SARibbonButtonRow row;
    QAction* action = new QAction(QStringLiteral("Before"), &row);
    row.addAction(action);
    QToolButton* button = qobject_cast< QToolButton* >(row.widgetForAction(action));
    QVERIFY(button != nullptr);
    QCOMPARE(button->text(), QStringLiteral("Before"));

    action->setText(QStringLiteral("After"));
    QCOMPARE(button->text(), QStringLiteral("After"));
    action->setEnabled(false);
    QVERIFY(!button->isEnabled());
    action->setCheckable(true);
    action->setChecked(true);
    QVERIFY(button->isCheckable());
    QVERIFY(button->isChecked());
}

void TestButtonRow::testDefaultToolButtonStyle()
{
    // The rows replaced the QToolBar containers, whose buttons rendered icon-only
    // (QToolBar default). A command without an icon keeps its caption instead of
    // painting a blank button.
    const QString longText = QStringLiteral("A very long caption that must not be laid out");
    SARibbonButtonRow row;
    QAction* iconAction = new QAction(makeTestIcon(), longText, &row);
    QAction* textAction = new QAction(longText, &row);
    row.addAction(iconAction);
    row.addAction(textAction);
    QToolButton* iconButton = qobject_cast< QToolButton* >(row.widgetForAction(iconAction));
    QToolButton* textButton = qobject_cast< QToolButton* >(row.widgetForAction(textAction));
    QVERIFY(iconButton != nullptr);
    QVERIFY(textButton != nullptr);
    QCOMPARE(iconButton->toolButtonStyle(), Qt::ToolButtonIconOnly);
    QCOMPARE(textButton->toolButtonStyle(), Qt::ToolButtonTextOnly);

    // icon-only really means the caption takes no layout space
    QVERIFY(iconButton->sizeHint().width() < textButton->sizeHint().width());
    const QSize hintWithLongText = iconButton->sizeHint();
    iconAction->setText(QStringLiteral("Changed caption"));
    QCOMPARE(iconButton->sizeHint(), hintWithLongText);
}

void TestButtonRow::testStyleFollowsIconAvailability()
{
    // A command may get its icon after it was added (theme reload, lazy icons),
    // so the row-managed style tracks the icon rather than freezing at creation.
    SARibbonButtonRow row;
    QAction* action = new QAction(QStringLiteral("A caption long enough to out-measure the icon"), &row);
    row.addAction(action);
    QToolButton* button = qobject_cast< QToolButton* >(row.widgetForAction(action));
    QVERIFY(button != nullptr);
    QCOMPARE(button->toolButtonStyle(), Qt::ToolButtonTextOnly);
    const int textOnlyWidth = button->sizeHint().width();

    action->setIcon(makeTestIcon());
    QCOMPARE(button->toolButtonStyle(), Qt::ToolButtonIconOnly);
    // the cached size hint must be dropped when the style flips
    QVERIFY(button->sizeHint().width() < textOnlyWidth);

    action->setIcon(QIcon());
    QCOMPARE(button->toolButtonStyle(), Qt::ToolButtonTextOnly);
    QCOMPARE(button->sizeHint().width(), textOnlyWidth);
}

void TestButtonRow::testExplicitStyleIsNotOverwritten()
{
    // An explicit style on the created view wins over the row default and
    // survives unrelated ActionChanged notifications.
    SARibbonButtonRow row;
    QAction* action = new QAction(QStringLiteral("Align"), &row);
    row.addAction(action);
    QToolButton* button = qobject_cast< QToolButton* >(row.widgetForAction(action));
    QVERIFY(button != nullptr);
    button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

    action->setText(QStringLiteral("Align (changed)"));
    QCOMPARE(button->toolButtonStyle(), Qt::ToolButtonTextBesideIcon);
    action->setIcon(makeTestIcon());
    QCOMPARE(button->toolButtonStyle(), Qt::ToolButtonTextBesideIcon);
}

void TestButtonRow::testEmptyRowTakesNoSpace()
{
    SARibbonButtonRow row;
    QCOMPARE(row.sizeHint().width(), 0);
    QCOMPARE(row.actions().size(), 0);
    QVERIFY(row.addSeparator() != nullptr);
    QCOMPARE(row.actions().size(), 1);
    QVERIFY(row.widgetForAction(row.actions().first()) != nullptr);
}

void TestButtonRow::testQuickAccessAndAccessoryBar()
{
    SARibbonQuickAccessBar quick;
    SARibbonAccessoryBar accessory;
    QAction* a1 = new QAction(makeTestIcon(), QStringLiteral("A1"), &quick);
    QAction* a2 = new QAction(makeTestIcon(), QStringLiteral("A2"), &quick);
    quick.addAction(a1);
    accessory.addAction(a2);
    QCOMPARE(quick.actions(), QList< QAction* >({ a1 }));
    QCOMPARE(accessory.actions(), QList< QAction* >({ a2 }));
    QVERIFY(qobject_cast< SARibbonButtonRow* >(&quick) != nullptr);
    QVERIFY(qobject_cast< SARibbonButtonRow* >(&accessory) != nullptr);
    // the two pre-placed rows inherit the toolbar rendering default
    QToolButton* quickButton     = qobject_cast< QToolButton* >(quick.widgetForAction(a1));
    QToolButton* accessoryButton = qobject_cast< QToolButton* >(accessory.widgetForAction(a2));
    QVERIFY(quickButton != nullptr);
    QVERIFY(accessoryButton != nullptr);
    QCOMPARE(quickButton->toolButtonStyle(), Qt::ToolButtonIconOnly);
    QCOMPARE(accessoryButton->toolButtonStyle(), Qt::ToolButtonIconOnly);
}

void TestButtonRow::testIconSizeAppliesToCreatedButtons()
{
    // QToolBar parity: the container's icon size reaches the buttons it creates.
    // The bar sets 22x22 on the quick access / accessory rows right after
    // constructing them, i.e. before any action arrives.
    SARibbonButtonRow row;
    row.setIconSize(QSize(22, 22));
    QAction* action = new QAction(makeTestIcon(), QStringLiteral("Save"), &row);
    row.addAction(action);
    QToolButton* button = qobject_cast< QToolButton* >(row.widgetForAction(action));
    QVERIFY(button != nullptr);
    QCOMPARE(button->iconSize(), QSize(22, 22));
    // icon-only: the hint is the icon plus the small padding, not the caption
    QVERIFY(button->sizeHint().width() >= 22);
    QVERIFY(button->sizeHint().width() <= 22 + 8);

    // a later icon-size change still reaches the existing entries
    row.setIconSize(QSize(16, 16));
    QCOMPARE(button->iconSize(), QSize(16, 16));
    QVERIFY(button->sizeHint().width() < 22 + 8);
}

void TestButtonRow::testRtlChildOrder()
{
    SARibbonButtonRow row;
    row.setLayoutDirection(Qt::RightToLeft);
    row.resize(300, 30);
    QAction* a1 = new QAction(QStringLiteral("One"), &row);
    QAction* a2 = new QAction(QStringLiteral("Two"), &row);
    row.addAction(a1);
    row.addAction(a2);
    row.show();
    QApplication::processEvents();

    QWidget* w1 = row.widgetForAction(a1);
    QWidget* w2 = row.widgetForAction(a2);
    QVERIFY(w1 && w2);
    // RTL mirrors the row: the first action sits on the visual right.
    QVERIFY(w1->x() > w2->x());
    QCOMPARE(w1->geometry().right(), row.width() - 1);

    // Runtime direction flip must re-lay the children, not only resize them.
    row.setLayoutDirection(Qt::LeftToRight);
    QApplication::processEvents();
    QVERIFY(w1->x() < w2->x());
    QCOMPARE(w1->geometry().left(), 0);
    row.hide();
    row.setLayoutDirection(Qt::LeftToRight);
}

void TestButtonRow::testMinimumWidthWidgetIsNotClipped()
{
    // A QLineEdit whose minimumWidth exceeds its sizeHint: the row must reserve
    // the effective (clamped) width, otherwise the widget overflows the row and
    // the title bar next to it clips the input's right border. This was the
    // High Contrast search-box defect.
    SARibbonButtonRow row;
    QAction* action = new QAction(QStringLiteral("Save"), &row);
    row.addAction(action);
    QLineEdit* edit = new QLineEdit(&row);
    edit->setMinimumWidth(200);
    row.addWidget(edit);
    QVERIFY(edit->sizeHint().width() < 200);

    QVERIFY2(row.sizeHint().width() >= 200, "row sizeHint must use the widget's effective width");
    row.resize(row.sizeHint().width(), 30);
    row.show();
    QApplication::processEvents();

    QVERIFY2(edit->width() >= 200, "hosted widget must keep its minimum width");
    QCOMPARE(edit->geometry().right(), row.width() - 1);
    row.hide();
}

void TestButtonRow::testTitleRowGrowsForTallWidget()
{
    // A taller-than-default title-row widget (High Contrast's 2px input frame)
    // must grow the title row instead of being squeezed by it. The adjustment is
    // automatic for every auto-sized title bar; an explicitly set height wins.
    SARibbonBar bar;
    bar.addCategoryPage(QStringLiteral("Main"));
    QLineEdit* edit = new QLineEdit();
    edit->setMinimumHeight(40);
    bar.quickAccessBar()->addWidget(edit);
    bar.updateRibbonGeometry();
    bar.resize(900, bar.height());
    bar.show();
    QApplication::processEvents();

    QVERIFY2(bar.titleBarHeight() >= 40, "title row must fit its tallest hosted widget");
    QVERIFY2(bar.quickAccessBar()->height() >= 40, "quick access row must not clip the widget");

    // A caller-fixed height is an explicit override and must not be inflated.
    bar.setTitleBarHeight(30);
    bar.updateRibbonGeometry();
    QCOMPARE(bar.titleBarHeight(), 30);
    bar.hide();
}

QTEST_MAIN(TestButtonRow)

#include "tst_buttonRow.moc"
