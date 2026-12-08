#include <QtTest>
#include <QAction>
#include "SARibbonActionsManager.h"

/**
 * \if ENGLISH
 * @brief Registration bookkeeping regression tests for SARibbonActionsManager
 * @details A command may be placed in more than one panel (and therefore belong to
 *          more than one auto-category tag). Registering the same action again must
 *          add the tag association instead of reporting a duplicate key, while a
 *          different action reusing a key must still be rejected.
 * \endif
 *
 * \if CHINESE
 * @brief SARibbonActionsManager 注册簿记回归测试
 * @details 同一个命令可以摆到多个面板（因而属于多个自动分类 tag）。再次注册同一个
 *          action 应补充 tag 关联而不是按重复 key 拒绝；不同 action 复用同一个 key
 *          仍必须拒绝。
 * \endif
 */
class SARibbonActionsManagerTest : public QObject
{
    Q_OBJECT
private slots:
    void sameActionCanJoinSeveralTags();
    void differentActionCannotReuseKey();
};

void SARibbonActionsManagerTest::sameActionCanJoinSeveralTags()
{
    SARibbonActionsManager mgr(nullptr);
    QAction act("same command");
    act.setObjectName("sameCommand");

    const int tagA = SARibbonActionsManager::UserDefineActionTag + 1;
    const int tagB = SARibbonActionsManager::UserDefineActionTag + 2;
    // Auto registration passes the objectName as an explicit key; the same key must
    // be reusable for the same action under another tag.
    const QString key = QStringLiteral("sameCommand");
    QVERIFY(mgr.registeAction(&act, tagA, key));
    QVERIFY2(mgr.registeAction(&act, tagB, key), "the same action must be registrable under another tag");
    QVERIFY(mgr.actions(tagA).contains(&act));
    QVERIFY(mgr.actions(tagB).contains(&act));
    QCOMPARE(mgr.key(&act), key);
    QCOMPARE(mgr.action(key), &act);

    // Re-registering the same tag must not duplicate the tag entry.
    QVERIFY(mgr.registeAction(&act, tagA, key));
    QCOMPARE(mgr.actions(tagA).count(&act), 1);

    // Unregistering drops the key and every tag association at once.
    mgr.unregisteAction(&act);
    QVERIFY(mgr.action(key) == nullptr);
    QVERIFY(!mgr.actions(tagA).contains(&act));
    QVERIFY(!mgr.actions(tagB).contains(&act));
}

void SARibbonActionsManagerTest::differentActionCannotReuseKey()
{
    SARibbonActionsManager mgr(nullptr);
    QAction first("first");
    first.setObjectName("sharedKey");
    QAction second("second");
    second.setObjectName("sharedKey");

    QVERIFY(mgr.registeAction(&first, SARibbonActionsManager::CommonlyUsedActionTag, QStringLiteral("sharedKey")));
    QVERIFY(!mgr.registeAction(&second, SARibbonActionsManager::CommonlyUsedActionTag, QStringLiteral("sharedKey")));
    QCOMPARE(mgr.action(QStringLiteral("sharedKey")), &first);
}

QTEST_MAIN(SARibbonActionsManagerTest)

#include "SARibbonActionsManagerTest.moc"
