#ifndef SARIBBONQUICKACCESSBAR_H
#define SARIBBONQUICKACCESSBAR_H
#include "SARibbonButtonRow.h"

/**
 * \if ENGLISH
 * @brief Quick access button row in the ribbon bar's title row leading end
 * @details Pre-created by SARibbonBar (the customization system depends on it
 * existing) and filled with frequently used commands. It is a plain
 * SARibbonButtonRow subclass: all placement semantics come from the region role,
 * never from the class.
 * \endif
 *
 * \if CHINESE
 * @brief ribbon 标题行左端的快速访问按钮排
 * @details 由 SARibbonBar 急切创建（定制体系依赖它存在），里面放常用命令。
 * 它是普通的 SARibbonButtonRow 子类：所有放置语义来自区域角色，不在类里。
 * \endif
 */
class SA_RIBBON_EXPORT SARibbonQuickAccessBar : public SARibbonButtonRow
{
    Q_OBJECT
public:
    // Constructor
    explicit SARibbonQuickAccessBar(QWidget* parent = nullptr);
    // Destructor
    ~SARibbonQuickAccessBar();
};

#endif  // SARIBBONQUICKACCESSBAR_H
