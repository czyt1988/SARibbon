#include <SARibbonCore/SARibbonKeyTip.h>
#include <SARibbonCore/SARibbonKeyTipLayout.h>
#include <SARibbonCore/SARibbonKeyTipSession.h>
#include <QRectF>
#include <QVector>
#include <QtTest>

using namespace SARibbon::Core;

namespace
{
SARibbonKeyTipItem item(const QString& id, const QString& tip, qreal x = 0, bool enabled = true, bool opensScope = false)
{
    SARibbonKeyTipItem value;
    value.id         = id;
    value.keyTip     = tip;
    value.anchor     = QRectF(x, 50, 40, 24);
    value.enabled    = enabled;
    value.opensScope = opensScope;
    return value;
}

SARibbonKeyTipItem autoItem(const QString& id, qreal x = 0, bool enabled = true, const QString& staleTip = QString())
{
    SARibbonKeyTipItem value;
    value.id           = id;
    value.keyTip       = staleTip;
    value.anchor       = QRectF(x, 0, 20, 20);
    value.enabled      = enabled;
    value.autoNumbered = true;
    return value;
}

QStringList labels(const QVector< SARibbonKeyTipItem >& items)
{
    QStringList out;
    for (const SARibbonKeyTipItem& i : items) {
        out.append(i.keyTip);
    }
    return out;
}

QVector< SARibbonKeyTipItem > wpsCommandItems()
{
    // Prefix-free WPS-style command layer: singles X/E/M never shadow the
    // doubled first letters F/S/T/A, and T is deliberately absent because
    // this contract rejects T alongside TI/TX in the same scope.
    const QStringList tips = { QStringLiteral("FP"), QStringLiteral("FF"), QStringLiteral("FS"),
                               QStringLiteral("FI"), QStringLiteral("FD"), QStringLiteral("SF"),
                               QStringLiteral("SO"), QStringLiteral("SE"), QStringLiteral("AG"),
                               QStringLiteral("AY"), QStringLiteral("AF"), QStringLiteral("AA"),
                               QStringLiteral("AE"), QStringLiteral("AB"), QStringLiteral("TI"),
                               QStringLiteral("FO"), QStringLiteral("TX"), QStringLiteral("X"),
                               QStringLiteral("E"),  QStringLiteral("M") };
    QVector< SARibbonKeyTipItem > items;
    items.reserve(tips.size());
    for (int i = 0; i < tips.size(); ++i) {
        items.append(item(tips.at(i).toLower(), tips.at(i), i * 12));
    }
    return items;
}
}

class TestKeyTip : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void normalize();
    void explicitConflicts();
    void explicitFirstComeWins();
    void autoNumbering();
    void autoNumberingSkipsExplicitPrefixes();
    void sessionEnterAndEmpty();
    void sessionPrefixAndActivate();
    void sessionDisabledInvalid();
    void sessionBack();
    void sessionBackspace();
    void sessionScopes();
    void multiLetterNormalizeAndResolve();
    void multiLetterSessionPrefixAndActivate();
    void multiLetterThreeLetterAndAlnum();
    void multiLetterRootTabs();
    void multiLetterBackspaceAndBack();
    void multiLetterPrefixConflicts();
    void multiLetterCrossScopeIndependence();
    void layoutPlacements();
    void layoutClamp();
    void layoutSmallAnchorAndBounds();
    void layoutBatch();
};

void TestKeyTip::normalize()
{
    QString out = QStringLiteral("stale");
    QVERIFY(SARibbonKeyTip::normalize(QStringLiteral("  h  "), &out));
    QCOMPARE(out, QStringLiteral("H"));
    QVERIFY(SARibbonKeyTip::normalize(QStringLiteral(" a1 "), &out));
    QCOMPARE(out, QStringLiteral("A1"));
    QVERIFY(SARibbonKeyTip::normalize(QStringLiteral("z09"), &out));
    QCOMPARE(out, QStringLiteral("Z09"));
    QVERIFY(SARibbonKeyTip::normalize(QString(), &out));
    QVERIFY(out.isEmpty());
    QVERIFY(SARibbonKeyTip::normalize(QStringLiteral("   "), &out));
    QVERIFY(out.isEmpty());
    QVERIFY(!SARibbonKeyTip::normalize(QStringLiteral("AB C"), &out));
    QVERIFY(out.isEmpty());
    out = QStringLiteral("stale");
    QVERIFY(!SARibbonKeyTip::normalize(QStringLiteral("A-B"), &out));
    QVERIFY(out.isEmpty());
    QVERIFY(!SARibbonKeyTip::normalize(QStringLiteral("ABCD"), &out));
    QVERIFY(!SARibbonKeyTip::normalize(QStringLiteral("中"), &out));
    QVERIFY(!SARibbonKeyTip::normalize(QStringLiteral("A中"), &out));
    QVERIFY(!SARibbonKeyTip::normalize(QStringLiteral("！"), &out));
    QVERIFY(!SARibbonKeyTip::normalize(QStringLiteral("１２"), &out));
}

void TestKeyTip::explicitConflicts()
{
    const QVector< SARibbonKeyTipItem > candidates = {
        item(QStringLiteral("a"), QStringLiteral("a")),     item(QStringLiteral("a2"), QStringLiteral("A")),
        item(QStringLiteral("ab"), QStringLiteral("AB")),   item(QStringLiteral("ba"), QStringLiteral("BA")),
        item(QStringLiteral("bad"), QStringLiteral("A-B")), item(QStringLiteral("empty"), QStringLiteral("  "))
    };
    const auto result = SARibbonKeyTip::resolve(candidates);
    QCOMPARE(labels(result.items), QStringList({ QStringLiteral("A"), QStringLiteral("BA") }));
    QCOMPARE(result.rejected.size(), 4);
    QCOMPARE(result.rejected[ 0 ].id, QStringLiteral("a2"));
    QCOMPARE(result.rejected[ 0 ].reason, SARibbonKeyTipRejectReason::DuplicateLabel);
    QCOMPARE(result.rejected[ 1 ].id, QStringLiteral("ab"));
    QCOMPARE(result.rejected[ 1 ].reason, SARibbonKeyTipRejectReason::PrefixConflict);
    QCOMPARE(result.rejected[ 2 ].id, QStringLiteral("bad"));
    QCOMPARE(result.rejected[ 2 ].reason, SARibbonKeyTipRejectReason::InvalidLabel);
    QCOMPARE(result.rejected[ 3 ].id, QStringLiteral("empty"));
    QCOMPARE(result.rejected[ 3 ].reason, SARibbonKeyTipRejectReason::InvalidLabel);
}

