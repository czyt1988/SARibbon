#include "keytipaudit.h"
#include "SARibbonAccessoryBar.h"
#include "SARibbonBar.h"
#include "SARibbonButtonRow.h"
#include "SARibbonCategory.h"
#include "SARibbonColorToolButton.h"
#include "SARibbonContextCategory.h"
#include "SARibbonGallery.h"
#include "SARibbonGalleryGroup.h"
#include "mainwindow.h"
#include "SARibbonPanel.h"
#include "SARibbonPanelCompressedButton.h"
#include "SARibbonQuickAccessBar.h"
#include "SARibbonSystemButtonBar.h"
#include "SARibbonTabBar.h"
#include "SARibbonToolButton.h"
#include <SARibbonCore/SARibbonKeyTip.h>
#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QEventLoop>
#include <QHash>
#include <QKeyEvent>
#include <QMap>
#include <QSet>
#include <QTextBrowser>
#include <QTimer>
#include <QWidgetAction>
#include <QWindow>
#include <algorithm>

namespace
{
// Wide enough that no page compresses a panel: the Main page does not fit in 2880px
// and a compressed panel deliberately keeps its buttons out of the Key Tip scope.
constexpr int kAuditWidth    = 4200;
constexpr int kAuditHeight   = 1600;
constexpr int kAuditWaitMs   = 70;
constexpr const char* kObservedProperty = "saribbonExampleObserved";

// Let deferred layout (ribbon geometry, panel compression, page switches) settle.
void settle(int milliseconds = kAuditWaitMs)
{
    QEventLoop loop;
    QTimer::singleShot(milliseconds, &loop, &QEventLoop::quit);
    loop.exec();
}

QString flatText(QString text)
{
    text.replace(QLatin1Char('\n'), QLatin1Char(' '));
    text.replace(QLatin1Char('\r'), QLatin1Char(' '));
    return text.simplified();
}

QString oneLineForAudit(const QString& text)
{
    QString copy = text;
    copy.replace(QLatin1Char('\n'), QLatin1Char('|'));
    copy.replace(QLatin1Char('\r'), QLatin1Char(' '));
    if (copy.size() > 600) {
        copy = QStringLiteral("...") + copy.right(600);
    }
    return copy;
}

QString actionLabel(const QAction* action)
{
    if (!action) {
        return QStringLiteral("<null action>");
    }
    const QString objectName = action->objectName();
    const QString text       = flatText(action->text());
    if (objectName.isEmpty()) {
        return QStringLiteral("<no objectName> \"%1\"").arg(text);
    }
    if (text.isEmpty() || text == objectName) {
        return objectName;
    }
    return QStringLiteral("%1 = \"%2\"").arg(objectName, text);
}

SARibbonPanel* panelOf(const QWidget* widget)
{
    for (QWidget* parent = widget ? widget->parentWidget() : nullptr; parent; parent = parent->parentWidget()) {
        if (auto* panel = qobject_cast< SARibbonPanel* >(parent)) {
            return panel;
        }
    }
    return nullptr;
}

bool isKeyTipCommandButton(const SARibbonToolButton* button, QAction** actionOut = nullptr)
{
    if (!button) {
        return false;
    }
    if (qobject_cast< const SARibbonColorToolButton* >(button)
        || qobject_cast< const SARibbonPanelCompressedButton* >(button)) {
        return false;
    }
    QAction* action = button->defaultAction();
    if (!action || action->isSeparator() || qobject_cast< QWidgetAction* >(action)) {
        return false;
    }
    if (actionOut) {
        *actionOut = action;
    }
    return true;
}

struct CommandEntry
{
    QAction* action { nullptr };
    SARibbonToolButton* button { nullptr };
    QString panelName;
    QString buttonObjectName;
    bool fromRow { false };
    bool visible { true };
    bool observed { false };
    QString tip;
    int panelOrder { 0 };
    QPoint position;
};

struct CheckResult
{
    int buttons { 0 };
    int distinctActions { 0 };
    int missingTips { 0 };
    int hiddenButtons { 0 };
    int unobserved { 0 };
    int rowButtons { 0 };
    int compressedPanels { 0 };
    QStringList conflicts;
    QStringList notes;

    bool ok() const
    {
        return missingTips == 0 && hiddenButtons == 0 && unobserved == 0 && compressedPanels == 0 && conflicts.isEmpty()
               && notes.filter(QStringLiteral("ERROR")).isEmpty();
    }
};

struct Audit
{
    FILE* output { nullptr };
    bool verbose { true };
    QSet< QString > rootBadgeLabels;  ///< explicit root labels + quick access auto numbers of the last root audit

