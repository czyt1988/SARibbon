#include <QtTest>
#include <QAction>
#include <QApplication>
#include <QHash>
#include <QLineEdit>
#include <QRegularExpression>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <memory>
#include "SARibbonAccessoryBar.h"
#include "SARibbonApplicationButton.h"
#include "SARibbonBar.h"
#include "SARibbonCategory.h"
#include "SARibbonMainWindow.h"
#include "SARibbonPanel.h"
#include "SARibbonQuickAccessBar.h"

namespace
{
QStringList sortedList(const QStringList& texts)
{
    QStringList out = texts;
    out.sort();
    return out;
}

QStringList rootTips()
{
    return sortedList({ QStringLiteral("1"), QStringLiteral("2"), QStringLiteral("3"), QStringLiteral("A"),
                        QStringLiteral("F"), QStringLiteral("HI"), QStringLiteral("HM"), QStringLiteral("VW") });
}

QStringList commandTips()
{
    return sortedList({ QStringLiteral("X"),   QStringLiteral("E"),  QStringLiteral("M"),  QStringLiteral("FP"),
                        QStringLiteral("FF"),  QStringLiteral("FS"), QStringLiteral("SF"), QStringLiteral("SO"),
                        QStringLiteral("TI"),  QStringLiteral("TX"), QStringLiteral("AG"), QStringLiteral("AY"),
                        QStringLiteral("AF"),  QStringLiteral("AA"), QStringLiteral("PDF"), QStringLiteral("PNG") });
}

QStringList familyF()
{
    return sortedList({ QStringLiteral("FF"), QStringLiteral("FP"), QStringLiteral("FS") });
}

QStringList familyS()
{
    return sortedList({ QStringLiteral("SF"), QStringLiteral("SO") });
}

QStringList familyT()
{
    return sortedList({ QStringLiteral("TI"), QStringLiteral("TX") });
}

QStringList familyA()
{
    return sortedList(
        { QStringLiteral("AA"), QStringLiteral("AF"), QStringLiteral("AG"), QStringLiteral("AY") });
}

QStringList familyP()
{
    return sortedList({ QStringLiteral("PDF"), QStringLiteral("PNG") });
}

struct CommandCase
{
    QString tip;
    QString targetText;
    QVector< int > keys;
    QVector< QStringList > filters;  ///< Visible badges after each key except the final one

    CommandCase(const QString& tipText,
                const QString& target,
                const QVector< int >& keySequence,
                const QVector< QStringList >& visibleAfterKeys)
        : tip(tipText), targetText(target), keys(keySequence), filters(visibleAfterKeys)
    {
    }
};

CommandCase singleKeyCase(const QString& tip, const QString& target, int key)
{
    return CommandCase(tip, target, QVector< int >{ key }, QVector< QStringList >{});
}

CommandCase twoKeyCase(const QString& tip,
                       const QString& target,
                       int first,
                       int second,
                       const QStringList& afterFirst)
{
    return CommandCase(tip, target, QVector< int >{ first, second }, QVector< QStringList >{ afterFirst });
}

CommandCase threeKeyCase(const QString& tip,
                         const QString& target,
                         int first,
                         int second,
                         int third,
                         const QStringList& afterFirst,
                         const QStringList& afterSecond)
{
    return CommandCase(tip,
                       target,
                       QVector< int >{ first, second, third },
                       QVector< QStringList >{ afterFirst, afterSecond });
}

/**
 * Minimal SARibbonMainWindow fixture for multi-letter Key Tips.
 *
 * Root: app button F, tabs HM/HI/VW, accessory A, QAT auto numbers 1-3.
 * Home command layer: prefix-free WPS-style mix of singles X/E/M,
 * doubles FP/FF/FS/SF/SO/TI/TX/AG/AY/AF/AA and triples PDF/PNG.
 */
struct MultiLetterFixture
{
    std::unique_ptr< SARibbonMainWindow > window;
    SARibbonBar* bar { nullptr };
    SARibbonCategory* home { nullptr };
    QLineEdit* editor { nullptr };
    QAction* help { nullptr };
    QHash< QString, QAction* > tipActions;  ///< Normalised tip -> action
    QHash< QString, int > hits;             ///< Action text -> triggered count