void TestKeyTip::explicitFirstComeWins()
{
    // Longer label first rejects its shorter prefix; the reverse order rejects the longer label.
    auto result = SARibbonKeyTip::resolve({ item(QStringLiteral("ab"), QStringLiteral("AB")),
                                            item(QStringLiteral("a"), QStringLiteral("A")),
                                            item(QStringLiteral("abc"), QStringLiteral("A")) });
    QCOMPARE(labels(result.items), QStringList({ QStringLiteral("AB") }));
    QCOMPARE(result.rejected.size(), 2);
    QCOMPARE(result.rejected[ 0 ].reason, SARibbonKeyTipRejectReason::PrefixConflict);
    QCOMPARE(result.rejected[ 1 ].reason, SARibbonKeyTipRejectReason::PrefixConflict);

    result = SARibbonKeyTip::resolve(
        { item(QStringLiteral("a"), QStringLiteral("A")), item(QStringLiteral("ab"), QStringLiteral("AB")) });
    QCOMPARE(labels(result.items), QStringList({ QStringLiteral("A") }));
    QCOMPARE(result.rejected.size(), 1);
    QCOMPARE(result.rejected[ 0 ].id, QStringLiteral("ab"));
    QCOMPARE(result.rejected[ 0 ].reason, SARibbonKeyTipRejectReason::PrefixConflict);

    // A rejected earlier entry must not block a later valid one.
    result = SARibbonKeyTip::resolve({ item(QStringLiteral("bad"), QStringLiteral("X-Y")),
                                       item(QStringLiteral("first"), QStringLiteral("X")),
                                       item(QStringLiteral("dup"), QStringLiteral("X")),
                                       item(QStringLiteral("second"), QStringLiteral("Y")) });
    QCOMPARE(labels(result.items), QStringList({ QStringLiteral("X"), QStringLiteral("Y") }));
    QCOMPARE(result.items[ 0 ].id, QStringLiteral("first"));
    QCOMPARE(result.rejected.size(), 2);
    QCOMPARE(result.rejected[ 0 ].id, QStringLiteral("bad"));
    QCOMPARE(result.rejected[ 0 ].reason, SARibbonKeyTipRejectReason::InvalidLabel);
    QCOMPARE(result.rejected[ 1 ].id, QStringLiteral("dup"));
    QCOMPARE(result.rejected[ 1 ].reason, SARibbonKeyTipRejectReason::DuplicateLabel);
}

void TestKeyTip::autoNumbering()
{
    QVector< SARibbonKeyTipItem > candidates;
    for (int i = 0; i < 11; ++i) {
        candidates.append(autoItem(QStringLiteral("q%1").arg(i), i * 30, i != 2));
    }
    candidates.append(item(QStringLiteral("other"), QStringLiteral("A")));
    const auto result = SARibbonKeyTip::resolve(candidates);
    QCOMPARE(result.items.size(), 10);
    QCOMPARE(result.items[ 0 ].keyTip, QStringLiteral("1"));
    QCOMPARE(result.items[ 1 ].keyTip, QStringLiteral("2"));
    QCOMPARE(result.items[ 2 ].keyTip, QStringLiteral("3"));
    QVERIFY(!result.items[ 2 ].enabled);
    QCOMPARE(result.items[ 8 ].keyTip, QStringLiteral("9"));
    QCOMPARE(result.items[ 9 ].keyTip, QStringLiteral("A"));
    QCOMPARE(result.rejected.size(), 2);
    QCOMPARE(result.rejected[ 0 ].id, QStringLiteral("q9"));
    QCOMPARE(result.rejected[ 1 ].id, QStringLiteral("q10"));
    QCOMPARE(result.rejected[ 0 ].reason, SARibbonKeyTipRejectReason::AutoNumberExhausted);
    QCOMPARE(result.rejected[ 1 ].reason, SARibbonKeyTipRejectReason::AutoNumberExhausted);
    QVERIFY(result.items[ 0 ].autoNumbered);
}

void TestKeyTip::autoNumberingSkipsExplicitPrefixes()
{
    const QVector< SARibbonKeyTipItem > candidates = { item(QStringLiteral("tab"), QStringLiteral("12")),
                                                       autoItem(QStringLiteral("q0")),
                                                       autoItem(QStringLiteral("q1")),
                                                       autoItem(QStringLiteral("q2")) };
    const auto result                              = SARibbonKeyTip::resolve(candidates);
    // "12" blocks digit 1, not digit 2; disabled QAT entries still consume numbers.
    QCOMPARE(labels(result.items),
             QStringList({ QStringLiteral("12"), QStringLiteral("2"), QStringLiteral("3"), QStringLiteral("4") }));
    QVERIFY(result.rejected.isEmpty());

    QVector< SARibbonKeyTipItem > blocked;
    for (char d = '1'; d <= '9'; ++d) {
        blocked.append(item(QStringLiteral("explicit%1").arg(QChar(d)), QString(d)));
    }
    blocked.append(autoItem(QStringLiteral("q")));
    const auto none = SARibbonKeyTip::resolve(blocked);
    QCOMPARE(none.items.size(), 9);
    QCOMPARE(none.rejected.size(), 1);
    QCOMPARE(none.rejected[ 0 ].reason, SARibbonKeyTipRejectReason::AutoNumberExhausted);
}

void TestKeyTip::sessionEnterAndEmpty()
{
    SARibbonKeyTipSession s;
    QVERIFY(!s.enter({}));
    QVERIFY(!s.isActive());
    QCOMPARE(s.scopeDepth(), 0);
    QVERIFY(s.visibleItems().isEmpty());
    QVERIFY(!s.backspace());
    QCOMPARE(s.back(), SARibbonKeyTipSession::BackResult::Inactive);
    QCOMPARE(s.input('A').result, SARibbonKeyTipSession::InputResult::Invalid);

    QVERIFY(s.enter({ item(QStringLiteral("h"), QStringLiteral("H"), 0, true, true) }));
    QVERIFY(s.isActive());
    QCOMPARE(s.scopeDepth(), 1);
    QVERIFY(!s.enter({}));
    QVERIFY(!s.isActive());
    QVERIFY(s.visibleItems().isEmpty());
}

