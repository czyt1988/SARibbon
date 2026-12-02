#ifndef RIBBONACCESSORYBAR_H
#define RIBBONACCESSORYBAR_H
#include "SARibbonQmlGlobal.h"
#include "SARibbonQmlButtonRow.h"

namespace SARibbonQml {

/**
 * \if ENGLISH
 * @brief Right button group: small buttons grouped on the title row's right
 * @details The QML counterpart of the widgets SARibbonButtonRow: a
 *          RibbonButtonRow the bar right-aligns on the title row (before
 *          the system-button strip), typically used for help/visibility
 *          toggles like the widgets example's right button group.
 * \endif
 *
 * \if CHINESE
 * @brief 右侧按钮组：标题行右侧成组的小按钮
 * @details 对应 widgets 侧 SARibbonButtonRow：一个
 *          RibbonButtonRow，由 bar 右对齐摆在标题行（系统按钮区之前），
 *          典型用法即 widgets 示例右侧按钮组的 help/可见性切换。
 * \endif
 */
class SA_RIBBON_QML_EXPORT RibbonAccessoryBar : public RibbonButtonRow
{
    Q_OBJECT
public:
    explicit RibbonAccessoryBar(QQuickItem* parent = nullptr);
    ~RibbonAccessoryBar() override;
};

}

#endif  // RIBBONACCESSORYBAR_H