    MultiLetterFixture()
    {
        window.reset(new SARibbonMainWindow);
        window->resize(1800, 560);
        bar = window->ribbonBar();
        bar->setRibbonStyle(SARibbonBar::RibbonStyleLooseThreeRow);
        bar->setPanelCompressionEnabled(false);

        auto* appButton = new SARibbonApplicationButton(window.get());
        appButton->setText(QStringLiteral("File"));
        bar->setApplicationButton(appButton);
        bar->setApplicationButtonKeyTip(QStringLiteral("F"));

        home = bar->addCategoryPage(QStringLiteral("Home"));
        SARibbonCategory* insert = bar->addCategoryPage(QStringLiteral("Insert"));
        SARibbonCategory* view   = bar->addCategoryPage(QStringLiteral("View"));
        home->setKeyTip(QStringLiteral("HM"));
        insert->setKeyTip(QStringLiteral("HI"));
        view->setKeyTip(QStringLiteral("VW"));

        SARibbonPanel* clipboard = home->addPanel(QStringLiteral("Clipboard"));
        addCommand(clipboard, QStringLiteral("X"), QStringLiteral("Cut"));
        addCommand(clipboard, QStringLiteral("E"), QStringLiteral("Edit Shape"));
        addCommand(clipboard, QStringLiteral("M"), QStringLiteral("Merge Shapes"));
        addCommand(clipboard, QStringLiteral("FP"), QStringLiteral("Format Painter"));
        addCommand(clipboard, QStringLiteral("FF"), QStringLiteral("Font Fill"));
        addCommand(clipboard, QStringLiteral("FS"), QStringLiteral("Font Size"));

        SARibbonPanel* format = home->addPanel(QStringLiteral("Format"));
        addCommand(format, QStringLiteral("SF"), QStringLiteral("Shape Fill"));
        addCommand(format, QStringLiteral("SO"), QStringLiteral("Shape Outline"));
        addCommand(format, QStringLiteral("TI"), QStringLiteral("Text Fill"));
        addCommand(format, QStringLiteral("TX"), QStringLiteral("Text Effect"));
        addCommand(format, QStringLiteral("AG"), QStringLiteral("Align Group"));
        addCommand(format, QStringLiteral("AY"), QStringLiteral("Arrange Y"));
        addCommand(format, QStringLiteral("AF"), QStringLiteral("Arrange F"));
        addCommand(format, QStringLiteral("AA"), QStringLiteral("Arrange A"));

        SARibbonPanel* exportPanel = home->addPanel(QStringLiteral("Export"));
        addCommand(exportPanel, QStringLiteral("PDF"), QStringLiteral("Export PDF"));
        addCommand(exportPanel, QStringLiteral("PNG"), QStringLiteral("Export PNG"));

        QAction* qatSave = new QAction(QStringLiteral("Save"), window.get());
        qatSave->setObjectName(QStringLiteral("actQatSave"));
        QAction* qatUndo = new QAction(QStringLiteral("Undo"), window.get());
        qatUndo->setObjectName(QStringLiteral("actQatUndo"));
        QAction* qatRedo = new QAction(QStringLiteral("Redo"), window.get());
        qatRedo->setObjectName(QStringLiteral("actQatRedo"));
        qatRedo->setEnabled(false);
        bar->quickAccessBar()->addAction(qatSave);
        bar->quickAccessBar()->addAction(qatUndo);
        bar->quickAccessBar()->addAction(qatRedo);

        help = new QAction(QStringLiteral("Help"), window.get());
        help->setObjectName(QStringLiteral("actHelp"));
        bar->accessoryBar()->addAction(help);
        QVERIFY(bar->setActionKeyTip(help, QStringLiteral("A")));

        editor = new QLineEdit(window.get());
        window->setCentralWidget(editor);

        window->show();
        QVERIFY(QTest::qWaitForWindowExposed(window.get()));
        window->activateWindow();
        QApplication::setActiveWindow(window.get());
        QTest::qWait(40);
        QCoreApplication::processEvents();
    }

    ~MultiLetterFixture()
    {
        window.reset();
        QCoreApplication::processEvents();
    }

    void addCommand(SARibbonPanel* panel, const QString& tip, const QString& text)
    {
        QAction* act = new QAction(text, window.get());
        act->setObjectName(QStringLiteral("act_") + text);
        panel->addSmallAction(act);
        // Deliberately pass lower-case labels: the bar must normalise them.
        QVERIFY(bar->setActionKeyTip(act, tip.toLower()));
        tipActions.insert(tip.toUpper(), act);
        QObject::connect(act, &QAction::triggered, window.get(), [ this, text ]() { ++hits[ text ]; });
    }