void TestKeyTip::sessionPrefixAndActivate()
{
    SARibbonKeyTipSession s;
    QVERIFY(s.enter({ item(QStringLiteral("h"), QStringLiteral("H"), 0, true, true),
                      item(QStringLiteral("zoom"), QStringLiteral("ZM")),
                      item(QStringLiteral("save"), QStringLiteral("S")) }));
    QCOMPARE(labels(s.visibleItems()), QStringList({ QStringLiteral("H"), QStringLiteral("ZM"), QStringLiteral("S") }));

    auto out = s.input('z');
    QCOMPARE(out.result, SARibbonKeyTipSession::InputResult::Prefix);
    QVERIFY(out.id.isEmpty());
    QCOMPARE(s.prefix(), QStringLiteral("Z"));
    QCOMPARE(labels(s.visibleItems()), QStringList({ QStringLiteral("ZM") }));

    out = s.input('m');
    QCOMPARE(out.result, SARibbonKeyTipSession::InputResult::Activate);
    QCOMPARE(out.id, QStringLiteral("zoom"));
    QCOMPARE(s.prefix(), QStringLiteral("Z"));
    QCOMPARE(s.visibleItems().size(), 1);

    // Lowercase input is folded to uppercase.
    s.back();
    QVERIFY(s.prefix().isEmpty());
    QCOMPARE(s.visibleItems().size(), 3);
    out = s.input('h');
    QCOMPARE(out.result, SARibbonKeyTipSession::InputResult::OpenScope);
    QCOMPARE(out.id, QStringLiteral("h"));
    QVERIFY(s.prefix().isEmpty());
    QCOMPARE(s.visibleItems().size(), 3);

    out = s.input('-');
    QCOMPARE(out.result, SARibbonKeyTipSession::InputResult::Invalid);
    QVERIFY(s.prefix().isEmpty());
    QCOMPARE(s.visibleItems().size(), 3);
}

void TestKeyTip::sessionDisabledInvalid()
{
    SARibbonKeyTipSession s;
    QVERIFY(s.enter({ item(QStringLiteral("save"), QStringLiteral("S"), 0, false),
                      item(QStringLiteral("zoom"), QStringLiteral("ZM")) }));
    auto out = s.input('s');
    QCOMPARE(out.result, SARibbonKeyTipSession::InputResult::Disabled);
    QCOMPARE(out.id, QStringLiteral("save"));
    QVERIFY(s.prefix().isEmpty());
    QCOMPARE(s.visibleItems().size(), 2);

    out = s.input('q');
    QCOMPARE(out.result, SARibbonKeyTipSession::InputResult::Invalid);
    QVERIFY(out.id.isEmpty());
    QVERIFY(s.prefix().isEmpty());
    QCOMPARE(s.visibleItems().size(), 2);

    out = s.input('z');
    QCOMPARE(out.result, SARibbonKeyTipSession::InputResult::Prefix);
    out = s.input('x');
    QCOMPARE(out.result, SARibbonKeyTipSession::InputResult::Invalid);
    QCOMPARE(s.prefix(), QStringLiteral("Z"));
    QCOMPARE(s.visibleItems().size(), 1);
}

void TestKeyTip::sessionBack()
{
    SARibbonKeyTipSession s;
    QVERIFY(s.enter({ item(QStringLiteral("za"), QStringLiteral("ZA")), item(QStringLiteral("zb"), QStringLiteral("ZB")) }));
    QCOMPARE(s.back(), SARibbonKeyTipSession::BackResult::Exited);
    QVERIFY(!s.isActive());
    QVERIFY(s.scopeItems().isEmpty());
    QVERIFY(s.visibleItems().isEmpty());

    QVERIFY(s.enter({ item(QStringLiteral("hm"), QStringLiteral("HM")), item(QStringLiteral("hx"), QStringLiteral("HX")) }));
    s.input('h');
    s.input('m');
    QCOMPARE(s.prefix(), QStringLiteral("H"));
    QCOMPARE(s.back(), SARibbonKeyTipSession::BackResult::PrefixCleared);
    QVERIFY(s.prefix().isEmpty());
    QVERIFY(s.isActive());
    QCOMPARE(s.visibleItems().size(), 2);

    s.input('h');
    QCOMPARE(s.back(), SARibbonKeyTipSession::BackResult::PrefixCleared);
    QCOMPARE(s.back(), SARibbonKeyTipSession::BackResult::Exited);
    QVERIFY(!s.isActive());
}

void TestKeyTip::sessionBackspace()
{
    SARibbonKeyTipSession s;
    QVERIFY(s.enter(
        { item(QStringLiteral("abc"), QStringLiteral("ABC")), item(QStringLiteral("ax"), QStringLiteral("AX")) }));
    QVERIFY(!s.backspace());
    s.input('a');
    s.input('b');
    QCOMPARE(s.visibleItems().size(), 1);
    QVERIFY(s.backspace());
    QCOMPARE(s.prefix(), QStringLiteral("A"));
    QCOMPARE(s.visibleItems().size(), 2);
    QVERIFY(s.backspace());
    QVERIFY(s.prefix().isEmpty());
    QCOMPARE(s.visibleItems().size(), 2);
    QVERIFY(!s.backspace());
}

void TestKeyTip::sessionScopes()
{
    SARibbonKeyTipSession s;
    QVERIFY(s.enter({ item(QStringLiteral("h"), QStringLiteral("H"), 0, true, true),
                      item(QStringLiteral("q1"), QStringLiteral("1")) }));
    QVERIFY(!s.pushScope(QStringLiteral("empty"), {}));
    QCOMPARE(s.scopeDepth(), 1);
    QVERIFY(s.pushScope(
        QStringLiteral("H"),
        { item(QStringLiteral("sa"), QStringLiteral("SA")), item(QStringLiteral("sb"), QStringLiteral("SB")) }));
    QCOMPARE(s.scopeDepth(), 2);
    QCOMPARE(s.scopeId(), QStringLiteral("H"));
    QCOMPARE(labels(s.visibleItems()), QStringList({ QStringLiteral("SA"), QStringLiteral("SB") }));
    s.input('s');
    QCOMPARE(s.prefix(), QStringLiteral("S"));
    QCOMPARE(s.visibleItems().size(), 2);
    QCOMPARE(s.back(), SARibbonKeyTipSession::BackResult::PrefixCleared);
    QCOMPARE(s.scopeDepth(), 2);
    QCOMPARE(s.back(), SARibbonKeyTipSession::BackResult::ScopePopped);
    QCOMPARE(s.scopeDepth(), 1);
    QVERIFY(s.scopeId().isEmpty());
    QCOMPARE(labels(s.visibleItems()), QStringList({ QStringLiteral("H"), QStringLiteral("1") }));
    QVERIFY(s.isActive());
    s.leave();
    QVERIFY(!s.isActive());
    QVERIFY(!s.pushScope(QStringLiteral("x"), { item(QStringLiteral("x"), QStringLiteral("X")) }));
}

