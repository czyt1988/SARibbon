#include <SARibbonCore/SARibbonKeyTipSession.h>

namespace SARibbon
{
namespace Core
{

SARibbonKeyTipSession::SARibbonKeyTipSession()
{
}

/**
 * \if ENGLISH
 * @brief Enter a root scope
 * @details An empty root leaves the session inactive and clears any previous state.
 * \endif
 *
 * \if CHINESE
 * @brief 进入根作用域
 * @details 空根不激活会话，并清理此前状态。
 * \endif
 */
bool SARibbonKeyTipSession::enter(const QVector< SARibbonKeyTipItem >& rootItems)
{
    leave();
    if (rootItems.isEmpty()) {
        return false;
    }
    Frame root;
    root.items = rootItems;
    mScopes.append(root);
    mPrefix.clear();
    rebuildVisible();
    return true;
}

/**
 * \if ENGLISH
 * @brief Push a child scope
 * @details Refuses inactive sessions and empty scopes so no invisible frame can
 * become active. The prefix is cleared for the new scope.
 * \endif
 *
 * \if CHINESE
 * @brief 压入子作用域
 * @details 非活动会话或空作用域会被拒绝，避免进入不可见层；新作用域的前缀会被清空。
 * \endif
 */
bool SARibbonKeyTipSession::pushScope(const QString& scopeId, const QVector< SARibbonKeyTipItem >& items)
{
    if (mScopes.isEmpty() || items.isEmpty()) {
        return false;
    }
    Frame frame;
    frame.scopeId = scopeId;
    frame.items   = items;
    mScopes.append(frame);
    mPrefix.clear();
    rebuildVisible();
    return true;
}

/**
 * \if ENGLISH
 * @brief Process one ASCII letter or digit against the current scope
 * @details Exact enabled hits activate or open their scope without changing the
 * prefix. Disabled hits and invalid keys leave prefix and visible items intact.
 * \endif
 *
 * \if CHINESE
 * @brief 在当前作用域处理一个 ASCII 字母或数字
 * @details 精确命中且启用的条目触发动作或打开作用域，不改变前缀；禁用命中与无效按键保持前缀与可见集不变。
 * \endif
 */
SARibbonKeyTipSession::InputOutput SARibbonKeyTipSession::input(char key)
{
    InputOutput output;
    if (mScopes.isEmpty()) {
        output.result = InputResult::Invalid;
        return output;
    }
    QChar ch = QChar::fromLatin1(key);
    if (ch >= QLatin1Char('a') && ch <= QLatin1Char('z')) {
        key = static_cast< char >(key - 'a' + 'A');
        ch  = QChar::fromLatin1(key);
    }
    if (!((ch >= QLatin1Char('A') && ch <= QLatin1Char('Z')) || (ch >= QLatin1Char('0') && ch <= QLatin1Char('9')))) {
        output.result = InputResult::Invalid;
        return output;
    }

    const QString candidate = mPrefix + ch;
    const Frame& frame      = mScopes.last();
    for (const SARibbonKeyTipItem& item : frame.items) {
        if (item.keyTip != candidate) {
            continue;
        }
        output.id = item.id;
        if (!item.enabled) {
            output.result = InputResult::Disabled;
        } else if (item.opensScope) {
            output.result = InputResult::OpenScope;
        } else {
            output.result = InputResult::Activate;
        }
        return output;
    }

    bool hasPrefixMatch = false;
    for (const SARibbonKeyTipItem& item : frame.items) {
        if (item.keyTip.startsWith(candidate)) {
            hasPrefixMatch = true;
            break;
        }
    }
    if (!hasPrefixMatch) {
        output.result = InputResult::Invalid;
        return output;
    }
    mPrefix = candidate;
    rebuildVisible();
    output.result = InputResult::Prefix;
    return output;
}

/**
 * \if ENGLISH
 * @brief Delete the last prefix character
 * @endif
 *
 * \if CHINESE
 * @brief 删除前缀的最后一个字符
 * \endif
 */
bool SARibbonKeyTipSession::backspace()
{
    if (mScopes.isEmpty() || mPrefix.isEmpty()) {
        return false;
    }
    mPrefix.chop(1);
    rebuildVisible();
    return true;
}

/**
 * \if ENGLISH
 * @brief Step back: clear prefix first, otherwise pop a scope or exit at root
 * \endif
 *
 * \if CHINESE
 * @brief 回退：先清空前缀，否则弹出一层；根层无前缀时退出
 * \endif
 */
SARibbonKeyTipSession::BackResult SARibbonKeyTipSession::back()
{
    if (mScopes.isEmpty()) {
        return BackResult::Inactive;
    }
    if (!mPrefix.isEmpty()) {
        mPrefix.clear();
        rebuildVisible();
        return BackResult::PrefixCleared;
    }
    if (mScopes.size() > 1) {
        mScopes.removeLast();
        rebuildVisible();
        return BackResult::ScopePopped;
    }
    leave();
    return BackResult::Exited;
}

/**
 * \if ENGLISH
 * @brief Clear all scopes and visible items
 * \endif
 *
 * \if CHINESE
 * @brief 清空全部作用域与可见条目
 * \endif
 */
void SARibbonKeyTipSession::leave()
{
    mScopes.clear();
    mVisibleItems.clear();
    mPrefix.clear();
}

/**
 * \if ENGLISH
 * @brief Whether a scope is active
 * \endif
 *
 * \if CHINESE
 * @brief 当前是否处于活动状态
 * \endif
 */
bool SARibbonKeyTipSession::isActive() const
{
    return !mScopes.isEmpty();
}

/**
 * \if ENGLISH
 * @brief Number of scopes in the stack
 * \endif
 *
 * \if CHINESE
 * @brief 作用域栈深度
 * \endif
 */
int SARibbonKeyTipSession::scopeDepth() const
{
    return mScopes.size();
}

/**
 * \if ENGLISH
 * @brief Identifier of the current top scope
 * \endif
 *
 * \if CHINESE
 * @brief 当前栈顶作用域的标识
 * \endif
 */
QString SARibbonKeyTipSession::scopeId() const
{
    return mScopes.isEmpty() ? QString() : mScopes.last().scopeId;
}

/**
 * \if ENGLISH
 * @brief Current prefix text
 * \endif
 *
 * \if CHINESE
 * @brief 当前前缀文本
 * \endif
 */
QString SARibbonKeyTipSession::prefix() const
{
    return mPrefix;
}

/**
 * \if ENGLISH
 * @brief All items in the current scope
 * \endif
 *
 * \if CHINESE
 * @brief 当前作用域中的全部条目
 * \endif
 */
const QVector< SARibbonKeyTipItem >& SARibbonKeyTipSession::scopeItems() const
{
    static const QVector< SARibbonKeyTipItem > empty;
    return mScopes.isEmpty() ? empty : mScopes.last().items;
}

/**
 * \if ENGLISH
 * @brief Items currently visible under the active prefix
 * \endif
 *
 * \if CHINESE
 * @brief 当前前缀下可见的条目
 * \endif
 */
const QVector< SARibbonKeyTipItem >& SARibbonKeyTipSession::visibleItems() const
{
    return mVisibleItems;
}

void SARibbonKeyTipSession::rebuildVisible()
{
    mVisibleItems.clear();
    if (mScopes.isEmpty()) {
        return;
    }
    const Frame& frame = mScopes.last();
    mVisibleItems.reserve(frame.items.size());
    for (const SARibbonKeyTipItem& item : frame.items) {
        if (item.keyTip.startsWith(mPrefix)) {
            mVisibleItems.append(item);
        }
    }
}

}
}