    QWidget* overlay() const
    {
        return window ? window->findChild< QWidget* >(QStringLiteral("SARibbonKeyTipOverlay")) : nullptr;
    }

    bool overlayVisible() const
    {
        QWidget* o = overlay();
        return o && o->isVisible();
    }

    QVariantList model() const
    {
        QWidget* o = overlay();
        return o ? o->property("keyTipModel").toList() : QVariantList();
    }

    QStringList texts() const
    {
        QStringList out;
        for (const QVariant& v : model()) {
            out.append(v.toMap().value(QStringLiteral("text")).toString());
        }
        return out;
    }

    QStringList sortedTexts() const
    {
        return sortedList(texts());
    }

    QVariantMap modelForText(const QString& text) const
    {
        for (const QVariant& v : model()) {
            const QVariantMap m = v.toMap();
            if (m.value(QStringLiteral("text")).toString() == text) {
                return m;
            }
        }
        return QVariantMap();
    }

    bool hasBadge(const QString& text) const
    {
        return !modelForText(text).isEmpty();
    }

    int hit(const QString& actionText) const
    {
        return hits.value(actionText, 0);
    }

    int totalHits() const
    {
        int total = 0;
        for (auto it = hits.cbegin(); it != hits.cend(); ++it) {
            total += it.value();
        }
        return total;
    }

    void pressAlt()
    {
        QTest::keyPress(window.get(), Qt::Key_Alt);
        QCoreApplication::processEvents();
    }

    void releaseAlt()
    {
        QTest::keyRelease(window.get(), Qt::Key_Alt);
        QCoreApplication::processEvents();
    }

    void enterRoot()
    {
        pressAlt();
        releaseAlt();
    }

    void typeKey(int key, Qt::KeyboardModifiers mods = Qt::NoModifier)
    {
        QTest::keyClick(window.get(), static_cast< Qt::Key >(key), mods);
        QCoreApplication::processEvents();
    }

    // Root badges -> H -> M -> Home command badges.
    void openHomeCommands()
    {
        enterRoot();
        QVERIFY(bar->isKeyTipsActive());
        typeKey(Qt::Key_H);
        QVERIFY(bar->isKeyTipsActive());
        typeKey(Qt::Key_M);
        QVERIFY(bar->isKeyTipsActive());
        QCOMPARE(bar->currentIndex(), 0);
        QCOMPARE(sortedTexts(), commandTips());
    }
};
}  // namespace

class SARibbonKeyTipMultiLetterTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void rootTabsAndCommandFlow();
    void mixedSingleAndDoubleLetterActivation();
    void threeLetterPdfAndPngActivation();
    void backspaceEscAndAltCancel();
    void directAltFirstKeyThenContinue();
    void wpsStylePrefixConflictStillRejected();
};

void SARibbonKeyTipMultiLetterTest::rootTabsAndCommandFlow()
{
    MultiLetterFixture f;
    QVERIFY(f.bar->isKeyTipsEnabled());
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.bar->isMinimumMode());

    f.enterRoot();
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(f.overlayVisible());
    QCOMPARE(f.sortedTexts(), rootTips());

    // Root first key H filters to the two H-prefixed two-letter tabs only.
    f.typeKey(Qt::Key_H);
    QVERIFY(f.bar->isKeyTipsActive());
    QCOMPARE(f.sortedTexts(), sortedList({ QStringLiteral("HI"), QStringLiteral("HM") }));
    QCOMPARE(f.totalHits(), 0);
    QVERIFY(f.editor->text().isEmpty());

    // M completes HM and opens Home; badges are now the mixed command layer.
    f.typeKey(Qt::Key_M);
    QVERIFY(f.bar->isKeyTipsActive());
    QCOMPARE(f.bar->currentIndex(), 0);
    QCOMPARE(f.sortedTexts(), commandTips());
    QVERIFY(f.hasBadge(QStringLiteral("X")));
    QVERIFY(f.hasBadge(QStringLiteral("E")));
    QVERIFY(f.hasBadge(QStringLiteral("M")));
    QVERIFY(f.hasBadge(QStringLiteral("FP")));
    QVERIFY(f.hasBadge(QStringLiteral("TI")));
    QVERIFY(f.hasBadge(QStringLiteral("PDF")));
    QCOMPARE(f.totalHits(), 0);

    // First F keeps only the F family; labels stay complete ("FP", not "P").
    f.typeKey(Qt::Key_F);
    QVERIFY(f.bar->isKeyTipsActive());
    QCOMPARE(f.sortedTexts(), familyF());
    QVERIFY(f.hasBadge(QStringLiteral("FF")));
    QVERIFY(f.hasBadge(QStringLiteral("FP")));
    QVERIFY(f.hasBadge(QStringLiteral("FS")));
    QVERIFY(!f.hasBadge(QStringLiteral("F")));
    QVERIFY(!f.hasBadge(QStringLiteral("P")));
    QCOMPARE(f.totalHits(), 0);

    // Second key P triggers only Format Painter (FP) and exits the mode.
    f.typeKey(Qt::Key_P);
    QCOMPARE(f.hit(QStringLiteral("Format Painter")), 1);
    QCOMPARE(f.totalHits(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.overlayVisible());
    QVERIFY(f.editor->text().isEmpty());
}