void TestKeyTip::multiLetterNormalizeAndResolve()
{
    // 2- and 3-letter labels are normalised like single-letter labels.
    QString out = QStringLiteral("stale");
    QVERIFY(SARibbonKeyTip::normalize(QStringLiteral("  fp "), &out));
    QCOMPARE(out, QStringLiteral("FP"));
    QVERIFY(SARibbonKeyTip::normalize(QStringLiteral("sF"), &out));
    QCOMPARE(out, QStringLiteral("SF"));
    QVERIFY(SARibbonKeyTip::normalize(QStringLiteral(" tI "), &out));
    QCOMPARE(out, QStringLiteral("TI"));
    QVERIFY(SARibbonKeyTip::normalize(QStringLiteral("a1B"), &out));
    QCOMPARE(out, QStringLiteral("A1B"));
    QVERIFY(!SARibbonKeyTip::normalize(QStringLiteral("FPXX"), &out));
    QVERIFY(out.isEmpty());
    QVERIFY(!SARibbonKeyTip::normalize(QStringLiteral("F P"), &out));
    QVERIFY(out.isEmpty());

    // A mixed 1/2/3-character scope resolves cleanly when it is prefix-free.
    // Multi-letter labels may share a first key (FP/FF/FS, SF/SO/SE, TI/TX);
    // that is exactly what step-by-step prefix filtering relies on.
    const QStringList expected = { QStringLiteral("FP"),  QStringLiteral("FF"),  QStringLiteral("FS"),
                                   QStringLiteral("FI"),  QStringLiteral("FD"),  QStringLiteral("SF"),
                                   QStringLiteral("SO"),  QStringLiteral("SE"),  QStringLiteral("AG"),
                                   QStringLiteral("AY"),  QStringLiteral("AF"),  QStringLiteral("AA"),
                                   QStringLiteral("AE"),  QStringLiteral("AB"),  QStringLiteral("TI"),
                                   QStringLiteral("FO"),  QStringLiteral("TX"),  QStringLiteral("X"),
                                   QStringLiteral("E"),   QStringLiteral("M"),   QStringLiteral("A1"),
                                   QStringLiteral("T1"),  QStringLiteral("PDF"), QStringLiteral("PNG"),
                                   QStringLiteral("ZXA"), QStringLiteral("ZXB"), QStringLiteral("ZYA") };
    QVector< SARibbonKeyTipItem > candidates;
    candidates.reserve(expected.size());
    for (int i = 0; i < expected.size(); ++i) {
        const QString raw = (i % 2 == 0) ? expected.at(i).toLower() : expected.at(i);
        candidates.append(item(QStringLiteral("c%1").arg(i), raw, i * 12));
    }
    const auto result = SARibbonKeyTip::resolve(candidates);
    QVERIFY(result.rejected.isEmpty());
    QCOMPARE(labels(result.items), expected);
}

void TestKeyTip::multiLetterSessionPrefixAndActivate()
{
    using Session = SARibbonKeyTipSession;
    const QVector< SARibbonKeyTipItem > commands = wpsCommandItems();
    Session s;
    QVERIFY(s.enter(commands));
    QCOMPARE(labels(s.visibleItems()), labels(commands));

    // First F narrows the badges to the F family only; labels stay complete
    // ("FP", not the remaining "P").
    auto out = s.input('f');
    QCOMPARE(out.result, Session::InputResult::Prefix);
    QVERIFY(out.id.isEmpty());
    QCOMPARE(s.prefix(), QStringLiteral("F"));
    QCOMPARE(labels(s.visibleItems()),
             QStringList({ QStringLiteral("FP"), QStringLiteral("FF"), QStringLiteral("FS"),
                           QStringLiteral("FI"), QStringLiteral("FD"), QStringLiteral("FO") }));

    // The second key completes the label and activates exactly that item.
    out = s.input('p');
    QCOMPARE(out.result, Session::InputResult::Activate);
    QCOMPARE(out.id, QStringLiteral("fp"));
    QCOMPARE(s.prefix(), QStringLiteral("F"));
    QCOMPARE(s.visibleItems().size(), 6);

    // Clearing the prefix restores the whole command scope.
    QCOMPARE(s.back(), Session::BackResult::PrefixCleared);
    QVERIFY(s.prefix().isEmpty());
    QCOMPARE(s.visibleItems().size(), commands.size());

    // Every F-family label is reachable by its own second key.
    const QStringList fSeconds = { QStringLiteral("f"), QStringLiteral("s"), QStringLiteral("i"),
                                   QStringLiteral("d") };
    const QStringList fIds = { QStringLiteral("ff"), QStringLiteral("fs"), QStringLiteral("fi"),
                               QStringLiteral("fd") };
    for (int i = 0; i < fSeconds.size(); ++i) {
        QCOMPARE(s.input('f').result, Session::InputResult::Prefix);
        out = s.input(fSeconds.at(i).at(0).toLatin1());
        QCOMPARE(out.result, Session::InputResult::Activate);
        QCOMPARE(out.id, fIds.at(i));
        QCOMPARE(s.back(), Session::BackResult::PrefixCleared);
    }

    // S, T and A families filter by their shared first key, retaining scope order.
    QCOMPARE(s.input('s').result, Session::InputResult::Prefix);
    QCOMPARE(labels(s.visibleItems()),
             QStringList({ QStringLiteral("SF"), QStringLiteral("SO"), QStringLiteral("SE") }));
    out = s.input('o');
    QCOMPARE(out.result, Session::InputResult::Activate);
    QCOMPARE(out.id, QStringLiteral("so"));
    QCOMPARE(s.back(), Session::BackResult::PrefixCleared);

    QCOMPARE(s.input('t').result, Session::InputResult::Prefix);
    QCOMPARE(labels(s.visibleItems()), QStringList({ QStringLiteral("TI"), QStringLiteral("TX") }));
    out = s.input('x');
    QCOMPARE(out.result, Session::InputResult::Activate);
    QCOMPARE(out.id, QStringLiteral("tx"));
    QCOMPARE(s.back(), Session::BackResult::PrefixCleared);

    QCOMPARE(s.input('a').result, Session::InputResult::Prefix);
    QCOMPARE(labels(s.visibleItems()),
             QStringList({ QStringLiteral("AG"), QStringLiteral("AY"), QStringLiteral("AF"),
                           QStringLiteral("AA"), QStringLiteral("AE"), QStringLiteral("AB") }));
    out = s.input('g');
    QCOMPARE(out.result, Session::InputResult::Activate);
    QCOMPARE(out.id, QStringLiteral("ag"));
    QCOMPARE(s.back(), Session::BackResult::PrefixCleared);

    // Single-letter commands in the same mixed layer activate on the first key.
    for (const QString& single : { QStringLiteral("X"), QStringLiteral("E"), QStringLiteral("M") }) {
        out = s.input(single.at(0).toLatin1());
        QCOMPARE(out.result, Session::InputResult::Activate);
        QCOMPARE(out.id, single.toLower());
        QVERIFY(s.prefix().isEmpty());
        QCOMPARE(s.visibleItems().size(), commands.size());
    }

    // Upper-case keys fold exactly like lower-case keys.
    QCOMPARE(s.input('F').result, Session::InputResult::Prefix);
    out = s.input('P');
    QCOMPARE(out.result, Session::InputResult::Activate);
    QCOMPARE(out.id, QStringLiteral("fp"));
    QCOMPARE(s.back(), Session::BackResult::PrefixCleared);

    // Unmatched first or second keys leave prefix and visible items untouched.
    QCOMPARE(s.input('q').result, Session::InputResult::Invalid);
    QVERIFY(s.prefix().isEmpty());
    QCOMPARE(s.visibleItems().size(), commands.size());
    QCOMPARE(s.input('f').result, Session::InputResult::Prefix);
    out = s.input('q');
    QCOMPARE(out.result, Session::InputResult::Invalid);
    QVERIFY(out.id.isEmpty());
    QCOMPARE(s.prefix(), QStringLiteral("F"));
    QCOMPARE(s.visibleItems().size(), 6);
    out = s.input('p');
    QCOMPARE(out.result, Session::InputResult::Activate);
    QCOMPARE(out.id, QStringLiteral("fp"));

    // A disabled exact multi-letter hit reports Disabled and keeps the prefix.
    Session disabled;
    QVERIFY(disabled.enter({ item(QStringLiteral("fp"), QStringLiteral("FP"), 0, false),
                             item(QStringLiteral("ff"), QStringLiteral("FF")),
                             item(QStringLiteral("pdf"), QStringLiteral("PDF")) }));
    QCOMPARE(disabled.input('f').result, Session::InputResult::Prefix);
    out = disabled.input('p');
    QCOMPARE(out.result, Session::InputResult::Disabled);
    QCOMPARE(out.id, QStringLiteral("fp"));
    QCOMPARE(disabled.prefix(), QStringLiteral("F"));
    QCOMPARE(labels(disabled.visibleItems()), QStringList({ QStringLiteral("FP"), QStringLiteral("FF") }));
    out = disabled.input('f');
    QCOMPARE(out.result, Session::InputResult::Activate);
    QCOMPARE(out.id, QStringLiteral("ff"));
}