    void line(const QString& text = QString())
    {
        if (!output) {
            return;
        }
        const QByteArray bytes = text.toUtf8();
        fwrite(bytes.constData(), 1, static_cast< size_t >(bytes.size()), output);
        fputc('\n', output);
    }
};

// Pairwise duplicate / prefix check on explicit labels of one scope.
QStringList findLabelConflicts(const QList< QPair< QString, QString > >& labelledEntries)
{
    QStringList conflicts;
    for (int i = 0; i < labelledEntries.size(); ++i) {
        const QString& leftTip   = labelledEntries.at(i).first;
        const QString& leftOwner = labelledEntries.at(i).second;
        if (leftTip.isEmpty()) {
            continue;
        }
        for (int j = i + 1; j < labelledEntries.size(); ++j) {
            const QString& rightTip   = labelledEntries.at(j).first;
            const QString& rightOwner = labelledEntries.at(j).second;
            if (rightTip.isEmpty()) {
                continue;
            }
            if (leftTip == rightTip) {
                conflicts.append(QStringLiteral("duplicate \"%1\": %2 <-> %3").arg(leftTip, leftOwner, rightOwner));
            } else if (leftTip.startsWith(rightTip) || rightTip.startsWith(leftTip)) {
                conflicts.append(QStringLiteral("prefix \"%1\" / \"%2\": %3 <-> %4").arg(leftTip, rightTip, leftOwner, rightOwner));
            }
        }
    }
    return conflicts;
}

QList< CommandEntry > collectCommandEntries(SARibbonCategory* category, MainWindow* window)
{
    QList< CommandEntry > entries;
    if (!category || !window) {
        return entries;
    }
    QHash< SARibbonPanel*, int > panelOrder;
    const QList< SARibbonPanel* > panels = category->panelList();
    for (int i = 0; i < panels.size(); ++i) {
        panelOrder.insert(panels.at(i), i);
    }

    // findChildren reaches both the direct panel buttons and the buttons a panel-hosted
    // SARibbonButtonRow creates (the collector is being extended to cover the latter).
    const QList< SARibbonToolButton* > buttons = category->findChildren< SARibbonToolButton* >();
    for (SARibbonToolButton* button : buttons) {
        QAction* action = nullptr;
        if (!isKeyTipCommandButton(button, &action)) {
            continue;
        }
        SARibbonPanel* panel = panelOf(button);
        if (!panel) {
            continue;
        }
        CommandEntry entry;
        entry.action            = action;
        entry.button            = button;
        entry.panelName         = panel->panelName();
        if (entry.panelName.isEmpty()) {
            entry.panelName = panel->objectName();
        }
        entry.buttonObjectName  = button->objectName();
        entry.fromRow           = (qobject_cast< SARibbonButtonRow* >(button->parentWidget()) != nullptr);
        entry.visible           = button->isVisible() && button->isVisibleTo(category) && action->isVisible()
                        && panel->isVisibleTo(category);
        entry.observed          = action->property(kObservedProperty).toBool();
        entry.tip               = window->keyTipForAction(action);
        entry.panelOrder        = panelOrder.value(panel, 0);
        entry.position          = button->mapTo(category, QPoint(0, 0));
        entries.append(entry);
    }

    std::sort(entries.begin(), entries.end(), [](const CommandEntry& left, const CommandEntry& right) {
        if (left.panelOrder != right.panelOrder) {
            return left.panelOrder < right.panelOrder;
        }
        if (left.position.y() != right.position.y()) {
            return left.position.y() < right.position.y();
        }
        if (left.position.x() != right.position.x()) {
            return left.position.x() < right.position.x();
        }
        return left.buttonObjectName < right.buttonObjectName;
    });
    return entries;
}

CheckResult evaluateEntries(const QList< CommandEntry >& entries, SARibbonCategory* category)
{
    CheckResult result;
    result.buttons = entries.size();
    QHash< QAction*, int > occurrences;
    QList< QPair< QString, QString > > labelled;
    QSet< QAction* > seenActions;
    for (const CommandEntry& entry : entries) {
        occurrences[entry.action] += 1;
        if (entry.tip.isEmpty()) {
            ++result.missingTips;
        }
        if (!entry.visible) {
            ++result.hiddenButtons;
        }
        if (!entry.observed) {
            ++result.unobserved;
        }
        if (entry.fromRow) {
            ++result.rowButtons;
        }
        if (seenActions.contains(entry.action)) {
            continue;
        }
        seenActions.insert(entry.action);
        labelled.append({ entry.tip, actionLabel(entry.action) });
    }
    result.distinctActions = seenActions.size();
    result.conflicts       = findLabelConflicts(labelled);

    if (category) {
        for (SARibbonPanel* panel : category->panelList()) {
            if (panel && category->isPanelCompressed(panel)) {
                ++result.compressedPanels;
            }
        }
    }
    if (result.compressedPanels > 0) {
        result.notes.append(QStringLiteral("ERROR: %1 panel(s) compressed at %2px - widen the audit window")
                                .arg(result.compressedPanels)
                                .arg(kAuditWidth));
    }
    return result;
}

void printPageEntries(Audit& audit, const QList< CommandEntry >& entries)
{
    QHash< QAction*, int > occurrences;
    for (const CommandEntry& entry : entries) {
        occurrences[entry.action] += 1;
    }
    for (const CommandEntry& entry : entries) {
        QString flags;
        if (entry.fromRow) {
            flags += QStringLiteral(", row");
        }
        if (occurrences.value(entry.action) > 1) {
            flags += QStringLiteral(", shared action x%1").arg(occurrences.value(entry.action));
        }
        if (!entry.visible) {
            flags += QStringLiteral(", HIDDEN");
        }
        if (!entry.observed) {
            flags += QStringLiteral(", NO LOG");
        }
        audit.line(QStringLiteral("  %1  %2  [%3%4]")
                       .arg(entry.tip.isEmpty() ? QStringLiteral("---") : entry.tip, actionLabel(entry.action).leftJustified(46),
                            entry.panelName, flags));
    }
}

CheckResult auditPage(Audit& audit, MainWindow* window, SARibbonCategory* category, bool printDetails)
{
    CheckResult result;
    SARibbonBar* bar = window ? window->ribbonBar() : nullptr;
    if (!category) {
        result.notes.append(QStringLiteral("ERROR: null category"));
        return result;
    }
    if (!bar) {
        result.notes.append(QStringLiteral("ERROR: null ribbon bar"));
        return result;
    }
    const int index = bar->categoryIndex(category);
    if (index < 0) {
        result.notes.append(QStringLiteral("ERROR: page \"%1\" is not reachable from the tab bar").arg(category->categoryName()));
    } else {
        if (bar->currentIndex() != index) {
            bar->setCurrentIndex(index);
            settle();
        }
    }
    const QList< CommandEntry > entries = collectCommandEntries(category, window);
    result                              = evaluateEntries(entries, category);

    QString title = QStringLiteral("== %1 [%2] == buttons=%3 actions=%4 rows=%5 missing=%6 conflicts=%7 hidden=%8 unobserved=%9")
                        .arg(category->categoryName(),
                             category->keyTip().isEmpty() ? QStringLiteral("---") : category->keyTip())
                        .arg(result.buttons)
                        .arg(result.distinctActions)
                        .arg(result.rowButtons)
                        .arg(result.missingTips)
                        .arg(result.conflicts.size())
                        .arg(result.hiddenButtons)
                        .arg(result.unobserved);
    if (!result.ok()) {
        title += QStringLiteral("  <-- FAIL");
    }
    audit.line(title);
    for (const QString& note : result.notes) {
        audit.line(QStringLiteral("  %1").arg(note));
    }
    for (const QString& conflict : result.conflicts) {
        audit.line(QStringLiteral("  CONFLICT: %1").arg(conflict));
    }
    if (printDetails) {
        printPageEntries(audit, entries);
    }
    return result;
}

struct RootEntry
{
    QString tip;
    QString owner;
    QString source;
};

struct RootCheck
{
    int missingTips { 0 };
    int conflicts { 0 };
    int tabs { 0 };
    int explicitLabels { 0 };
    int qatItems { 0 };
    QStringList conflictNotes;
    QStringList notes;
    QList< RootEntry > entries;