void SARibbonKeyTipMultiLetterTest::mixedSingleAndDoubleLetterActivation()
{
    MultiLetterFixture f;
    QVector< CommandCase > cases;
    cases.append(singleKeyCase(QStringLiteral("X"), QStringLiteral("Cut"), Qt::Key_X));
    cases.append(singleKeyCase(QStringLiteral("E"), QStringLiteral("Edit Shape"), Qt::Key_E));
    cases.append(singleKeyCase(QStringLiteral("M"), QStringLiteral("Merge Shapes"), Qt::Key_M));
    cases.append(
        twoKeyCase(QStringLiteral("FP"), QStringLiteral("Format Painter"), Qt::Key_F, Qt::Key_P, familyF()));
    cases.append(twoKeyCase(QStringLiteral("FF"), QStringLiteral("Font Fill"), Qt::Key_F, Qt::Key_F, familyF()));
    cases.append(twoKeyCase(QStringLiteral("FS"), QStringLiteral("Font Size"), Qt::Key_F, Qt::Key_S, familyF()));
    cases.append(twoKeyCase(QStringLiteral("SF"), QStringLiteral("Shape Fill"), Qt::Key_S, Qt::Key_F, familyS()));
    cases.append(
        twoKeyCase(QStringLiteral("SO"), QStringLiteral("Shape Outline"), Qt::Key_S, Qt::Key_O, familyS()));
    cases.append(twoKeyCase(QStringLiteral("TI"), QStringLiteral("Text Fill"), Qt::Key_T, Qt::Key_I, familyT()));
    cases.append(
        twoKeyCase(QStringLiteral("TX"), QStringLiteral("Text Effect"), Qt::Key_T, Qt::Key_X, familyT()));
    cases.append(
        twoKeyCase(QStringLiteral("AG"), QStringLiteral("Align Group"), Qt::Key_A, Qt::Key_G, familyA()));
    cases.append(
        twoKeyCase(QStringLiteral("AY"), QStringLiteral("Arrange Y"), Qt::Key_A, Qt::Key_Y, familyA()));
    cases.append(
        twoKeyCase(QStringLiteral("AF"), QStringLiteral("Arrange F"), Qt::Key_A, Qt::Key_F, familyA()));
    cases.append(
        twoKeyCase(QStringLiteral("AA"), QStringLiteral("Arrange A"), Qt::Key_A, Qt::Key_A, familyA()));

    for (const CommandCase& c : cases) {
        f.openHomeCommands();
        const int beforeTotal = f.totalHits();
        for (int i = 0; i < c.keys.size(); ++i) {
            f.typeKey(c.keys.at(i));
            if (i + 1 < c.keys.size()) {
                QVERIFY2(f.bar->isKeyTipsActive(), qPrintable(c.tip));
                QCOMPARE(f.sortedTexts(), c.filters.at(i));
                QVERIFY2(f.hasBadge(c.tip), qPrintable(c.tip));
            }
        }
        QCOMPARE(f.hit(c.targetText), 1);
        QCOMPARE(f.totalHits(), beforeTotal + 1);
        QVERIFY2(!f.bar->isKeyTipsActive(), qPrintable(c.tip));
        QVERIFY(!f.overlayVisible());
    }
}