void TestKeyTip::multiLetterThreeLetterAndAlnum()
{
    using Session = SARibbonKeyTipSession;
    Session s;
    QVERIFY(s.enter({ item(QStringLiteral("zxa"), QStringLiteral("ZXA")),
                      item(QStringLiteral("zxb"), QStringLiteral("ZXB")),
                      item(QStringLiteral("zya"), QStringLiteral("ZYA")),
                      item(QStringLiteral("pdf"), QStringLiteral("PDF")),
                      item(QStringLiteral("png"), QStringLiteral("PNG")),
                      item(QStringLiteral("p1"), QStringLiteral("P1")) }));

    // Three-letter labels narrow one key at a time while showing the full labels.
    auto out = s.input('z');
    QCOMPARE(out.result, Session::InputResult::Prefix);
    QCOMPARE(s.prefix(), QStringLiteral("Z"));
    QCOMPARE(labels(s.visibleItems()),
             QStringList({ QStringLiteral("ZXA"), QStringLiteral("ZXB"), QStringLiteral("ZYA") }));

    out = s.input('x');
    QCOMPARE(out.result, Session::InputResult::Prefix);
    QCOMPARE(s.prefix(), QStringLiteral("ZX"));
    QCOMPARE(labels(s.visibleItems()), QStringList({ QStringLiteral("ZXA"), QStringLiteral("ZXB") }));

    out = s.input('a');
    QCOMPARE(out.result, Session::InputResult::Activate);
    QCOMPARE(out.id, QStringLiteral("zxa"));
    QCOMPARE(s.prefix(), QStringLiteral("ZX"));
    QCOMPARE(labels(s.visibleItems()), QStringList({ QStringLiteral("ZXA"), QStringLiteral("ZXB") }));

    QCOMPARE(s.back(), Session::BackResult::PrefixCleared);
    QCOMPARE(s.input('z').result, Session::InputResult::Prefix);
    QCOMPARE(s.input('x').result, Session::InputResult::Prefix);
    out = s.input('b');
    QCOMPARE(out.result, Session::InputResult::Activate);
    QCOMPARE(out.id, QStringLiteral("zxb"));

    // P is shared by PDF, PNG and the digit-bearing P1.
    QCOMPARE(s.back(), Session::BackResult::PrefixCleared);
    QCOMPARE(s.input('p').result, Session::InputResult::Prefix);
    QCOMPARE(s.prefix(), QStringLiteral("P"));
    QCOMPARE(labels(s.visibleItems()),
             QStringList({ QStringLiteral("PDF"), QStringLiteral("PNG"), QStringLiteral("P1") }));

    out = s.input('d');
    QCOMPARE(out.result, Session::InputResult::Prefix);
    QCOMPARE(s.prefix(), QStringLiteral("PD"));
    QCOMPARE(labels(s.visibleItems()), QStringList({ QStringLiteral("PDF") }));
    out = s.input('f');
    QCOMPARE(out.result, Session::InputResult::Activate);
    QCOMPARE(out.id, QStringLiteral("pdf"));
    QCOMPARE(s.prefix(), QStringLiteral("PD"));

    QCOMPARE(s.back(), Session::BackResult::PrefixCleared);
    QCOMPARE(s.input('p').result, Session::InputResult::Prefix);
    QCOMPARE(s.input('n').result, Session::InputResult::Prefix);
    QCOMPARE(s.prefix(), QStringLiteral("PN"));
    QCOMPARE(labels(s.visibleItems()), QStringList({ QStringLiteral("PNG") }));
    out = s.input('g');
    QCOMPARE(out.result, Session::InputResult::Activate);
    QCOMPARE(out.id, QStringLiteral("png"));

    // Digits are valid label and input characters after the first letter.
    QCOMPARE(s.back(), Session::BackResult::PrefixCleared);
    QCOMPARE(s.input('p').result, Session::InputResult::Prefix);
    out = s.input('1');
    QCOMPARE(out.result, Session::InputResult::Activate);
    QCOMPARE(out.id, QStringLiteral("p1"));
    QCOMPARE(s.prefix(), QStringLiteral("P"));
    QCOMPARE(s.back(), Session::BackResult::PrefixCleared);

    // Backspace removes one prefix character at a time and never activates.
    QVERIFY(!s.backspace());
    QCOMPARE(s.input('z').result, Session::InputResult::Prefix);
    QCOMPARE(s.input('x').result, Session::InputResult::Prefix);
    QCOMPARE(s.prefix(), QStringLiteral("ZX"));
    QVERIFY(s.backspace());
    QCOMPARE(s.prefix(), QStringLiteral("Z"));
    QCOMPARE(labels(s.visibleItems()),
             QStringList({ QStringLiteral("ZXA"), QStringLiteral("ZXB"), QStringLiteral("ZYA") }));
    QVERIFY(s.backspace());
    QVERIFY(s.prefix().isEmpty());
    QCOMPARE(s.visibleItems().size(), 6);
    QVERIFY(!s.backspace());
}

