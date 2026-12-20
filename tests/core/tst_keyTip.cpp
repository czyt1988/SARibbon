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
