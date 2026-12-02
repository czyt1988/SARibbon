#include <QtTest>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QMenu>
#include <QToolButton>
#include <QWidgetAction>
#include "SARibbonAccessoryBar.h"
#include "SARibbonButtonRow.h"
#include "SARibbonQuickAccessBar.h"
#include "SARibbonToolButton.h"

/**
 * @brief Tests for SARibbonButtonRow (plan 08 S2)
 * @details Covers the QToolBar API subset the customization system depends on,
 *          the SARibbonToolButton(SmallButton) view creation, QWidgetAction
 *          hosting (no button generated) and ActionChanged updates.
 */
namespace
{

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
    void testEmptyRowTakesNoSpace();
    void testQuickAccessAndAccessoryBar();
    void testRtlChildOrder();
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
    QAction* a1 = new QAction(QStringLiteral("A1"), &quick);
    QAction* a2 = new QAction(QStringLiteral("A2"), &quick);
    quick.addAction(a1);
    accessory.addAction(a2);
    QCOMPARE(quick.actions(), QList< QAction* >({ a1 }));
    QCOMPARE(accessory.actions(), QList< QAction* >({ a2 }));
    QVERIFY(qobject_cast< SARibbonButtonRow* >(&quick) != nullptr);
    QVERIFY(qobject_cast< SARibbonButtonRow* >(&accessory) != nullptr);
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

QTEST_MAIN(TestButtonRow)

#include "tst_buttonRow.moc"