void TestKeyTip::multiLetterRootTabs()
{
    using Session = SARibbonKeyTipSession;
    Session s;
    QVERIFY(s.enter({ item(QStringLiteral("app"), QStringLiteral("F")),
                      item(QStringLiteral("home"), QStringLiteral("HD"), 0, true, true),
                      item(QStringLiteral("insert"), QStringLiteral("HI"), 40, true, true),
                      item(QStringLiteral("view"), QStringLiteral("HV"), 80, true, true),
                      item(QStringLiteral("write"), QStringLiteral("WD"), 120, true, true),
                      item(QStringLiteral("web"), QStringLiteral("WE"), 160, true, true) }));
    QCOMPARE(labels(s.visibleItems()),
             QStringList({ QStringLiteral("F"), QStringLiteral("HD"), QStringLiteral("HI"),
                           QStringLiteral("HV"), QStringLiteral("WD"), QStringLiteral("WE") }));

    // Root-level two-letter tabs filter on the first key too.
    auto out = s.input('h');
    QCOMPARE(out.result, Session::InputResult::Prefix);
    QCOMPARE(s.prefix(), QStringLiteral("H"));
    QCOMPARE(labels(s.visibleItems()),
             QStringList({ QStringLiteral("HD"), QStringLiteral("HI"), QStringLiteral("HV") }));

    out = s.input('d');
    QCOMPARE(out.result, Session::InputResult::OpenScope);
    QCOMPARE(out.id, QStringLiteral("home"));
    QCOMPARE(s.prefix(), QStringLiteral("H"));

    QVERIFY(s.pushScope(QStringLiteral("HD"),
                        { item(QStringLiteral("sf"), QStringLiteral("SF")),
                          item(QStringLiteral("fi"), QStringLiteral("FI")),
                          item(QStringLiteral("x"), QStringLiteral("X")) }));
    QCOMPARE(s.scopeDepth(), 2);
    QCOMPARE(s.scopeId(), QStringLiteral("HD"));
    QVERIFY(s.prefix().isEmpty());
    QCOMPARE(labels(s.visibleItems()),
             QStringList({ QStringLiteral("SF"), QStringLiteral("FI"), QStringLiteral("X") }));

    out = s.input('s');
    QCOMPARE(out.result, Session::InputResult::Prefix);
    QCOMPARE(labels(s.visibleItems()), QStringList({ QStringLiteral("SF") }));
    out = s.input('f');
    QCOMPARE(out.result, Session::InputResult::Activate);
    QCOMPARE(out.id, QStringLiteral("sf"));

    // Esc clears the child prefix, then pops back to the root tab layer.
    QCOMPARE(s.back(), Session::BackResult::PrefixCleared);
    QCOMPARE(s.scopeDepth(), 2);
    QCOMPARE(s.back(), Session::BackResult::ScopePopped);
    QCOMPARE(s.scopeDepth(), 1);
    QVERIFY(s.prefix().isEmpty());
    QCOMPARE(s.visibleItems().size(), 6);

    // Another two-letter root tab, entered with lower-case keys.
    out = s.input('w');
    QCOMPARE(out.result, Session::InputResult::Prefix);
    QCOMPARE(labels(s.visibleItems()), QStringList({ QStringLiteral("WD"), QStringLiteral("WE") }));
    out = s.input('e');
    QCOMPARE(out.result, Session::InputResult::OpenScope);
    QCOMPARE(out.id, QStringLiteral("web"));
    QCOMPARE(s.prefix(), QStringLiteral("W"));

    // Esc at root: first clear the prefix, then exit.
    QCOMPARE(s.back(), Session::BackResult::PrefixCleared);
    QVERIFY(s.prefix().isEmpty());
    QCOMPARE(s.back(), Session::BackResult::Exited);
    QVERIFY(!s.isActive());
    QCOMPARE(s.back(), Session::BackResult::Inactive);
    QVERIFY(s.visibleItems().isEmpty());
}

void TestKeyTip::multiLetterBackspaceAndBack()
{
    using Session = SARibbonKeyTipSession;
    Session s;
    QVERIFY(s.enter({ item(QStringLiteral("fp"), QStringLiteral("FP")),
                      item(QStringLiteral("ff"), QStringLiteral("FF")),
                      item(QStringLiteral("pdf"), QStringLiteral("PDF")) }));

    // Backspace: "PD" -> "P" -> empty; the visible set follows each step.
    QCOMPARE(s.input('p').result, Session::InputResult::Prefix);
    QCOMPARE(s.input('d').result, Session::InputResult::Prefix);
    QCOMPARE(s.prefix(), QStringLiteral("PD"));
    QCOMPARE(labels(s.visibleItems()), QStringList({ QStringLiteral("PDF") }));
    QVERIFY(s.backspace());
    QCOMPARE(s.prefix(), QStringLiteral("P"));
    QCOMPARE(labels(s.visibleItems()), QStringList({ QStringLiteral("PDF") }));
    QVERIFY(s.backspace());
    QVERIFY(s.prefix().isEmpty());
    QCOMPARE(labels(s.visibleItems()),
             QStringList({ QStringLiteral("FP"), QStringLiteral("FF"), QStringLiteral("PDF") }));
    QVERIFY(!s.backspace());

    // A completed two-letter label activates; back/Esc then clears the prefix.
    QCOMPARE(s.input('f').result, Session::InputResult::Prefix);
    QCOMPARE(s.input('p').result, Session::InputResult::Activate);
    QCOMPARE(s.prefix(), QStringLiteral("F"));
    QCOMPARE(s.back(), Session::BackResult::PrefixCleared);
    QVERIFY(s.prefix().isEmpty());
    QVERIFY(s.isActive());

    // At the root with no prefix, Esc exits; backspace stays a no-op.
    QCOMPARE(s.back(), Session::BackResult::Exited);
    QVERIFY(!s.isActive());
    QVERIFY(!s.backspace());
}