void SARibbonKeyTipMultiLetterTest::threeLetterPdfAndPngActivation()
{
    MultiLetterFixture f;
    QVector< CommandCase > cases;
    cases.append(threeKeyCase(QStringLiteral("PDF"),
                              QStringLiteral("Export PDF"),
                              Qt::Key_P,
                              Qt::Key_D,
                              Qt::Key_F,
                              familyP(),
                              sortedList({ QStringLiteral("PDF") })));
    cases.append(threeKeyCase(QStringLiteral("PNG"),
                              QStringLiteral("Export PNG"),
                              Qt::Key_P,
                              Qt::Key_N,
                              Qt::Key_G,
                              familyP(),
                              sortedList({ QStringLiteral("PNG") })));

    for (const CommandCase& c : cases) {
        f.openHomeCommands();
        const int beforeTotal = f.totalHits();
        for (int i = 0; i < c.keys.size(); ++i) {
            f.typeKey(c.keys.at(i));
            if (i + 1 < c.keys.size()) {
                QVERIFY2(f.bar->isKeyTipsActive(), qPrintable(c.tip));
                QCOMPARE(f.sortedTexts(), c.filters.at(i));
                QVERIFY2(f.hasBadge(c.tip), qPrintable(c.tip));
            }
        }
        QCOMPARE(f.hit(c.targetText), 1);
        QCOMPARE(f.totalHits(), beforeTotal + 1);
        QVERIFY2(!f.bar->isKeyTipsActive(), qPrintable(c.tip));
        QVERIFY(!f.overlayVisible());
    }
}

void SARibbonKeyTipMultiLetterTest::backspaceEscAndAltCancel()
{
    MultiLetterFixture f;

    // Root prefix: Backspace clears it and restores every root badge.
    f.enterRoot();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_H);
    QCOMPARE(f.sortedTexts(), sortedList({ QStringLiteral("HI"), QStringLiteral("HM") }));
    f.typeKey(Qt::Key_Backspace);
    QVERIFY(f.bar->isKeyTipsActive());
    QCOMPARE(f.sortedTexts(), rootTips());
    QCOMPARE(f.bar->currentIndex(), 0);

    // Escape at the root with a live prefix only clears the prefix.
    f.typeKey(Qt::Key_H);
    QCOMPARE(f.sortedTexts(), sortedList({ QStringLiteral("HI"), QStringLiteral("HM") }));
    f.typeKey(Qt::Key_Escape);
    QVERIFY(f.bar->isKeyTipsActive());
    QCOMPARE(f.sortedTexts(), rootTips());
    f.typeKey(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.overlayVisible());
    QCOMPARE(f.totalHits(), 0);

    // Command layer: Backspace removes one prefix character at a time.
    f.enterRoot();
    f.typeKey(Qt::Key_H);
    f.typeKey(Qt::Key_M);
    QVERIFY(f.bar->isKeyTipsActive());
    QCOMPARE(f.sortedTexts(), commandTips());
    f.typeKey(Qt::Key_T);
    QCOMPARE(f.sortedTexts(), familyT());
    f.typeKey(Qt::Key_Backspace);
    QCOMPARE(f.sortedTexts(), commandTips());
    f.typeKey(Qt::Key_T);
    QCOMPARE(f.sortedTexts(), familyT());

    // An unmatched second key is ignored by the prefix state: T stays active.
    f.typeKey(Qt::Key_P);
    QVERIFY(f.bar->isKeyTipsActive());
    QCOMPARE(f.sortedTexts(), familyT());
    QCOMPARE(f.totalHits(), 0);
    f.typeKey(Qt::Key_Backspace);
    QCOMPARE(f.sortedTexts(), commandTips());

    // Esc: first clears the prefix, then pops to the root, then exits the root.
    f.typeKey(Qt::Key_P);
    QCOMPARE(f.sortedTexts(), familyP());
    f.typeKey(Qt::Key_Escape);
    QVERIFY(f.bar->isKeyTipsActive());
    QCOMPARE(f.sortedTexts(), commandTips());
    f.typeKey(Qt::Key_Escape);
    QVERIFY(f.bar->isKeyTipsActive());
    QCOMPARE(f.sortedTexts(), rootTips());
    QCOMPARE(f.totalHits(), 0);
    f.typeKey(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.overlayVisible());

    // Alt cancels a live command prefix; its release must not re-enter.
    f.enterRoot();
    f.typeKey(Qt::Key_H);
    f.typeKey(Qt::Key_M);
    f.typeKey(Qt::Key_A);
    QCOMPARE(f.sortedTexts(), familyA());
    f.pressAlt();
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.overlayVisible());
    f.releaseAlt();
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.overlayVisible());
    QCOMPARE(f.totalHits(), 0);
}