    bool ok() const { return missingTips == 0 && conflicts == 0; }
};

QString nextAutoNumber(const QSet< QString >& explicitLabels, int* nextCandidate)
{
    for (int digit = *nextCandidate; digit <= 9; ++digit) {
        const QString label = QString::number(digit);
        if (!explicitLabels.contains(label)) {
            *nextCandidate = digit + 1;
            return label;
        }
    }
    return QString();
}

RootCheck auditRoot(Audit& audit, MainWindow* window, SARibbonBar* bar)
{
    RootCheck result;
    audit.rootBadgeLabels.clear();
    SARibbonTabBar* tabBar = bar->ribbonTabBar();

    // 1. Application button.
    if (QAbstractButton* appButton = bar->applicationButton()) {
        if (appButton->isVisible()) {
            RootEntry entry;
            entry.tip    = bar->applicationButtonKeyTip();
            entry.owner  = QStringLiteral("application button");
            entry.source = QStringLiteral("application");
            result.entries.append(entry);
        }
    }

    // 2. Visible tabs (including the shown context tabs).
    if (tabBar) {
        for (int i = 0; i < tabBar->count(); ++i) {
            SARibbonCategory* category = bar->categoryByIndex(i);
            if (!category) {
                continue;
            }
            RootEntry entry;
            entry.tip    = category->keyTip();
            entry.owner  = QStringLiteral("tab \"%1\"").arg(category->categoryName());
            entry.source = QStringLiteral("tab");
            result.entries.append(entry);
            ++result.tabs;
        }
    }

    // 3. Non-QAT button rows: user rows in the four bar regions, the accessory row and
    //    the custom buttons in the window caption row (SARibbonSystemButtonBar).
    QList< QPair< SARibbonButtonRow*, QString > > rows;
    using Region              = SARibbon::Core::SARibbonBarRegion;
    const Region regionList[] = {
        Region::TitleRowLeading, Region::TitleRowTrailing, Region::TabRowLeading, Region::TabRowTrailing
    };
    for (Region region : regionList) {
        const QList< SARibbonButtonRow* > regionRows = bar->buttonRows(region);
        for (SARibbonButtonRow* row : regionRows) {
            rows.append({ row, QStringLiteral("button row") });
        }
    }
    if (SARibbonAccessoryBar* accessory = bar->findChild< SARibbonAccessoryBar* >(QStringLiteral("objSARibbonAccessoryBar"))) {
        rows.append({ accessory, QStringLiteral("accessory row") });
    }
    if (SARibbonSystemButtonBar* systemBar = window->windowButtonBar()) {
        if (SARibbonButtonRow* systemRow = systemBar->findChild< SARibbonButtonRow* >(QStringLiteral("SASystemButtonGroup"))) {
            rows.append({ systemRow, QStringLiteral("window button row") });
        }
    }
    for (const auto& rowPair : rows) {
        SARibbonButtonRow* row = rowPair.first;
        if (!row || !row->isVisible()) {
            continue;
        }
        const QString source            = rowPair.second;
        const QList< QAction* > actions = row->actions();
        for (QAction* action : actions) {
            if (!action || action->isSeparator() || qobject_cast< QWidgetAction* >(action)) {
                continue;
            }
            SARibbonToolButton* button = qobject_cast< SARibbonToolButton* >(row->widgetForAction(action));
            if (!button || button->defaultAction() != action || qobject_cast< SARibbonColorToolButton* >(button)) {
                continue;
            }
            if (!button->isVisible() || !action->isVisible()) {
                continue;
            }
            RootEntry entry;
            entry.tip    = window->keyTipForAction(action);
            entry.owner  = actionLabel(action);
            entry.source = source;
            result.entries.append(entry);
        }
    }

    // 4. Quick access bar: auto-numbered 1-9 after all explicit root labels.
    QSet< QString > explicitLabels;
    for (const RootEntry& entry : result.entries) {
        if (!entry.tip.isEmpty()) {
            explicitLabels.insert(entry.tip);
        }
        if (entry.tip.isEmpty()) {
            ++result.missingTips;
        }
    }
    result.explicitLabels = explicitLabels.size();

    QList< QPair< QString, QString > > labelled;
    for (const RootEntry& entry : result.entries) {
        labelled.append({ entry.tip, entry.owner });
    }
    result.conflictNotes = findLabelConflicts(labelled);
    result.conflicts     = result.conflictNotes.size();

    QList< QPair< QString, QString > > qatNumbering;
    if (SARibbonQuickAccessBar* qat = bar->quickAccessBar()) {
        int nextDigit = 1;
        const QList< QAction* > actions = qat->actions();
        for (QAction* action : actions) {
            if (!action || action->isSeparator() || qobject_cast< QWidgetAction* >(action)) {
                continue;
            }
            SARibbonToolButton* button = qobject_cast< SARibbonToolButton* >(qat->widgetForAction(action));
            if (!button || button->defaultAction() != action || qobject_cast< SARibbonColorToolButton* >(button)) {
                continue;
            }
            if (!button->isVisible() || !action->isVisible()) {
                continue;
            }
            ++result.qatItems;
            const QString number = nextAutoNumber(explicitLabels, &nextDigit);
            if (!number.isEmpty()) {
                qatNumbering.append({ number, actionLabel(action) });
            }
        }
    }

    audit.line(QStringLiteral("Root scope: %1 tabs, %2 explicit commands, %3 quick access commands")
                   .arg(result.tabs)
                   .arg(result.explicitLabels)
                   .arg(result.qatItems));
    for (const RootEntry& entry : result.entries) {
        audit.line(QStringLiteral("  %1  %2  (%3)").arg(entry.tip.isEmpty() ? QStringLiteral("---") : entry.tip, entry.owner, entry.source));
    }
    QStringList qatParts;
    for (const auto& pair : qatNumbering) {
        qatParts.append(QStringLiteral("%1=%2").arg(pair.first, pair.second));
        audit.rootBadgeLabels.insert(pair.first);
    }
    for (const RootEntry& entry : result.entries) {
        if (!entry.tip.isEmpty()) {
            audit.rootBadgeLabels.insert(entry.tip);
        }
    }
    audit.line(QStringLiteral("  QAT auto: %1").arg(qatParts.join(QStringLiteral(", "))));
    for (const QString& conflict : result.conflictNotes) {
        audit.line(QStringLiteral("  CONFLICT: %1").arg(conflict));
    }
    audit.line(QStringLiteral("  root missing=%1 conflicts=%2%3")
                   .arg(result.missingTips)
                   .arg(result.conflicts)
                   .arg(result.ok() ? QString() : QStringLiteral("  <-- FAIL")));
    return result;
}

struct UnsupportedStats
{
    int colorButtons { 0 };
    int galleries { 0 };
    int galleryItems { 0 };
    int panelOptionButtons { 0 };
    int customWidgets { 0 };
    int quickAccessMenus { 0 };
    QMap< QString, int > customWidgetKinds;
};

UnsupportedStats collectUnsupported(SARibbonBar* bar)
{
    UnsupportedStats stats;
    QSet< QWidgetAction* > seenWidgetActions;
    const QList< SARibbonCategory* > categories = bar->categoryPages(true);
    for (SARibbonCategory* category : categories) {
        stats.colorButtons += category->findChildren< SARibbonColorToolButton* >().size();
        const QList< SARibbonGallery* > galleries = category->findChildren< SARibbonGallery* >();
        stats.galleries += galleries.size();
        for (SARibbonGallery* gallery : galleries) {
            const QList< SARibbonGalleryGroup* > groups = gallery->findChildren< SARibbonGalleryGroup* >();
            for (SARibbonGalleryGroup* group : groups) {
                if (QActionGroup* actionGroup = group->actionGroup()) {
                    stats.galleryItems += actionGroup->actions().size();
                }
            }
        }
        for (SARibbonPanel* panel : category->panelList()) {
            if (!panel) {
                continue;
            }
            if (panel->isHaveOptionAction()) {
                ++stats.panelOptionButtons;
            }
            const QList< QAction* > panelActions = panel->actions();
            for (QAction* action : panelActions) {
                QWidgetAction* widgetAction = qobject_cast< QWidgetAction* >(action);
                if (!widgetAction || seenWidgetActions.contains(widgetAction)) {
                    continue;
                }
                seenWidgetActions.insert(widgetAction);
                QWidget* widget = widgetAction->defaultWidget();
                if (qobject_cast< SARibbonButtonRow* >(widget) || qobject_cast< SARibbonGallery* >(widget)) {
                    // Panel button rows are covered through their buttons; the gallery is
                    // counted above and its items are not Key Tip targets.
                    continue;
                }
                if (qobject_cast< SARibbonColorToolButton* >(widget)) {
                    // Already counted in the SARibbonColorToolButton bucket above.
                    continue;
                }
                ++stats.customWidgets;
                const QString kind = widget ? QString::fromLatin1(widget->metaObject()->className()) : QStringLiteral("QWidgetAction");
                stats.customWidgetKinds[kind] += 1;
            }
        }
    }
    if (SARibbonQuickAccessBar* qat = bar->quickAccessBar()) {
        const QList< QAction* > qatActions = qat->actions();
        for (QAction* action : qatActions) {
            if (action && !action->isSeparator() && action->menu()) {
                ++stats.quickAccessMenus;
            }
        }
    }
    return stats;
}

void printUnsupported(Audit& audit, SARibbonBar* bar)
{
    const UnsupportedStats stats = collectUnsupported(bar);
    audit.line();
    audit.line(QStringLiteral("Not Key Tip targets (by design / collector exclusions):"));
    audit.line(QStringLiteral("  SARibbonColorToolButton: %1").arg(stats.colorButtons));
    audit.line(QStringLiteral("  SARibbonGallery: %1 gallery / %2 items (items live in a popup list)")
                   .arg(stats.galleries)
                   .arg(stats.galleryItems));
    audit.line(QStringLiteral("  panel option buttons (SARibbonPanelOptionButton): %1").arg(stats.panelOptionButtons));
    QStringList kindParts;
    for (auto it = stats.customWidgetKinds.cbegin(); it != stats.customWidgetKinds.cend(); ++it) {
        kindParts.append(QStringLiteral("%1 x%2").arg(it.key()).arg(it.value()));
    }
    audit.line(QStringLiteral("  custom widgets wrapped in QWidgetAction: %1 (%2)")
                   .arg(stats.customWidgets)
                   .arg(kindParts.join(QStringLiteral(", "))));
    audit.line(QStringLiteral("  menu items inside the %1 quick-access menu buttons: not collected (the QAT menu buttons themselves "
                              "are collected as auto-numbered badges)")
                   .arg(stats.quickAccessMenus));
    audit.line(QStringLiteral("  application button backstage items, popup menu items, gallery popup widgets: not collected"));
    audit.line(QStringLiteral("  system caption buttons (minimize/maximize/close): plain QToolButtons, never registered"));
    audit.line(QStringLiteral("  compressed-panel popup buttons: their panels are skipped while compressed"));
}

struct Summary
{
    int pages { 0 };
    int buttons { 0 };
    int distinctActions { 0 };
    int missing { 0 };
    int hidden { 0 };
    int unobserved { 0 };
    int conflicts { 0 };
    int rowButtons { 0 };
    int compressed { 0 };
    bool rootOk { false };
    bool ok() const
    {
        return missing == 0 && hidden == 0 && unobserved == 0 && conflicts == 0 && compressed == 0 && rootOk;
    }
};

Summary auditAll(Audit& audit, MainWindow* window, SARibbonBar* bar, bool printDetails)
{
    Summary summary;
    for (SARibbonContextCategory* context : bar->contextCategoryList()) {
        if (!bar->isContextCategoryVisible(context)) {
            bar->showContextCategory(context);
            settle(60);
        }
    }
    settle(120);

    SARibbonTabBar* tabBar = bar->ribbonTabBar();
    QList< SARibbonCategory* > pages;
    for (int i = 0; tabBar && i < tabBar->count(); ++i) {
        if (SARibbonCategory* category = bar->categoryByIndex(i)) {
            pages.append(category);
        }
    }
    for (SARibbonCategory* category : bar->categoryPages(true)) {
        if (category && !pages.contains(category)) {
            audit.line(QStringLiteral("page \"%1\" is not reachable from the tab bar").arg(category->categoryName()));
            summary.rootOk = false;
        }
    }

    for (SARibbonCategory* category : pages) {
        const CheckResult pageResult = auditPage(audit, window, category, printDetails);
        ++summary.pages;
        summary.buttons += pageResult.buttons;
        summary.distinctActions += pageResult.distinctActions;
        summary.missing += pageResult.missingTips;
        summary.hidden += pageResult.hiddenButtons;
        summary.unobserved += pageResult.unobserved;
        summary.conflicts += pageResult.conflicts.size();
        summary.rowButtons += pageResult.rowButtons;
        summary.compressed += pageResult.compressedPanels;
    }

    const RootCheck root = auditRoot(audit, window, bar);
    summary.rootOk       = root.ok();
    return summary;
}

void printSummary(Audit& audit, const QString& title, const Summary& summary)
{
    audit.line(QStringLiteral("%1: pages=%2 buttons=%3 distinctActions=%4 rowButtons=%5 missing=%6 conflicts=%7 hidden=%8 "
                              "unobserved=%9 compressed=%10 root=%11 -> %12")
                   .arg(title)
                   .arg(summary.pages)
                   .arg(summary.buttons)
                   .arg(summary.distinctActions)
                   .arg(summary.rowButtons)
                   .arg(summary.missing)
                   .arg(summary.conflicts)
                   .arg(summary.hidden)
                   .arg(summary.unobserved)
                   .arg(summary.compressed)
                   .arg(summary.rootOk ? QStringLiteral("ok") : QStringLiteral("FAIL"))
                   .arg(summary.ok() ? QStringLiteral("PASS") : QStringLiteral("FAIL")));
}

// Qt5 and Qt6 (and different fonts/DPI settings) measure the ribbon panels differently.
// Start at the documented 4200x1600 and widen the window until every page shows all of its
// panels; a compressed panel deliberately drops its buttons from the Key Tip scope, so the
// coverage audit must run wide enough. Returns the final width.
void ensureAuditWindowFits(Audit& audit, MainWindow* window, SARibbonBar* bar, int* widthInOut)
{
    if (!window || !bar || !widthInOut) {
        return;
    }
    for (int attempt = 0; attempt < 10; ++attempt) {
        bool tight = false;
        SARibbonTabBar* tabBar = bar->ribbonTabBar();
        QList< SARibbonCategory* > pages;
        for (int i = 0; tabBar && i < tabBar->count(); ++i) {
            if (SARibbonCategory* category = bar->categoryByIndex(i)) {
                pages.append(category);
            }
        }
        for (SARibbonCategory* category : pages) {
            const int index = bar->categoryIndex(category);
            if (index < 0) {
                continue;
            }
            bar->setCurrentIndex(index);
            settle(55);
            for (SARibbonPanel* panel : category->panelList()) {
                if (panel && category->isPanelCompressed(panel)) {
                    tight = true;
                    break;
                }
            }
            if (!tight) {
                const QList< CommandEntry > entries = collectCommandEntries(category, window);
                for (const CommandEntry& entry : entries) {
                    if (!entry.visible) {
                        tight = true;
                        break;
                    }
                }
            }
            if (tight) {
                break;
            }
        }
        if (!tight) {
            return;
        }
        *widthInOut += 640;
        audit.line(QStringLiteral("  (some panels compress at %1px - widening the audit window to %2px)").arg(window->width()).arg(*widthInOut));
        window->resize(*widthInOut, window->height());
        settle(140);
    }
    audit.line(QStringLiteral("  WARNING: panels still compress at %1px; the audit window may be narrower than this layout needs").arg(*widthInOut));
}

bool auditDynamicInsert(Audit& audit, MainWindow* window)
{
    SARibbonBar* bar = window->ribbonBar();
    audit.line();
    audit.line(QStringLiteral("Dynamic check 1: panels inserted from the Delete page"));
    SARibbonCategory* category = bar->categoryByObjectName(QStringLiteral("categoryDelete"));
    if (!category) {
        audit.line(QStringLiteral("  FAIL: categoryDelete not found"));
        return false;
    }
    const int index = bar->categoryIndex(category);
    if (index >= 0) {
        bar->setCurrentIndex(index);
        settle();
    }
    const QList< CommandEntry > before = collectCommandEntries(category, window);
    QSet< QAction* > beforeActions;
    QHash< QString, QAction* > actionsByObjectName;
    for (const CommandEntry& entry : before) {
        beforeActions.insert(entry.action);
        actionsByObjectName.insert(entry.action->objectName(), entry.action);
    }

    const QStringList triggers = { QStringLiteral("actionInsertPanelAt0"),
                                   QStringLiteral("actionInsertPanelAtEnd"),
                                   QStringLiteral("actionInsertPanelAtNegativeOne"),
                                   QStringLiteral("actionInsertPanelAtEnd") };
    bool triggeredAll = true;
    for (const QString& triggerName : triggers) {
        QAction* action = actionsByObjectName.value(triggerName);
        if (!action) {
            audit.line(QStringLiteral("  FAIL: trigger action \"%1\" not found").arg(triggerName));
            triggeredAll = false;
            continue;
        }
        action->trigger();
        settle(25);
    }
    settle(120);

    const QList< CommandEntry > after = collectCommandEntries(category, window);
    const CheckResult result          = evaluateEntries(after, category);
    QList< CommandEntry > added;
    for (const CommandEntry& entry : after) {
        if (!beforeActions.contains(entry.action)) {
            added.append(entry);
        }
    }
    audit.line(QStringLiteral("  triggered %1 insert actions -> %2 new buttons on Delete page")
                   .arg(triggers.size())
                   .arg(added.size()));
    for (const CommandEntry& entry : added) {
        audit.line(QStringLiteral("    %1  %2  [%3]").arg(entry.tip.isEmpty() ? QStringLiteral("---") : entry.tip,
                                                         actionLabel(entry.action), entry.panelName));
    }
    const bool countOk = triggeredAll && added.size() == triggers.size();
    if (!countOk) {
        audit.line(QStringLiteral("  FAIL: expected %1 new buttons, got %2").arg(triggers.size()).arg(added.size()));
    }
    for (const QString& conflict : result.conflicts) {
        audit.line(QStringLiteral("  CONFLICT: %1").arg(conflict));
    }
    const bool ok = countOk && result.ok() && result.buttons == before.size() + triggers.size();
    audit.line(QStringLiteral("  Delete page now: buttons=%1 missing=%2 conflicts=%3 hidden=%4 unobserved=%5 -> %6")
                   .arg(result.buttons)
                   .arg(result.missingTips)
                   .arg(result.conflicts.size())
                   .arg(result.hiddenButtons)
                   .arg(result.unobserved)
                   .arg(ok ? QStringLiteral("PASS") : QStringLiteral("FAIL")));
    return ok;
}

bool auditContextRecreate(Audit& audit, MainWindow* window, SARibbonBar* bar)
{
    audit.line();
    audit.line(QStringLiteral("Dynamic check 2: destroy and recreate the first context category"));
    QAction* showAction   = window->findChild< QAction* >(QStringLiteral("actionShowContext"));
    QAction* deleteAction = window->findChild< QAction* >(QStringLiteral("actionDeleteContext"));
    if (!showAction || !deleteAction) {
        audit.line(QStringLiteral("  FAIL: context trigger actions not found (actionShowContext / actionDeleteContext)"));
        return false;
    }
    SARibbonCategory* mainCategory = bar->categoryByObjectName(QStringLiteral("categoryMain"));
    const int mainIndex            = bar->categoryIndex(mainCategory);
    if (mainIndex >= 0) {
        bar->setCurrentIndex(mainIndex);
        settle();
    }
    deleteAction->trigger();
    settle(120);
    const int contextsAfterDelete = bar->contextCategoryList().size();
    showAction->trigger();
    settle(160);
    const int contextsAfterShow = bar->contextCategoryList().size();
    for (SARibbonContextCategory* context : bar->contextCategoryList()) {
        if (!bar->isContextCategoryVisible(context)) {
            bar->showContextCategory(context);
            settle(60);
        }
    }
    settle(120);

    const Summary recreated = auditAll(audit, window, bar, false);
    printSummary(audit, QStringLiteral("After context recreate"), recreated);
    const bool countsOk = (contextsAfterDelete == 1 && contextsAfterShow == 2);
    if (!countsOk) {
        audit.line(QStringLiteral("  FAIL: context category count after delete/show = %1/%2 (expected 1/2)")
                       .arg(contextsAfterDelete)
                       .arg(contextsAfterShow));
    }
    const bool ok = countsOk && recreated.ok();
    audit.line(QStringLiteral("  context pages recreated and re-audited -> %1").arg(ok ? QStringLiteral("PASS") : QStringLiteral("FAIL")));
    return ok;
}

QSet< QString > expectedCommandBadgeLabels(MainWindow* window, SARibbonCategory* category)
{
    QSet< QString > labels;
    if (!window || !category) {
        return labels;
    }
    const QList< CommandEntry > entries = collectCommandEntries(category, window);
    for (const CommandEntry& entry : entries) {
        if (entry.visible && !entry.tip.isEmpty()) {
            labels.insert(entry.tip);
        }
    }
    return labels;
}

QVariantList overlayBadgeModel(MainWindow* window)
{
    QVariantList model;
    if (!window) {
        return model;
    }
    QWidget* overlay = window->findChild< QWidget* >(QStringLiteral("SARibbonKeyTipOverlay"));
    if (!overlay || !overlay->isVisible()) {
        return model;
    }
    return overlay->property("keyTipModel").toList();
}

QStringList overlayBadgeTexts(MainWindow* window)
{
    QStringList texts;
    for (const QVariant& raw : overlayBadgeModel(window)) {
        const QString text = raw.toMap().value(QStringLiteral("text")).toString();
        if (!text.isEmpty()) {
            texts.append(text);
        }
    }
    return texts;
}

bool overlayBadgeEnabled(MainWindow* window, const QString& text, bool* found = nullptr)
{
    if (found) {
        *found = false;
    }
    for (const QVariant& raw : overlayBadgeModel(window)) {
        const QVariantMap entry = raw.toMap();
        if (entry.value(QStringLiteral("text")).toString() == text) {
            if (found) {
                *found = true;
            }
            return entry.value(QStringLiteral("enabled")).toBool();
        }
    }
    return false;
}

QSet< QString > overlayBadgeLabels(MainWindow* window)
{
    QSet< QString > labels;
    for (const QString& text : overlayBadgeTexts(window)) {
        labels.insert(text);
    }
    return labels;
}

QString labelSetDifference(const QSet< QString >& expected, const QSet< QString >& actual)
{
    QStringList missing;
    QStringList extra;
    for (const QString& label : expected) {
        if (!actual.contains(label)) {
            missing.append(label);
        }
    }
    for (const QString& label : actual) {
        if (!expected.contains(label)) {
            extra.append(label);
        }
    }
    missing.sort();
    extra.sort();
    return QStringLiteral("missing=[%1] extra=[%2]").arg(missing.join(QLatin1Char(',')), extra.join(QLatin1Char(',')));
}

void sendKeyTap(QWidget* target, int key, const QString& text = QString(), Qt::KeyboardModifiers modifiers = Qt::NoModifier)
{
    if (!target) {
        return;
    }
    QKeyEvent press(QEvent::KeyPress, key, modifiers, text);
    QApplication::sendEvent(target, &press);
    QCoreApplication::processEvents();
    QKeyEvent release(QEvent::KeyRelease, key, modifiers, text);
    QApplication::sendEvent(target, &release);
    QCoreApplication::processEvents();
}

// End-to-end response check: enter Key Tips through real key events and compare the badges
// the overlay actually shows with the audited table. Skipped when the platform cannot give
// the offscreen window keyboard focus (the structural audit above still runs and fails
// independently in that case).
bool auditResponseProbe(Audit& audit, MainWindow* window, SARibbonBar* bar)
{
    audit.line();
    audit.line(QStringLiteral("Response probe: actual overlay badges, multi-letter input, menu, disabled and QAT paths"));
    if (!window || !bar) {
        audit.line(QStringLiteral("  FAIL: window or ribbon bar is null"));
        return false;
    }
    auto ensureActive = [ & ]() {
        QWindow* handle = window->windowHandle();
        if (window->isActiveWindow() && QApplication::focusWindow() == handle) {
            return;
        }
        window->activateWindow();
        if (handle) {
            handle->requestActivate();
        }
        QApplication::setActiveWindow(window);
        settle(120);
    };
    ensureActive();
    if (!window->isActiveWindow()) {
        audit.line(QStringLiteral("  FAIL: this platform could not activate the window; the end-to-end overlay probe is required "
                                  "for a PASS (run --audit-keytips on an interactive desktop)"));
        return false;
    }
    QTextBrowser* logView = window->findChild< QTextBrowser* >();
    if (!logView) {
        audit.line(QStringLiteral("  FAIL: the log view (QTextBrowser) was not found"));
        return false;
    }

    bool ok = true;
    auto check = [ & ](bool condition, const QString& passText, const QString& failText) {
        if (condition) {
            audit.line(QStringLiteral("  ok: %1").arg(passText));
        } else {
            ok = false;
            audit.line(QStringLiteral("  FAIL: %1").arg(failText));
        }
    };
    auto finish = [ & ]() {
        if (QWidget* popup = QApplication::activePopupWidget()) {
            popup->close();
            settle(40);
        }
        for (int i = 0; i < 3 && bar->isKeyTipsActive(); ++i) {
            sendKeyTap(window, Qt::Key_Escape);
            settle(25);
        }
        if (bar->isKeyTipsActive()) {
            sendKeyTap(window, Qt::Key_Alt);
        }
        settle(40);
    };
    auto enterRoot = [ & ]() -> bool {
        // Closing a popup menu can leave the offscreen platform without a focus window;
        // give the main window the keyboard back before the next Alt.
        ensureActive();
        sendKeyTap(window, Qt::Key_Alt);
        settle(50);
        return bar->isKeyTipsActive();
    };

    // 1. Root badges: F + 11 tabs + 2 accessory + 2 caption + QAT 1-8.
    // rootBadgeLabels holds the explicit labels plus auto numbers from the last auditRoot().
    if (!enterRoot()) {
        audit.line(QStringLiteral("  FAIL: the window is active but Key Tips did not start on this platform"));
        return false;
    }
    QSet< QString > actual = overlayBadgeLabels(window);
    check(actual == audit.rootBadgeLabels,
          QStringLiteral("root overlay shows all %1 badges (F, 11 tabs, accessory A/V, caption G/W, QAT 1-8)").arg(actual.size()),
          QStringLiteral("root overlay differs from the root audit: %1").arg(labelSetDifference(audit.rootBadgeLabels, actual)));

    // 2. Other scope: 17 badges, including the 7 buttons of the two panel-hosted SARibbonButtonRows.
    sendKeyTap(window, Qt::Key_O, QStringLiteral("o"));
    settle(60);
    SARibbonCategory* other = bar->categoryByObjectName(QStringLiteral("categoryOther"));
    QSet< QString > expected = expectedCommandBadgeLabels(window, other);
    actual                    = overlayBadgeLabels(window);
    check(actual == expected,
          QStringLiteral("O opened Other with %1 badges, including the 7 panel-row buttons").arg(actual.size()),
          QStringLiteral("Other overlay differs from the audited table: %1").arg(labelSetDifference(expected, actual)));
    sendKeyTap(window, Qt::Key_Escape);
    settle(40);

    // 3. H -> O -> T: two-letter prefix narrowing and a command without a dedicated slot.
    int cursor = logView->toPlainText().size();
    sendKeyTap(window, Qt::Key_H, QStringLiteral("h"));
    settle(60);
    SARibbonCategory* mainCategory = bar->categoryByObjectName(QStringLiteral("categoryMain"));
    expected                       = expectedCommandBadgeLabels(window, mainCategory);
    actual                         = overlayBadgeLabels(window);
    check(actual == expected,
          QStringLiteral("H opened Main with %1 badges").arg(actual.size()),
          QStringLiteral("Main overlay differs from the audited table: %1").arg(labelSetDifference(expected, actual)));
    sendKeyTap(window, Qt::Key_O, QStringLiteral("o"));
    settle(35);
    QSet< QString > narrowedExpected;
    narrowedExpected << QStringLiteral("OI") << QStringLiteral("OT");
    actual = overlayBadgeLabels(window);
    check(actual == narrowedExpected,
          QStringLiteral("prefix O narrowed the visible badges to OI/OT"),
          QStringLiteral("prefix O overlay differs: %1").arg(labelSetDifference(narrowedExpected, actual)));
    sendKeyTap(window, Qt::Key_T, QStringLiteral("t"));
    settle(45);
    QString tail = logView->toPlainText().mid(cursor);
    check(!bar->isKeyTipsActive()
              && tail.contains(QStringLiteral("[command] objectName=\"ToolButtonTextOnly\" text=\"Text Only\"")),
          QStringLiteral("OT triggered 'ToolButtonTextOnly' and closed Key Tips; the generic [command] log made it observable"),
          QStringLiteral("OT did not leave the expected [command] log line / Key Tips state. Tail: %1").arg(oneLineForAudit(tail)));

    // 4. H -> M -> P: a menu button opens its menu and does not trigger its main action.
    cursor = logView->toPlainText().size();
    if (!enterRoot()) {
        check(false, QString(), QStringLiteral("could not re-enter Key Tips for the menu check"));
        return false;
    }
    sendKeyTap(window, Qt::Key_H, QStringLiteral("h"));
    settle(45);
    sendKeyTap(window, Qt::Key_M, QStringLiteral("m"));
    settle(35);
    QTimer::singleShot(90, []() {
        if (QWidget* popup = QApplication::activePopupWidget()) {
            popup->close();
        }
    });
    sendKeyTap(window, Qt::Key_P, QStringLiteral("p"));
    settle(180);
    if (QWidget* popup = QApplication::activePopupWidget()) {
        popup->close();
        settle(40);
    }
    tail = logView->toPlainText().mid(cursor);
    check(tail.contains(QStringLiteral("[menu] objectName=\"menuToolButtonDemo\""))
              && !tail.contains(QStringLiteral("[command] objectName=\"Menu Button Popup\"")),
          QStringLiteral("MP opened menuToolButtonDemo; the [menu] log proves the response and the main action was not triggered"),
          QStringLiteral("menu response differs (expected [menu] line, no [command] for Menu Button Popup). Tail: %1").arg(oneLineForAudit(tail)));
    check(!bar->isKeyTipsActive(), QStringLiteral("opening the menu closed Key Tips"), QStringLiteral("Key Tips remained active after the menu opened"));

    // 5. L -> D: disabled badge stays visible/muted, beeps, keeps the scope and triggers nothing.
    cursor = logView->toPlainText().size();
    if (!enterRoot()) {
        check(false, QString(), QStringLiteral("could not re-enter Key Tips for the disabled check"));
        return false;
    }
    sendKeyTap(window, Qt::Key_L, QStringLiteral("l"));
    settle(60);
    SARibbonCategory* page1 = bar->categoryByObjectName(QStringLiteral("context1Page1"));
    expected               = expectedCommandBadgeLabels(window, page1);
    actual                 = overlayBadgeLabels(window);
    check(actual == expected,
          QStringLiteral("L opened context1 Page1 with %1 badges").arg(actual.size()),
          QStringLiteral("context1 Page1 overlay differs: %1").arg(labelSetDifference(expected, actual)));
    bool disabledBadgeFound = false;
    const bool disabledBadgeEnabled = overlayBadgeEnabled(window, QStringLiteral("D"), &disabledBadgeFound);
    check(disabledBadgeFound && !disabledBadgeEnabled,
          QStringLiteral("the disabled D command shows a muted (enabled=false) badge"),
          QStringLiteral("D badge is missing or reported as enabled"));
    sendKeyTap(window, Qt::Key_D, QStringLiteral("d"));
    settle(45);
    tail = logView->toPlainText().mid(cursor);
    check(bar->isKeyTipsActive() && !tail.contains(QStringLiteral("[command] objectName=\"Disable\"")),
          QStringLiteral("D on the disabled command beeped, kept Key Tips active and triggered nothing"),
          QStringLiteral("disabled command changed state or was triggered unexpectedly. Tail: %1").arg(oneLineForAudit(tail)));
    finish();
    check(!bar->isKeyTipsActive(), QStringLiteral("Esc returned to the root and closed the badges"), QStringLiteral("Key Tips did not close after Esc"));

    // 6. Root 1: quick access bar auto number; activation goes through QAction::trigger() only.
    cursor = logView->toPlainText().size();
    if (!enterRoot()) {
        check(false, QString(), QStringLiteral("could not re-enter Key Tips for the quick access bar check"));
        return false;
    }
    sendKeyTap(window, Qt::Key_1, QStringLiteral("1"));
    settle(50);
    tail = logView->toPlainText().mid(cursor);
    check(!bar->isKeyTipsActive() && tail.contains(QStringLiteral("[command] objectName=\"save-quickbar\""))
              && !tail.contains(QStringLiteral("[ribbon button]")),
          QStringLiteral("root 1 triggered QAT item 'save-quickbar' through QAction::trigger() ([command] log, no [ribbon button] line)"),
          QStringLiteral("quick access auto number response differs. Tail: %1").arg(oneLineForAudit(tail)));

    // 7. Minimum mode: root badges stay available and a tab badge opens the command preview.
    cursor = logView->toPlainText().size();
    bar->setMinimumMode(true);
    settle(90);
    check(bar->isMinimumMode(), QStringLiteral("minimum mode entered"), QStringLiteral("setMinimumMode(true) did not stick"));
    if (!enterRoot()) {
        check(false, QString(), QStringLiteral("could not enter Key Tips in minimum mode"));
        bar->setMinimumMode(false);
        return false;
    }
    actual = overlayBadgeLabels(window);
    check(actual == audit.rootBadgeLabels,
          QStringLiteral("minimum mode: root overlay still shows all %1 badges").arg(actual.size()),
          QStringLiteral("minimum mode root overlay differs: %1").arg(labelSetDifference(audit.rootBadgeLabels, actual)));
    sendKeyTap(window, Qt::Key_H, QStringLiteral("h"));
    settle(140);
    expected = expectedCommandBadgeLabels(window, mainCategory);
    actual   = overlayBadgeLabels(window);
    check(bar->isMinimumMode() && actual == expected,
          QStringLiteral("minimum mode: H opened the preview with %1 Main badges").arg(actual.size()),
          QStringLiteral("minimum mode preview differs: %1").arg(labelSetDifference(expected, actual)));
    sendKeyTap(window, Qt::Key_S, QStringLiteral("s"));
    settle(60);
    tail = logView->toPlainText().mid(cursor);
    check(!bar->isKeyTipsActive() && bar->isMinimumMode() && tail.contains(QStringLiteral("[command] objectName=\"Save\""))
              && tail.contains(QStringLiteral("save action clicked")),
          QStringLiteral("minimum mode: S ran Save, collapsed the preview and kept minimum mode"),
          QStringLiteral("minimum mode Save path differs. Tail: %1").arg(oneLineForAudit(tail)));
    bar->setMinimumMode(false);
    settle(90);
    check(!bar->isMinimumMode(), QStringLiteral("minimum mode restored to normal ribbons"), QStringLiteral("setMinimumMode(false) did not restore the ribbon"));

    // 8. Every page: enter through its real root Key Tip and compare the live overlay
    // count and labels with the button table. This catches a collector that silently
    // skips a whole page (the structural audit alone cannot see that).
    audit.line(QStringLiteral("  All-page overlay sweep (actual badge count and labels per page):"));
    finish();
    for (SARibbonCategory* category : bar->categoryPages(true)) {
        if (!category) {
            check(false, QString(), QStringLiteral("null page in categoryPages(true)"));
            continue;
        }
        const int index      = bar->categoryIndex(category);
        const QString pageTip = category->keyTip();
        if (index < 0 || pageTip.isEmpty()) {
            check(false,
                  QString(),
                  QStringLiteral("page \"%1\" is unreachable or has no Key Tip").arg(category->categoryName()));
            continue;
        }
        finish();
        if (!enterRoot()) {
            check(false,
                  QString(),
                  QStringLiteral("could not enter Key Tips for page \"%1\"").arg(category->categoryName()));
            continue;
        }
        for (const QChar rawCh : pageTip) {
            const QChar ch = rawCh.toUpper();
            const ushort u = ch.unicode();
            int key        = 0;
            QString text;
            if (u >= 'A' && u <= 'Z') {
                key  = Qt::Key_A + (u - 'A');
                text = QString(ch).toLower();
            } else if (u >= '0' && u <= '9') {
                key  = Qt::Key_0 + (u - '0');
                text = QString(ch);
            }
            if (key == 0) {
                check(false, QString(), QStringLiteral("page \"%1\" has a non-typeable Key Tip \"%2\"").arg(category->categoryName(), pageTip));
                break;
            }
            sendKeyTap(window, key, text);
            settle(25);
        }
        settle(140);
        const QSet< QString > expectedSet = expectedCommandBadgeLabels(window, category);
        const QStringList actualTexts     = overlayBadgeTexts(window);
        QSet< QString > actualSet;
        for (const QString& text : actualTexts) {
            actualSet.insert(text);
        }
        const bool atPage = bar->currentIndex() == index;
        if (expectedSet.isEmpty()) {
            check(atPage && !bar->isKeyTipsActive() && actualTexts.isEmpty(),
                  QStringLiteral("page \"%1\" (%2): empty command scope closes cleanly with 0 badges")
                      .arg(category->categoryName(), pageTip),
                  QStringLiteral("page \"%1\" (%2): expected empty clean exit, got active=%3 badges=[%4] atPage=%5")
                      .arg(category->categoryName(), pageTip)
                      .arg(bar->isKeyTipsActive() ? QStringLiteral("true") : QStringLiteral("false"),
                           actualTexts.join(QLatin1Char(',')),
                           atPage ? QStringLiteral("true") : QStringLiteral("false")));
        } else {
            check(atPage && bar->isKeyTipsActive() && actualTexts.size() == expectedSet.size() && actualSet == expectedSet,
                  QStringLiteral("page \"%1\" (%2): %3 actual badges match the audited table")
                      .arg(category->categoryName(), pageTip)
                      .arg(actualTexts.size()),
                  QStringLiteral("page \"%1\" (%2): overlay mismatch (active=%3 atPage=%4 count=%5 expected=%6): %7")
                      .arg(category->categoryName(), pageTip)
                      .arg(bar->isKeyTipsActive() ? QStringLiteral("true") : QStringLiteral("false"),
                           atPage ? QStringLiteral("true") : QStringLiteral("false"))
                      .arg(actualTexts.size())
                      .arg(expectedSet.size())
                      .arg(labelSetDifference(expectedSet, actualSet)));
        }
    }

    finish();
    audit.line(QStringLiteral("  Response probe result: %1").arg(ok ? QStringLiteral("PASS") : QStringLiteral("FAIL")));
    return ok;
}
}  // namespace