void TestKeyTip::multiLetterPrefixConflicts()
{
    // K6: labels in one scope must be prefix-free. WPS screenshots show T next
    // to TI/TX in the same command layer; this contract keeps the first label
    // and rejects the ambiguous ones instead of implementing delayed matching.
    auto result = SARibbonKeyTip::resolve({ item(QStringLiteral("shape"), QStringLiteral("T")),
                                            item(QStringLiteral("textFill"), QStringLiteral("TI")),
                                            item(QStringLiteral("textEffect"), QStringLiteral("TX")),
                                            item(QStringLiteral("font"), QStringLiteral("F")),
                                            item(QStringLiteral("formatPainter"), QStringLiteral("FP")),
                                            item(QStringLiteral("fontFill"), QStringLiteral("FF")) });
    QCOMPARE(labels(result.items), QStringList({ QStringLiteral("T"), QStringLiteral("F") }));
    QCOMPARE(result.rejected.size(), 4);
    QCOMPARE(result.rejected[ 0 ].id, QStringLiteral("textFill"));
    QCOMPARE(result.rejected[ 0 ].keyTip, QStringLiteral("TI"));
    QCOMPARE(result.rejected[ 0 ].reason, SARibbonKeyTipRejectReason::PrefixConflict);
    QCOMPARE(result.rejected[ 1 ].id, QStringLiteral("textEffect"));
    QCOMPARE(result.rejected[ 1 ].reason, SARibbonKeyTipRejectReason::PrefixConflict);
    QCOMPARE(result.rejected[ 2 ].id, QStringLiteral("formatPainter"));
    QCOMPARE(result.rejected[ 2 ].keyTip, QStringLiteral("FP"));
    QCOMPARE(result.rejected[ 2 ].reason, SARibbonKeyTipRejectReason::PrefixConflict);
    QCOMPARE(result.rejected[ 3 ].id, QStringLiteral("fontFill"));
    QCOMPARE(result.rejected[ 3 ].reason, SARibbonKeyTipRejectReason::PrefixConflict);

    // Longer labels first: the shorter T and F become the rejected entries.
    result = SARibbonKeyTip::resolve({ item(QStringLiteral("textFill"), QStringLiteral("TI")),
                                       item(QStringLiteral("textEffect"), QStringLiteral("TX")),
                                       item(QStringLiteral("formatPainter"), QStringLiteral("FP")),
                                       item(QStringLiteral("fontFill"), QStringLiteral("FF")),
                                       item(QStringLiteral("shape"), QStringLiteral("T")),
                                       item(QStringLiteral("font"), QStringLiteral("F")) });
    QCOMPARE(labels(result.items),
             QStringList({ QStringLiteral("TI"), QStringLiteral("TX"), QStringLiteral("FP"), QStringLiteral("FF") }));
    QCOMPARE(result.rejected.size(), 2);
    QCOMPARE(result.rejected[ 0 ].id, QStringLiteral("shape"));
    QCOMPARE(result.rejected[ 0 ].reason, SARibbonKeyTipRejectReason::PrefixConflict);
    QCOMPARE(result.rejected[ 1 ].id, QStringLiteral("font"));
    QCOMPARE(result.rejected[ 1 ].reason, SARibbonKeyTipRejectReason::PrefixConflict);

    // A two-letter label that prefixes a three-letter label collides too.
    result = SARibbonKeyTip::resolve({ item(QStringLiteral("pdf"), QStringLiteral("PDF")),
                                       item(QStringLiteral("pd"), QStringLiteral("PD")),
                                       item(QStringLiteral("png"), QStringLiteral("PNG")) });
    QCOMPARE(labels(result.items), QStringList({ QStringLiteral("PDF"), QStringLiteral("PNG") }));
    QCOMPARE(result.rejected.size(), 1);
    QCOMPARE(result.rejected[ 0 ].id, QStringLiteral("pd"));
    QCOMPARE(result.rejected[ 0 ].reason, SARibbonKeyTipRejectReason::PrefixConflict);
    result = SARibbonKeyTip::resolve(
        { item(QStringLiteral("pd"), QStringLiteral("PD")), item(QStringLiteral("pdf"), QStringLiteral("PDF")) });
    QCOMPARE(labels(result.items), QStringList({ QStringLiteral("PD") }));
    QCOMPARE(result.rejected.size(), 1);
    QCOMPARE(result.rejected[ 0 ].id, QStringLiteral("pdf"));
    QCOMPARE(result.rejected[ 0 ].reason, SARibbonKeyTipRejectReason::PrefixConflict);

    // Duplicates after case folding are reported as duplicates, not conflicts.
    result = SARibbonKeyTip::resolve({ item(QStringLiteral("a"), QStringLiteral("fp")),
                                       item(QStringLiteral("b"), QStringLiteral("FP")),
                                       item(QStringLiteral("c"), QStringLiteral("fs")),
                                       item(QStringLiteral("d"), QStringLiteral("FP")) });
    QCOMPARE(labels(result.items), QStringList({ QStringLiteral("FP"), QStringLiteral("FS") }));
    QCOMPARE(result.rejected.size(), 2);
    QCOMPARE(result.rejected[ 0 ].id, QStringLiteral("b"));
    QCOMPARE(result.rejected[ 0 ].reason, SARibbonKeyTipRejectReason::DuplicateLabel);
    QCOMPARE(result.rejected[ 1 ].id, QStringLiteral("d"));
    QCOMPARE(result.rejected[ 1 ].reason, SARibbonKeyTipRejectReason::DuplicateLabel);
    QCOMPARE(SARibbonKeyTip::rejectReasonText(SARibbonKeyTipRejectReason::PrefixConflict),
             QStringLiteral("prefix conflict"));
}