void SARibbonKeyTipMultiLetterTest::directAltFirstKeyThenContinue()
{
    MultiLetterFixture f;

    f.pressAlt();
    QVERIFY(!f.bar->isKeyTipsActive());

    // Alt+H enters the root and already applies H as the prefix.
    f.typeKey(Qt::Key_H, Qt::AltModifier);
    QVERIFY(f.bar->isKeyTipsActive());
    QCOMPARE(f.sortedTexts(), sortedList({ QStringLiteral("HI"), QStringLiteral("HM") }));
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    QCOMPARE(f.sortedTexts(), sortedList({ QStringLiteral("HI"), QStringLiteral("HM") }));

    // Continue with the second root key M to open Home, then T, I for Text Fill.
    f.typeKey(Qt::Key_M);
    QVERIFY(f.bar->isKeyTipsActive());
    QCOMPARE(f.bar->currentIndex(), 0);
    QCOMPARE(f.sortedTexts(), commandTips());
    f.typeKey(Qt::Key_T);
    QVERIFY(f.bar->isKeyTipsActive());
    QCOMPARE(f.sortedTexts(), familyT());
    f.typeKey(Qt::Key_I);
    QCOMPARE(f.hit(QStringLiteral("Text Fill")), 1);
    QCOMPARE(f.totalHits(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.overlayVisible());
}

void SARibbonKeyTipMultiLetterTest::wpsStylePrefixConflictStillRejected()
{
    MultiLetterFixture f;
    QAction* cut = f.tipActions.value(QStringLiteral("X"));
    QVERIFY(cut);

    // Re-label Cut as T while Text Fill (TI) and Text Effect (TX) stay set.
    // WPS shows T alongside TI/TX; this contract rejects the longer ambiguous
    // labels and keeps the earlier-collected T with a warning.
    QVERIFY(f.bar->setActionKeyTip(cut, QStringLiteral("T")));

    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    QCOMPARE(f.sortedTexts(), rootTips());
    f.typeKey(Qt::Key_H);
    QCOMPARE(f.sortedTexts(), sortedList({ QStringLiteral("HI"), QStringLiteral("HM") }));

    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("ignored Key Tip TI .*prefix conflict")));
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("ignored Key Tip TX .*prefix conflict")));
    f.typeKey(Qt::Key_M);
    QVERIFY(f.bar->isKeyTipsActive());

    const QStringList expected =
        sortedList({ QStringLiteral("T"), QStringLiteral("E"), QStringLiteral("M"), QStringLiteral("FP"),
                     QStringLiteral("FF"), QStringLiteral("FS"), QStringLiteral("SF"), QStringLiteral("SO"),
                     QStringLiteral("AG"), QStringLiteral("AY"), QStringLiteral("AF"), QStringLiteral("AA"),
                     QStringLiteral("PDF"), QStringLiteral("PNG") });
    QCOMPARE(f.sortedTexts(), expected);
    QVERIFY(!f.hasBadge(QStringLiteral("TI")));
    QVERIFY(!f.hasBadge(QStringLiteral("TX")));
    QVERIFY(!f.hasBadge(QStringLiteral("X")));
    QCOMPARE(f.totalHits(), 0);

    // Because TI/TX were rejected, T is a complete single-letter label and
    // triggers Cut immediately (no delayed disambiguation like WPS).
    f.typeKey(Qt::Key_T);
    QCOMPARE(f.hit(QStringLiteral("Cut")), 1);
    QCOMPARE(f.hit(QStringLiteral("Text Fill")), 0);
    QCOMPARE(f.hit(QStringLiteral("Text Effect")), 0);
    QCOMPARE(f.totalHits(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.overlayVisible());
}

QTEST_MAIN(SARibbonKeyTipMultiLetterTest)

#include "SARibbonKeyTipMultiLetterTest.moc"
