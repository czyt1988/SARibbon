#include "SARibbonButtonRow.h"
#include "SARibbonToolButton.h"
#include "SARibbonElementManager.h"
#include <QAction>
#include <QActionEvent>
#include <QApplication>
#include <QFrame>
#include <QMenu>
#include <QPointer>
#include <QResizeEvent>
#include <QStyle>
#include <QWidgetAction>

class SARibbonButtonRow::PrivateData
{
    SA_RIBBON_DECLARE_PUBLIC(SARibbonButtonRow)
public:
    struct Entry
    {
        QPointer< QAction > action;
        QPointer< QWidget > widget;
        Qt::ToolButtonStyle appliedStyle { Qt::ToolButtonIconOnly };  ///< style this row applied (explicit overrides stay untouched)
    };

    QList< Entry > entries;
    QSize iconSize;
    int spacing { 0 };

    PrivateData(SARibbonButtonRow* p) : q_ptr(p)
    {
        const int smallIcon = QApplication::style()->pixelMetric(QStyle::PM_SmallIconSize);
        iconSize            = QSize(smallIcon, smallIcon);
    }

    Entry* find(QAction* action)
    {
        if (!action) {
            return nullptr;
        }
        for (Entry& entry : entries) {
            if (entry.action == action) {
                return &entry;
            }
        }
        return nullptr;
    }

    // Toolbar rendering context (contract D11): the rows replaced the QToolBar-based
    // containers, whose buttons rendered icon-only. A command without an icon would
    // paint blank under IconOnly, so its caption takes the slot instead (the QML
    // title-row container resolves the same fallback).
    static Qt::ToolButtonStyle rowButtonStyle(const QAction* action)
    {
        return (action && !action->icon().isNull()) ? Qt::ToolButtonIconOnly : Qt::ToolButtonTextOnly;
    }

    // Size the widget will actually take once setGeometry() runs: QWidget clamps
    // to minimum/maximum size, so a QLineEdit with setMinimumWidth(150) and a
    // 124px sizeHint would overflow a row sized from sizeHint() alone. The row
    // must reserve the effective size or the title bar clips the widget's edge.
    static QSize effectiveWidgetSize(QWidget* w)
    {
        if (!w) {
            return QSize();
        }
        const QSize hint = w->sizeHint();
        return QSize(qBound(w->minimumWidth(), hint.width(), w->maximumWidth()),
                     qBound(w->minimumHeight(), hint.height(), w->maximumHeight()));
    }

    QWidget* createView(QAction* action)
    {
        if (action->isSeparator()) {
            QFrame* line = new QFrame(q_ptr);
            line->setObjectName(QStringLiteral("SARibbonButtonRowSeparator"));
            line->setFrameShape(QFrame::VLine);
            line->setFrameShadow(QFrame::Sunken);
            line->setFixedWidth(1);
            line->setAttribute(Qt::WA_TransparentForMouseEvents);
            return line;
        }
        if (QWidgetAction* widgetAction = qobject_cast< QWidgetAction* >(action)) {
            QWidget* w = widgetAction->defaultWidget();
            if (!w) {
                w = widgetAction->requestWidget(q_ptr);
            }
            if (!w) {
                return nullptr;
            }
            if (w->parentWidget() != q_ptr) {
                w->setParent(q_ptr);
            }
            return w;
        }
        SARibbonToolButton* button = RibbonSubElementFactory->createRibbonToolButton(q_ptr);
        button->setButtonType(SARibbonToolButton::SmallButton);
        button->setFocusPolicy(Qt::NoFocus);
        // after setButtonType(), which is documented to overwrite the style
        button->setToolButtonStyle(rowButtonStyle(action));
        button->setDefaultAction(action);
        // QToolBar parity: a new view inherits the row's icon size. The bar sets
        // 22x22 on the quick access / accessory rows right after creating them, i.e.
        // before any action exists, so setIconSize() alone would miss these buttons.
        button->setIconSize(iconSize);
        QObject::connect(button, &QToolButton::triggered, q_ptr, &SARibbonButtonRow::actionTriggered);
        return button;
    }

    void insertEntry(QAction* action)
    {
        if (!action || find(action)) {
            return;
        }
        QWidget* view = createView(action);
        int index     = q_ptr->actions().indexOf(action);
        Entry entry;
        entry.action = action;
        entry.widget = view;
        if (QToolButton* button = qobject_cast< QToolButton* >(view)) {
            entry.appliedStyle = button->toolButtonStyle();
        }
        if (index < 0 || index > entries.size()) {
            entries.append(entry);
        } else {
            entries.insert(index, entry);
        }
        if (view) {
            view->show();
        }
        q_ptr->updateGeometry();
        layoutChildren();
    }