void TestKeyTip::multiLetterCrossScopeIndependence()
{
    using Session = SARibbonKeyTipSession;
    // K6 applies per scope: a root tab labelled T may open a command layer
    // whose labels include TI and TX. Each layer resolves on its own.
    const auto root = SARibbonKeyTip::resolve({ item(QStringLiteral("home"), QStringLiteral("H")),
                                                item(QStringLiteral("draw"), QStringLiteral("T"), 60, true, true) });
    QVERIFY(root.rejected.isEmpty());
    QCOMPARE(labels(root.items), QStringList({ QStringLiteral("H"), QStringLiteral("T") }));

    const auto commands = SARibbonKeyTip::resolve({ item(QStringLiteral("textFill"), QStringLiteral("TI")),
                                                    item(QStringLiteral("textEffect"), QStringLiteral("TX")) });
    QVERIFY(commands.rejected.isEmpty());
    QCOMPARE(labels(commands.items), QStringList({ QStringLiteral("TI"), QStringLiteral("TX") }));

    Session s;
    QVERIFY(s.enter(root.items));
    auto out = s.input('t');
    QCOMPARE(out.result, Session::InputResult::OpenScope);
    QCOMPARE(out.id, QStringLiteral("draw"));
    QVERIFY(s.pushScope(QStringLiteral("T"), commands.items));
    QVERIFY(s.prefix().isEmpty());
    QCOMPARE(labels(s.visibleItems()), QStringList({ QStringLiteral("TI"), QStringLiteral("TX") }));

    out = s.input('t');
    QCOMPARE(out.result, Session::InputResult::Prefix);
    QCOMPARE(s.prefix(), QStringLiteral("T"));
    out = s.input('i');
    QCOMPARE(out.result, Session::InputResult::Activate);
    QCOMPARE(out.id, QStringLiteral("textFill"));
    QCOMPARE(s.back(), Session::BackResult::PrefixCleared);
    QCOMPARE(s.back(), Session::BackResult::ScopePopped);
    QCOMPARE(labels(s.visibleItems()), QStringList({ QStringLiteral("H"), QStringLiteral("T") }));
}

void TestKeyTip::layoutPlacements()
{
    const QRectF bounds(0, 0, 800, 600);
    const QSizeF badge(24, 16);
    const QRectF anchor(100, 50, 60, 40);
    const QRectF bottom = SARibbonKeyTipLayout::place(anchor, badge, bounds, SARibbonKeyTipPlacement::BottomCenterInside);
    QCOMPARE(bottom.size(), badge);
    QCOMPARE(bottom.center().x(), anchor.center().x());
    QCOMPARE(bottom.bottom(), anchor.bottom() - SARibbonKeyTipLayout::badgeInset());
    const QRectF top = SARibbonKeyTipLayout::place(anchor, badge, bounds, SARibbonKeyTipPlacement::TopCenterInside);
    QCOMPARE(top.center().x(), anchor.center().x());
    QCOMPARE(top.top(), anchor.top() + SARibbonKeyTipLayout::badgeInset());

    // RTL only changes external rectangles; identical rect input yields identical geometry.
    const QRectF mirroredAnchor(640, 50, 60, 40);
    const QRectF mirrored =
        SARibbonKeyTipLayout::place(mirroredAnchor, badge, bounds, SARibbonKeyTipPlacement::BottomCenterInside);
    QCOMPARE(mirrored.center().x(), mirroredAnchor.center().x());
}

void TestKeyTip::layoutClamp()
{
    const QSizeF badge(24, 16);
    const QRectF bounds(0, 0, 300, 200);
    QRectF rect =
        SARibbonKeyTipLayout::place(QRectF(-20, 0, 40, 40), badge, bounds, SARibbonKeyTipPlacement::TopCenterInside);
    QCOMPARE(rect.left(), bounds.left());
    QVERIFY(bounds.contains(rect));
    rect = SARibbonKeyTipLayout::place(QRectF(280, 150, 40, 50), badge, bounds, SARibbonKeyTipPlacement::BottomCenterInside);
    QCOMPARE(rect.right(), bounds.right());
    QCOMPARE(rect.bottom(), bounds.bottom() - SARibbonKeyTipLayout::badgeInset());
    QVERIFY(bounds.contains(rect));
    rect = SARibbonKeyTipLayout::place(QRectF(140, -10, 20, 20), badge, bounds, SARibbonKeyTipPlacement::TopCenterInside);
    QCOMPARE(rect.top(), bounds.top());
    rect = SARibbonKeyTipLayout::place(QRectF(140, 180, 20, 20), badge, bounds, SARibbonKeyTipPlacement::BottomCenterInside);
    QCOMPARE(rect.bottom(), bounds.bottom() - SARibbonKeyTipLayout::badgeInset());
}

void TestKeyTip::layoutSmallAnchorAndBounds()
{
    const QRectF bounds(10, 10, 100, 80);
    // Anchor smaller than the badge: clamp against bounds, not the small anchor.
    const QSizeF badge(30, 20);
    const QRectF rect =
        SARibbonKeyTipLayout::place(QRectF(12, 12, 6, 6), badge, bounds, SARibbonKeyTipPlacement::BottomCenterInside);
    QCOMPARE(rect.size(), badge);
    QVERIFY(bounds.contains(rect));
    QCOMPARE(rect.left(), bounds.left());
    QCOMPARE(rect.top(), bounds.top());

    // Bounds smaller than the badge truncate it so no edge is crossed.
    const QRectF tiny(5, 5, 10, 8);
    const QRectF shrunk =
        SARibbonKeyTipLayout::place(QRectF(0, 0, 50, 50), badge, tiny, SARibbonKeyTipPlacement::TopCenterInside);
    QCOMPARE(shrunk, tiny);

    // Empty bounds produce an empty rect instead of invalid negative extents.
    const QRectF empty = SARibbonKeyTipLayout::place(
        QRectF(0, 0, 50, 50), badge, QRectF(3, 4, 0, 10), SARibbonKeyTipPlacement::BottomCenterInside);
    QVERIFY(empty.isEmpty());
    QCOMPARE(empty.topLeft(), QPointF(3, 4));
}

void TestKeyTip::layoutBatch()
{
    const QVector< SARibbonKeyTipLayoutEntry > entries = {
        { QRectF(0, 0, 100, 30), QSizeF(20, 14), SARibbonKeyTipPlacement::BottomCenterInside },
        { QRectF(200, 100, 80, 30), QSizeF(22, 16), SARibbonKeyTipPlacement::TopCenterInside }
    };
    const QVector< QRectF > rects = SARibbonKeyTipLayout::layout(entries, QRectF(0, 0, 400, 300));
    QCOMPARE(rects.size(), 2);
    QCOMPARE(rects[ 0 ],
             SARibbonKeyTipLayout::place(
                 entries[ 0 ].anchor, entries[ 0 ].badgeSize, QRectF(0, 0, 400, 300), entries[ 0 ].placement));
    QCOMPARE(rects[ 1 ].top(), 100.0 + SARibbonKeyTipLayout::badgeInset());
    QCOMPARE(rects[ 1 ].center().x(), 240.0);
}

QTEST_GUILESS_MAIN(TestKeyTip)

#include "tst_keyTip.moc"
