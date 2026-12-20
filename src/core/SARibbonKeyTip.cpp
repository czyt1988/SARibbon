#include <SARibbonCore/SARibbonKeyTip.h>
#include <QPair>
#include <QVector>
#include <algorithm>

namespace SARibbon
{
namespace Core
{

namespace
{
bool isAsciiAlphaNumeric(QChar ch)
{
    const ushort u = ch.unicode();
    return (u >= 'A' && u <= 'Z') || (u >= 'a' && u <= 'z') || (u >= '0' && u <= '9');
}

bool labelsConflict(const QString& a, const QString& b)
{
    return a == b || a.startsWith(b) || b.startsWith(a);
}
}  // namespace

/**
 * \if ENGLISH
 * @brief Normalise and validate a Key Tip label
 * @details Trims surrounding whitespace, upper-cases ASCII letters, accepts
 * one to three ASCII letters or digits, and treats an empty trimmed value as
 * the explicit clear command. Invalid input returns false and clears the
 * output pointer when one is supplied.
 * \endif
 *
 * \if CHINESE
 * @brief 规范化并校验 Key Tip 标签
 * @details 去除首尾空白、将 ASCII 字母转为大写，仅接受 1-3 位 ASCII 字母或数字；
 * 去空白后为空视为清除指令。非法输入返回 false，并在提供输出指针时将其清空。
 * \endif
 */
bool SARibbonKeyTip::normalize(const QString& input, QString* normalized)
{
    QString text = input.trimmed();
    if (text.isEmpty()) {
        if (normalized) {
            normalized->clear();
        }
        return true;
    }
    if (text.size() > 3) {
        if (normalized) {
            normalized->clear();
        }
        return false;
    }
    for (QChar ch : text) {
        if (!isAsciiAlphaNumeric(ch)) {
            if (normalized) {
                normalized->clear();
            }
            return false;
        }
    }
    text = text.toUpper();
    if (normalized) {
        *normalized = text;
    }
    return true;
}

/**
 * \if ENGLISH
 * @brief Resolve candidates for one Key Tip scope
 * @details Explicit candidates are checked in input order for validity,
 * duplicate labels, and prefix conflicts; a rejected explicit candidate never
 * blocks a later one. Auto-numbered candidates are then assigned the smallest
 * free digit in 1-9 that is prefix-free with every accepted label. Accepted
 * items are returned in their original candidate order.
 * \endif
 *
 * \if CHINESE
 * @brief 解析一个 Key Tip 作用域的候选集合
 * @details 显式候选按输入顺序检查合法性、重复标签与前缀冲突；被拒绝的显式候选不会阻塞后续候选。
 * 随后为自动编号候选从 1-9 分配与所有已接受标签前缀无歧义的最小可用数字。
 * 已接受条目按原始候选顺序返回。
 * \endif
 */
SARibbonKeyTipResolveResult SARibbonKeyTip::resolve(const QVector< SARibbonKeyTipItem >& candidates)
{
    SARibbonKeyTipResolveResult result;
    QVector< QPair< int, SARibbonKeyTipItem > > accepted;
    QVector< SARibbonKeyTipItem > autoCandidates;
    QVector< int > autoIndexes;
    QStringList acceptedLabels;

    // Explicit labels have priority and are accepted in collection order.
    for (int i = 0; i < candidates.size(); ++i) {
        const SARibbonKeyTipItem& candidate = candidates[ i ];
        if (candidate.autoNumbered) {
            autoCandidates.append(candidate);
            autoIndexes.append(i);
            continue;
        }
        QString label;
        QString raw = candidate.keyTip;
        if (!normalize(raw, &label) || label.isEmpty()) {
            SARibbonKeyTipRejection rejection;
            rejection.id     = candidate.id;
            rejection.keyTip = raw;
            rejection.reason = SARibbonKeyTipRejectReason::InvalidLabel;
            result.rejected.append(rejection);
            continue;
        }
        bool duplicate      = false;
        bool prefixConflict = false;
        for (const QString& acceptedLabel : acceptedLabels) {
            if (acceptedLabel == label) {
                duplicate = true;
                break;
            }
            if (labelsConflict(acceptedLabel, label)) {
                prefixConflict = true;
                break;
            }
        }
        if (duplicate || prefixConflict) {
            SARibbonKeyTipRejection rejection;
            rejection.id     = candidate.id;
            rejection.keyTip = raw;
            rejection.reason = duplicate ? SARibbonKeyTipRejectReason::DuplicateLabel
                                         : SARibbonKeyTipRejectReason::PrefixConflict;
            result.rejected.append(rejection);
            continue;
        }
        SARibbonKeyTipItem item = candidate;
        item.keyTip             = label;
        accepted.append(qMakePair(i, item));
        acceptedLabels.append(label);
    }

    // Auto-numbered candidates take the smallest remaining digit.
    for (int i = 0; i < autoCandidates.size(); ++i) {
        SARibbonKeyTipItem item = autoCandidates[ i ];
        QString assigned;
        for (char digit = '1'; digit <= '9'; ++digit) {
            const QString label(QChar::fromLatin1(digit));
            bool conflict = false;
            for (const QString& acceptedLabel : acceptedLabels) {
                if (labelsConflict(acceptedLabel, label)) {
                    conflict = true;
                    break;
                }
            }
            if (!conflict) {
                assigned = label;
                break;
            }
        }
        if (assigned.isEmpty()) {
            SARibbonKeyTipRejection rejection;
            rejection.id     = item.id;
            rejection.keyTip = item.keyTip;
            rejection.reason = SARibbonKeyTipRejectReason::AutoNumberExhausted;
            result.rejected.append(rejection);
            continue;
        }
        item.keyTip = assigned;
        accepted.append(qMakePair(autoIndexes[ i ], item));
        acceptedLabels.append(assigned);
    }

    std::sort(accepted.begin(),
              accepted.end(),
              [](const QPair< int, SARibbonKeyTipItem >& a, const QPair< int, SARibbonKeyTipItem >& b) {
                  return a.first < b.first;
              });
    result.items.reserve(accepted.size());
    for (const auto& entry : accepted) {
        result.items.append(entry.second);
    }
    return result;
}

/**
 * \if ENGLISH
 * @brief Return a short English description for a rejection reason
 * @endif
 *
 * \if CHINESE
 * @brief 返回拒绝原因的简短英文描述
 * \endif
 */
QString SARibbonKeyTip::rejectReasonText(SARibbonKeyTipRejectReason reason)
{
    switch (reason) {
    case SARibbonKeyTipRejectReason::InvalidLabel:
        return QStringLiteral("invalid label (expected 1-3 ASCII letters or digits)");
    case SARibbonKeyTipRejectReason::DuplicateLabel:
        return QStringLiteral("duplicate label");
    case SARibbonKeyTipRejectReason::PrefixConflict:
        return QStringLiteral("prefix conflict");
    case SARibbonKeyTipRejectReason::AutoNumberExhausted:
        return QStringLiteral("no free key tip digit in 1-9");
    }
    return QStringLiteral("unknown rejection");
}

}
}