    void removeEntry(QAction* action)
    {
        int index = -1;
        for (int i = 0; i < entries.size(); ++i) {
            if (entries.at(i).action == action) {
                index = i;
                break;
            }
        }
        if (index < 0) {
            return;
        }
        QWidget* view = entries.at(index).widget;
        entries.removeAt(index);
        if (view) {
            if (QWidgetAction* widgetAction = qobject_cast< QWidgetAction* >(action)) {
                // The caller keeps ownership of the hosted widget: release it instead
                // of destroying it (QToolBar-compatible addWidget semantics).
                if (widgetAction->defaultWidget() == view) {
                    widgetAction->releaseWidget(view);
                }
                view->hide();
            } else {
                view->deleteLater();
            }
        }
        q_ptr->updateGeometry();
        layoutChildren();
    }

    void updateEntry(QAction* action)
    {
        Entry* entry = find(action);
        if (!entry || !entry->widget) {
            return;
        }
        if (QToolButton* button = qobject_cast< QToolButton* >(entry->widget)) {
            button->setText(action->text());
            button->setIcon(action->icon());
            button->setEnabled(action->isEnabled());
            button->setCheckable(action->isCheckable());
            button->setChecked(action->isChecked());
            button->setToolTip(action->toolTip());
            // Follow the command's icon availability, but never overwrite a style the
            // caller set explicitly: only the value this row applied is auto-managed.
            if (button->toolButtonStyle() == entry->appliedStyle) {
                const Qt::ToolButtonStyle wanted = rowButtonStyle(action);
                if (wanted != entry->appliedStyle) {
                    button->setToolButtonStyle(wanted);
                    // SARibbonToolButton caches its size hint; a style flip changes it
                    // and QToolButton::setToolButtonStyle does not drop that cache
                    if (SARibbonToolButton* ribbonButton = qobject_cast< SARibbonToolButton* >(button)) {
                        ribbonButton->invalidateSizeHint();
                    }
                    entry->appliedStyle = wanted;
                }
            }
        }
        entry->widget->setVisible(action->isVisible());
        q_ptr->updateGeometry();
        layoutChildren();
    }

    void layoutChildren()
    {
        struct Placement
        {
            QWidget* widget;
            QRect rect;
        };
        QVector< Placement > placements;
        int cursor = 0;
        const int h = q_ptr->height();
        for (const Entry& entry : entries) {
            QWidget* w = entry.widget;
            if (!w || w->isHidden()) {
                continue;
            }
            const QSize hint = effectiveWidgetSize(w);
            int width        = hint.width();
            if (qobject_cast< QFrame* >(w) && w->objectName() == QLatin1String("SARibbonButtonRowSeparator")) {
                width = 1;
            }
            int height = qMin(hint.height(), h);
            if (height <= 0) {
                height = h;
            }
            placements.append({ w, QRect(cursor, (h - height) / 2, width, height) });
            cursor += width + spacing;
        }
        // QToolBar parity: the row's children follow the widget layout direction
        // (QStyle::visualRect mirrors them in RTL instead of leaving LTR order).
        if (q_ptr->layoutDirection() == Qt::RightToLeft) {
            for (Placement& placement : placements) {
                const QRect r = placement.rect;
                placement.rect.moveLeft(q_ptr->width() - (r.left() + r.width()));
            }
        }
        for (const Placement& placement : placements) {
            placement.widget->setGeometry(placement.rect);
        }
    }
};

