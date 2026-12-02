#ifndef SARIBBONACCESSORYBAR_H
#define SARIBBONACCESSORYBAR_H
#include "SARibbonButtonRow.h"

/**
 * \if ENGLISH
 * @brief Accessory button row pre-placed at the tab row's trailing end
 * @details Acts exactly like SARibbonButtonRow: the subclass exists only so that
 * the element factory can return a distinct type, the customization system can
 * identify the type, and the QML front end has a one-to-one named counterpart.
 * All behavioural differences live in the region role, never in this class.
 * \endif
 *
 * \if CHINESE
 * @brief 预置在标签行右端的附加按钮排
 * @details 行为与 SARibbonButtonRow 完全相同：子类存在的理由只有三个——
 * 工厂替身需要独立返回类型、定制体系需要可指向的类型、QML 前端需要一一对位的类型。
 * 差异全部活在区域的角色里，不在类里。
 * \endif
 */
class SA_RIBBON_EXPORT SARibbonAccessoryBar : public SARibbonButtonRow
{
    Q_OBJECT
public:
    // Constructor
    explicit SARibbonAccessoryBar(QWidget* parent = nullptr);
    // Destructor
    ~SARibbonAccessoryBar();
};

#endif  // SARIBBONACCESSORYBAR_H
