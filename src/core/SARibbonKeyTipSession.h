#ifndef SARIBBONKEYTIPSESSION_H
#define SARIBBONKEYTIPSESSION_H
#include <SARibbonCore/SARibbonCoreGlobal.h>
#include <SARibbonCore/SARibbonKeyTip.h>
#include <QString>
#include <QVector>

namespace SARibbon
{
namespace Core
{

/**
 * \if ENGLISH
 * @brief Scope stack and prefix matching state machine for Key Tips
 * @details Holds only resolved pure-data items. It never handles Alt, mouse,
 * window or auto-repeat lifecycle; those belong to the front-end controllers.
 * @endif
 *
 * \if CHINESE
 * @brief Key Tips 的作用域栈与前缀匹配状态机
 * @details 只保存已解析的纯数据条目；Alt、鼠标、窗口与自动重复等生命周期由前端控制器负责。
 * \endif
 */
class SA_RIBBON_CORE_EXPORT SARibbonKeyTipSession
{
public:
    enum class InputResult
    {
        Prefix,     ///< Prefix grew and filtered the visible items
        Activate,   ///< An enabled non-scope item matched exactly
        OpenScope,  ///< An enabled scope item matched exactly
        Disabled,   ///< An exact item matched but is disabled; state is unchanged
        Invalid     ///< No item matches; state is unchanged
    };

    enum class BackResult
    {
        Inactive,       ///< Session was not active
        PrefixCleared,  ///< Non-empty prefix cleared, same scope remains
        ScopePopped,    ///< Empty prefix popped one scope, root remains if it was not the last
        Exited          ///< Empty prefix at the root scope cleared the session
    };

    struct InputOutput
    {
        InputResult result { InputResult::Invalid };
        QString id;  ///< Hit id for Activate/OpenScope/Disabled, empty otherwise
    };

    SARibbonKeyTipSession();

    // Enter a root scope; an empty root leaves the session inactive
    bool enter(const QVector< SARibbonKeyTipItem >& rootItems);
    // Push a resolved child scope with a cleared prefix
    bool pushScope(const QString& scopeId, const QVector< SARibbonKeyTipItem >& items);
    // Feed one ASCII letter or digit
    InputOutput input(char key);
    // Delete the last prefix character; returns true when the prefix changed
    bool backspace();
    // Clear prefix, pop a scope, or exit at the root
    BackResult back();
    // Clear all state
    void leave();

    // Whether a scope is currently active
    bool isActive() const;
    // Number of active scopes (0 inactive, 1 root, 2 root + child scope)
    int scopeDepth() const;
    // Identifier of the current top scope
    QString scopeId() const;
    // Current prefix text
    QString prefix() const;
    // All items in the current scope
    const QVector< SARibbonKeyTipItem >& scopeItems() const;
    // Items in the current scope whose label starts with the current prefix
    const QVector< SARibbonKeyTipItem >& visibleItems() const;

private:
    struct Frame
    {
        QString scopeId;
        QVector< SARibbonKeyTipItem > items;
    };

    void rebuildVisible();

    QVector< Frame > mScopes;
    QString mPrefix;
    QVector< SARibbonKeyTipItem > mVisibleItems;
};

}
}

#endif  // SARIBBONKEYTIPSESSION_H