bool KeyTipAudit::run(MainWindow* window, FILE* output)
{
    Audit audit;
    audit.output  = output;
    audit.verbose = true;
    if (!window) {
        audit.line(QStringLiteral("Key Tips audit: window is null"));
        return false;
    }
    SARibbonBar* bar = window->ribbonBar();
    if (!bar) {
        audit.line(QStringLiteral("Key Tips audit: ribbon bar is null"));
        return false;
    }

    window->showNormal();
    int auditWidth = kAuditWidth;
    window->resize(auditWidth, kAuditHeight);
    window->show();
    settle(160);
    for (SARibbonContextCategory* context : bar->contextCategoryList()) {
        if (!bar->isContextCategoryVisible(context)) {
            bar->showContextCategory(context);
        }
    }
    settle(120);
    ensureAuditWindowFits(audit, window, bar, &auditWidth);

    audit.line(QStringLiteral("MainWindowExample Key Tips audit"));
    audit.line(QStringLiteral("window: %1x%2%3, pages: %4")
                   .arg(window->width())
                   .arg(window->height())
                   .arg(auditWidth == kAuditWidth
                            ? QString()
                            : QStringLiteral(" (widened from %1x%2 so no panel compresses)").arg(kAuditWidth).arg(kAuditHeight))
                   .arg(bar->categoryPages(true).size()));
    audit.line();

    const Summary baseline = auditAll(audit, window, bar, audit.verbose);
    printSummary(audit, QStringLiteral("Baseline"), baseline);

    const bool dynamicInsertOk = auditDynamicInsert(audit, window);
    const bool contextOk       = auditContextRecreate(audit, window, bar);
    const bool responseProbeOk = auditResponseProbe(audit, window, bar);
    printUnsupported(audit, bar);

    const bool ok = baseline.ok() && dynamicInsertOk && contextOk && responseProbeOk;
    audit.line();
    audit.line(QStringLiteral("Key Tips audit result: %1").arg(ok ? QStringLiteral("PASS") : QStringLiteral("FAIL")));
    if (output) {
        fflush(output);
    }
    return ok;
}