SARibbonButtonRow::SARibbonButtonRow(QWidget* parent) : QWidget(parent), d_ptr(new SARibbonButtonRow::PrivateData(this))
{
    setAutoFillBackground(false);
    setAttribute(Qt::WA_NoSystemBackground);
    setFocusPolicy(Qt::NoFocus);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

SARibbonButtonRow::~SARibbonButtonRow()
{
}

void SARibbonButtonRow::addAction(QAction* action)
{
    if (!action) {
        return;
    }
    QWidget::addAction(action);
}

void SARibbonButtonRow::addActions(const QList< QAction* >& actions)
{
    for (QAction* action : actions) {
        addAction(action);
    }
}

void SARibbonButtonRow::insertAction(QAction* before, QAction* action)
{
    if (!action) {
        return;
    }
    if (!before) {
        addAction(action);
        return;
    }
    QWidget::insertAction(before, action);
}

void SARibbonButtonRow::insertActions(QAction* before, const QList< QAction* >& actions)
{
    for (QAction* action : actions) {
        insertAction(before, action);
    }
}

void SARibbonButtonRow::removeAction(QAction* action)
{
    if (!action) {
        return;
    }
    QWidget::removeAction(action);
}

QList< QAction* > SARibbonButtonRow::actions() const
{
    return QWidget::actions();
}

QWidget* SARibbonButtonRow::widgetForAction(QAction* action) const
{
    if (!action) {
        return nullptr;
    }
    const QList< QAction* > acts = QWidget::actions();
    const int index              = acts.indexOf(action);
    if (index < 0 || index >= d_ptr->entries.size()) {
        return nullptr;
    }
    return d_ptr->entries.at(index).widget;
}

QAction* SARibbonButtonRow::addWidget(QWidget* widget)
{
    if (!widget) {
        return nullptr;
    }
    QWidgetAction* action = new QWidgetAction(this);
    action->setDefaultWidget(widget);
    addAction(action);
    return action;
}

QAction* SARibbonButtonRow::addSeparator()
{
    QAction* action = new QAction(this);
    action->setSeparator(true);
    addAction(action);
    return action;
}

void SARibbonButtonRow::addMenuAction(QAction* menuAction, QToolButton::ToolButtonPopupMode mode)
{
    if (!menuAction) {
        return;
    }
    addAction(menuAction);
    if (QToolButton* button = qobject_cast< QToolButton* >(widgetForAction(menuAction))) {
        button->setPopupMode(mode);
    }
}

QAction* SARibbonButtonRow::addMenuAction(QMenu* menu, QToolButton::ToolButtonPopupMode mode)
{
    if (!menu) {
        return nullptr;
    }
    addMenuAction(menu->menuAction(), mode);
    return menu->menuAction();
}

QSize SARibbonButtonRow::iconSize() const
{
    return d_ptr->iconSize;
}

void SARibbonButtonRow::setIconSize(const QSize& size)
{
    if (!size.isValid()) {
        return;
    }
    d_ptr->iconSize = size;
    for (const PrivateData::Entry& entry : d_ptr->entries) {
        if (QToolButton* button = qobject_cast< QToolButton* >(entry.widget)) {
            button->setIconSize(size);
            // the icon size is part of the button's cached size hint
            if (SARibbonToolButton* ribbonButton = qobject_cast< SARibbonToolButton* >(button)) {
                ribbonButton->invalidateSizeHint();
            }
        }
    }
    updateGeometry();
    d_ptr->layoutChildren();
}

int SARibbonButtonRow::hostedWidgetMinimumHeight() const
{
    int height = 0;
    for (const PrivateData::Entry& entry : d_ptr->entries) {
        if (!qobject_cast< QWidgetAction* >(entry.action) || !entry.widget || entry.widget->isHidden()) {
            continue;
        }
        height = qMax(height, qMax(entry.widget->minimumHeight(), entry.widget->minimumSizeHint().height()));
    }
    return height;
}

bool SARibbonButtonRow::event(QEvent* e)
{
    switch (e->type()) {
    case QEvent::ActionAdded: {
        QActionEvent* actionEvent = static_cast< QActionEvent* >(e);
        d_ptr->insertEntry(actionEvent->action());
    } break;
    case QEvent::ActionRemoved: {
        QActionEvent* actionEvent = static_cast< QActionEvent* >(e);
        d_ptr->removeEntry(actionEvent->action());
    } break;
    case QEvent::ActionChanged: {
        QActionEvent* actionEvent = static_cast< QActionEvent* >(e);
        d_ptr->updateEntry(actionEvent->action());
    } break;
    case QEvent::LayoutDirectionChange:
        // Mirroring depends on layoutDirection(); a direction flip does not resize
        // the row, so resizeEvent would not fire and the children would stay LTR.
        d_ptr->layoutChildren();
        break;
    default:
        break;
    }
    return QWidget::event(e);
}

void SARibbonButtonRow::resizeEvent(QResizeEvent* e)
{
    QWidget::resizeEvent(e);
    d_ptr->layoutChildren();
}

QSize SARibbonButtonRow::sizeHint() const
{
    int width  = 0;
    int height = 0;
    int count  = 0;
    for (const SARibbonButtonRow::PrivateData::Entry& entry : d_ptr->entries) {
        QWidget* w = entry.widget;
        if (!w || w->isHidden()) {
            continue;
        }
        const QSize hint = PrivateData::effectiveWidgetSize(w);
        width += qMax(hint.width(), 0);
        height = qMax(height, hint.height());
        ++count;
    }
    if (count > 1) {
        width += d_ptr->spacing * (count - 1);
    }
    return QSize(width, height);
}

QSize SARibbonButtonRow::minimumSizeHint() const
{
    return sizeHint();
}
