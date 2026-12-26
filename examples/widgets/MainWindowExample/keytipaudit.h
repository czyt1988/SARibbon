#ifndef KEYTIPAUDIT_H
#define KEYTIPAUDIT_H
#include <cstdio>

class MainWindow;

/**
 * \if ENGLISH
 * @brief Runtime Key Tip coverage audit for MainWindowExample
 * @details Walks every ribbon page, the root scope, panel-hosted button rows,
 *          the title-row rows and the dynamically rebuilt pages, then prints
 *          one coverage report. It is meant for the `--audit-keytips` switch:
 *          the report is the source of truth for the README key map.
 * \endif
 *
 * \if CHINESE
 * @brief MainWindowExample 的运行时 Key Tip 覆盖审计
 * @details 遍历每个 Ribbon 页、根层、面板内嵌按钮排、标题行按钮排以及动态重建的页面，
 *          打印一份覆盖报告。它服务于 `--audit-keytips` 开关：报告是 README 键位表的依据。
 * \endif
 */
namespace KeyTipAudit
{
/**
 * \if ENGLISH
 * @brief Run the audit, print the report to output and return whether it passed
 * @details The audit shows the window, shows every context category and switches
 *          each page in turn. It also inserts panels through the Delete page actions
 *          and destroys/recreates the first context category, so it must run in a
 *          dedicated process (the `--audit-keytips` path exits afterwards).
 * \endif
 *
 * \if CHINESE
 * @brief 运行审计、把报告打印到 output，并返回是否通过
 * @details 审计会显示窗口、显示所有上下文页签并逐页切换；还会通过 Delete 页动作插入面板，
 *          以及销毁再重建第一个上下文分类，因此必须在独立进程里运行
 *          （`--audit-keytips` 路径运行完即退出）。
 * \endif
 */
bool run(MainWindow* window, FILE* output);
}  // namespace KeyTipAudit

#endif  // KEYTIPAUDIT_H
