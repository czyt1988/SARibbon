# Creating a Ribbon Interface

## Ribbon Component Creation Flow

From obtaining SARibbonBar to creating UI elements, follow this hierarchical creation flow:

```mermaid
flowchart TD
    A[Obtain SARibbonBar] --> B[Create SARibbonCategory]
    B --> C[Create SARibbonPanel]
    C --> D{Choose component type}
    D -->|Button| E[addLargeAction/addMediumAction/addSmallAction]
    D -->|Menu button| F[addLargeAction + ToolButtonPopupMode]
    D -->|Widget| G[addSmallWidget/addLargeWidget]
    D -->|Gallery| H[addGallery + addCategoryActions]
    D -->|Button group| I[Create SARibbonButtonRow + addWidget]
    B -->|Context category| J[addContextCategory + addCategoryPage]
    A --> K[Configure QuickAccessBar]
    A --> L[Configure accessoryBar]
    A --> M[Configure ApplicationButton]
    J --> N[showContextCategory/hideContextCategory]
```

## Category

There are two ways to create a category page:

**Method 1: Adding via ribbonbar**

```cpp
SARibbonBar* ribbon = ribbonBar();
// Directly add a category page named "Main"
SARibbonCategory* homeCategory = ribbon->addCategoryPage("Main");
// If you need to use the ribbon interface customization tool (SARibbonCustomizeDialog), you must set an objectName for differentiation
homeCategory->setObjectName("MainCategory");
```

The above code will add a tab page named Main.

![add-category](../../assets/pic/add-category.png)

**Method 2: Create first, then add**

```cpp
// First create a category page object
SARibbonCategory* insertCategory = new SARibbonCategory(this);
insertCategory->setCategoryName("Insert");
insertCategory->setObjectName("insertCategory");

// Then add it to the RibbonBar
ribbon->addCategoryPage(insertCategory);
```

## Panel

### Creating a Panel and Adding Actions

A panel is a group of functions under a category. You can create a panel using the `addPanel` method of `Category` and add function buttons using the `addAction` series of methods.

Each category must have at least one panel.

```cpp
// Create a "File" panel under the "Home" category
SARibbonPanel* filePanel = homeCategory->addPanel("File");
filePanel->setObjectName("filePanel");

// Create an action
QAction* newAction = new QAction(QIcon(":/new.svg"), "New", this);
newAction->setObjectName("action_new");
newAction->setShortcut(QKeySequence::New);

// Add the action to the panel
// addLargeAction: Large button with icon + text
filePanel->addLargeAction(newAction);
// addSmallAction: Small button, usually only with icon
QAction* saveAction = new QAction(QIcon(":/save.svg"), "Save", this);
saveAction->setObjectName("action_save");
filePanel->addSmallAction(saveAction);

// Connect signal and slot
connect(newAction, &QAction::triggered, [] {
    qDebug() << "New document created.";
});
```

### Creating Menus

In a Ribbon interface, menus are an important way to organize complex functions. SARibbon allows you to add menus to panels in the form of buttons with different styles. The main difference lies in the button's popup mode (QToolButton::ToolButtonPopupMode), which determines how users interact with the menu.

SARibbon supports 3 main popup modes, and you can choose the most appropriate one according to functional requirements:

1. DelayedPopup:

    When the user clicks the button, the default action of the button is executed. When the user presses and holds the button, the menu pops up (hold until the menu pops up, the default action of the button will not be executed). This mode is mainly applicable when the main function of the button is to perform a common operation, and the menu provides secondary or advanced options.

2. MenuButtonPopup:

    This is the most distinctive mode of the Ribbon interface. The button's hit area is divided into two parts: clicking the upper part (icon area) of the button executes the default action; clicking the lower part (text or drop-down arrow area) directly pops up the menu without executing the default action. Visually it stays one button: only the hovered part is highlighted while the other keeps its base state — the outer frame, rounded corners and checked border belong to the whole button and are never drawn once per part.

    This is the most recommended mode, especially for Office-style applications. It clearly distinguishes between primary and secondary operations, providing the best user experience. For example, a "Paste" button: clicking the icon area performs standard pasting, and clicking the drop-down arrow area pops up options such as "Paste Special" and "Paste as Plain Text".

3. InstantPopup:

    When the user clicks any part of the button, the menu pops up immediately without executing the default action of the button. This mode is suitable when the function of the button is completely defined by its drop-down menu, with no single "default" operation. For example, a "Page Layout" button that, when clicked, directly pops up a menu with options for setting margins, paper orientation, etc.

There are two methods to add menus in SARibbon. The first is to call the `addXXAction` function:

```cpp
// Add an action to the panel and display it with a small icon
void addSmallAction(QAction* action, QToolButton::ToolButtonPopupMode popMode);
// Add an action to the panel and display it with a large icon
void addLargeAction(QAction* action, QToolButton::ToolButtonPopupMode popMode);
// Add an action to the panel, which will be displayed with a medium icon in three-row mode
void addMediumAction(QAction* action, QToolButton::ToolButtonPopupMode popMode);
```

Using this method, the action contains the menu, and the second parameter clearly specifies the button style.

Here is an example of using this method:

```cpp
SARibbonPanel* panelToolButtonStyle = page->addPanel(("sa ribbon toolbutton style"));

QMenu* menu = new QMenu;
//... construct the menu

// DelayedPopup mode
QAction* act = createAction(tr("Delayed\nPopup"), ":/icon/icon/folder-cog.svg");
act->setMenu(menu);
panelToolButtonStyle->addLargeAction(act, QToolButton::DelayedPopup);
connect(act, &QAction::triggered, this, &MainWindow::onDelayedPopupTriggered);

act = createAction(tr("Menu Button Popup"), ":/icon/icon/folder-star.svg");
act->setMenu(menu);
panelToolButtonStyle->addLargeAction(act, QToolButton::MenuButtonPopup);
connect(act, &QAction::triggered, this, &MainWindow::onMenuButtonPopupTriggered);

act = createAction(tr("Instant Popup"), ":/icon/icon/folder-stats.svg");
act->setMenu(menu);
panelToolButtonStyle->addLargeAction(act, QToolButton::InstantPopup);
connect(act, &QAction::triggered, this, &MainWindow::onInstantPopupTriggered);
```

The above code will create the following three menu buttons:

![SARibbon-Toolbutton-Style](../../assets/pic/SARibbon-Toolbutton-Style.gif)

These three buttons share one menu.

SARibbon also provides another interface to quickly add menus (methods located in the `SARibbonPanel` class):

```cpp
// Add a menu
void addMenu(QMenu* menu,
                SARibbonPanelItem::RowProportion rowProportion,
                QToolButton::ToolButtonPopupMode popMode = QToolButton::InstantPopup);
// Add a normal large menu
void addLargeMenu(QMenu* menu, QToolButton::ToolButtonPopupMode popMode = QToolButton::InstantPopup);
// Add a normal medium button menu
void addMediumMenu(QMenu* menu, QToolButton::ToolButtonPopupMode popMode = QToolButton::InstantPopup);
// Add a normal small button menu
void addSmallMenu(QMenu* menu, QToolButton::ToolButtonPopupMode popMode = QToolButton::InstantPopup);
```

These functions actually use the menu's own action for management, so there's no need to create a separate action.

!!! warning "Note"
    These methods will modify some properties (icon/text/objectName) of `menu->menuAction()`. If you need to retain custom values, please set them in advance.

### Panel Layout Placeholder Description

SARibbon panels currently have 3 types of placeholder markers. When you call `addLargeAction`, `addMediumAction`, or `addSmallAction`, you are not only adding a button but also specifying its "placeholder size" in the grid layout.

- **Large Action**: Occupies 2 or 3 rows in height (depending on whether it's in two-row or three-row mode), displaying a large icon and text.
- **Medium Action**: Occupies 1 or 1.5 rows in the grid (depending on whether it's in two-row or three-row mode), usually displaying an icon and text.
- **Small Action**: Occupies 1 row in height.

These row proportions will have different rendering effects in different layout schemes.

SARibbonPanel supports three layout schemes: 3-row mode, 2-row mode, and single-row mode (new in v2.8.0). You can set different layout styles through the `SARibbonBar::setRibbonStyle` function.

For the 3-row mode, the effects of the above three row placeholders are as shown in the following figure:

![pannelLayout3row](../../assets/pic/pannelLayout3row.png)

For the 2-row mode, the effects of the above three row placeholders are as shown in the following figure:

![pannelLayout2row](../../assets/pic/pannelLayout2row.png)

In 2-row mode, the medium and small placeholders (`SARibbonPanelItem::RowProportion`) are the same and not distinguished.

In single-row mode (new in v2.8.0), all buttons are arranged in a single horizontal row with icon on left and text on right. Large, Medium, and Small placeholders all behave as Small. It is recommended to enable `SARibbonBar::setEnableIconRightText(true)` for the best visual effect.

### Adding Complex Controls (Widgets) in Panels

In addition to `QAction`, you can directly add any `QWidget` to the panel, such as combo boxes, spin boxes, or custom controls.

```cpp
SARibbonCategory* page = ribbonBar()->addCategoryPage(tr("Main"));
SARibbonPanel* panelWidgetTest = page->addPanel(tr("widget test"));

QComboBox* com1 = new QComboBox(this);
com1->setWindowTitle(tr("QComboBox test"));
for (int i = 0; i < 40; ++i) {
    com1->addItem(QString("QComboBox test%1").arg(i + 1));
}
com1->setEditable(true);
panelWidgetTest->addSmallWidget(com1);

QComboBox* com2 = new QComboBox(this);
com2->setWindowTitle("ComboBox Editable");
for (int i = 0; i < 40; ++i) {
    com2->addItem(QString("item %1").arg(i + 1));
}
panelWidgetTest->addSmallWidget(com2);


QLineEdit* lineEdit = new QLineEdit(this);
lineEdit->setText("LineEdit");
panelWidgetTest->addSmallWidget(lineEdit);

panelWidgetTest->addSeparator();

QCalendarWidget* calendarWidget = new QCalendarWidget(this);
panelWidgetTest->addLargeWidget(calendarWidget);
```

The effect of the above code is as follows:

![widget-in-panel](../../assets/pic/widget-in-panel.png)

## Using Button Groups

The button group `SARibbonButtonRow` can arrange multiple small buttons closely together, similar to `QToolBar`. It is often used for a group of similar functions, such as text alignment.

`SARibbonButtonRow` is a `QWidget` that provides a QToolBar-like API subset. You do not need to bind every action individually; connect `SARibbonButtonRow::actionTriggered` instead.

Row buttons render toolbar-style by default: **icon only**, with the caption taking the slot only when the command carries no icon (the 2.x `QToolBar` containers behaved the same; the QML title-row container shares this default).

The following code demonstrates how to create a button group and bind signals:

```cpp
// Button group 2
SARibbonButtonRow* btnGroup2 = new SARibbonButtonRow(panel1);
btnGroup2->setObjectName("SARibbonButtonRow2");

QAction* titleAlgnmentRight = createAction(tr("Align Right"), ":/icon/icon/Align-Right.svg");
titleAlgnmentRight->setProperty("align", (int)Qt::AlignRight | Qt::AlignVCenter);
btnGroup2->addAction(titleAlgnmentRight);
QAction* titleAlgnmentLeft = createAction(tr("Align Left"), ":/icon/icon/Align-Left.svg");
titleAlgnmentLeft->setProperty("align", (int)Qt::AlignLeft | Qt::AlignVCenter);
btnGroup2->addAction(titleAlgnmentLeft);
QAction* titleAlgnmentCenter = createAction(tr("Align Center"), ":/icon/icon/Align-Center.svg");
titleAlgnmentCenter->setProperty("align", (int)Qt::AlignCenter);
btnGroup2->addAction(titleAlgnmentCenter);
panel1->addWidget(btnGroup2, SARibbonPanelItem::Medium);
connect(btnGroup2, &SARibbonButtonRow::actionTriggered, this, &MainWindow::onButtonGroupActionTriggered);
```

The above code generates the following interface (for specific examples, see example/MainWindowExample/mainWindow.cpp, createCategoryOther function):

![button-group](../../assets/pic/button-group.png)

An entry that needs icon+text or another layout gets an explicit style on the button returned by `widgetForAction()` (an explicit style wins over the row default and is not overwritten by action changes):

```cpp
// only "Align Center" switches to icon+text, the other entries keep the icon-only default
btnGroup2->widgetForAction(titleAlgnmentCenter)->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
```

## Using Gallery

Gallery is a unique control in Ribbon, used to display icon options in a grid format. It is often used to display a large number of icon actions in limited space, such as style selection in Word.

The Gallery in SARibbon corresponds to the `SARibbonGallery` window. You can create a Gallery by using `SARibbonPanel::addGallery`, which returns a pointer to the created `SARibbonGallery`.

`SARibbonGallery` can manage multiple action groups. An action group corresponds to the `SARibbonGalleryGroup` class. You can use the `SARibbonGallery::addCategoryActions` method to quickly add action groups, whose parameters are the title of the action group and the action list of the action group.

```cpp
SARibbonGalleryGroup* addCategoryActions(const QString& title, QList< QAction* > actions);
```

The following code demonstrates how to create a Gallery and add 2 action groups:

```cpp
QAction MyRibbonMainWindow::createAction(const QString& text, const QString& iconurl){
    QAction* act = new QAction(this);
    act->setText(text);
    act->setIcon(QIcon(iconurl));
    return act;
}

void MyRibbonMainWindow::buildGalleryExample(){
    SARibbonPanel* panelWithGallery = ...;
    ...
    // Create a Gallery
    SARibbonGallery* gallery = panelWithGallery->addGallery();
    // Add action group 1
    QList< QAction* > galleryActions1;
    galleryActions1.append(createAction("Document File", ":/gallery-icon/icon/gallery/Document-File.svg"));
    galleryActions1.append(createAction("Download File", ":/gallery-icon/icon/gallery/Download-File.svg"));
    ......
    galleryActions1.append(createAction("File Settings", ":/gallery-icon/icon/gallery/File-Settings.svg"));
    galleryActions1.append(createAction("Presentation File", ":/gallery-icon/icon/gallery/Presentation-File.svg"));
    SARibbonGalleryGroup* group1 = gallery->addCategoryActions(tr("Files"), galleryActions1);
    group1->setGalleryGroupStyle(SARibbonGalleryGroup::IconWithWordWrapText);
    group1->setGridMinimumWidth(80);

    // Add action group 2
    QList< QAction* > galleryActions2;
    galleryActions2.append(createAction("Photoshop", ":/gallery-icon/icon/gallery/Photoshop.svg"));
    galleryActions2.append(createAction("Internet-Explorer", ":/gallery-icon/icon/gallery/Internet-Explorer.svg"));
    galleryActions2.append(createAction("Illustrator", ":/gallery-icon/icon/gallery/Illustrator.svg"));
    galleryActions2.append(createAction("Google-Maps", ":/gallery-icon/icon/gallery/Google-Maps.svg"));
    galleryActions2.append(createAction("Adobe", ":/gallery-icon/icon/gallery/Adobe.svg"));
    galleryActions2.append(createAction("Word", ":/gallery-icon/icon/gallery/Word.svg"));
    SARibbonGalleryGroup* group2 = gallery->addCategoryActions(tr("Apps"), galleryActions2);
    group2->setGridMinimumWidth(80);
    // Set the currently displayed group
    gallery->setCurrentViewGroup(group1);
}
```

The gallery created by the above code has the following effect:

![saribbon-gallery](../../assets/pic/saribbon-gallery.png)

The expanded effect of this gallery is as follows:

![saribbon-gallery-expand](../../assets/pic/saribbon-gallery-expand.png)

The expanded Gallery viewport is exactly as wide as the inline Gallery, sticks to its left edge and hangs directly below it (a WPS-style dropdown): its height is computed from the content and clamped to the available screen space, so too much content scrolls instead of squeezing the groups; when there is not enough room below the Gallery the popup flips above it. Light themes always use a white popup surface (even when the panel background is grey); dark themes keep the theme surface. A size grip in the bottom-right corner lets the user resize it, and that size is remembered for the following popups (clamped to the screen). To persist the size yourself:

```cpp
SARibbonGalleryViewport* vp = gallery->getPopupViewPort();
QSize saved = vp->userPopupSize();        // invalid until the user resizes it
vp->setUserPopupSize(savedFromSettings);  // restore before the next popup
vp->clearUserPopupSize();                 // back to the gallery-width default
```

## Context Category

Context Category is a special type of tab page that usually appears only under specific conditions (such as when an object is selected). The most common examples are "Picture Tools" and "Table Tools" in Word, which appear when a picture or table is selected. Such conditionally displayed tabs are called context tabs.

The Context Category in SARibbon corresponds to the `SARibbonContextCategory` window. You can create a Context Category by using `SARibbonBar::addContextCategory`, which returns a pointer to the created `SARibbonContextCategory`.

`SARibbonContextCategory` is not a window (its base class is `QObject`), but a tab page manager. You need to add tab pages to `SARibbonContextCategory` by using the `SARibbonContextCategory::addCategoryPage` method to add tab pages to the corresponding Context Category.

Context Category is not displayed by default. You need to call the `SARibbonBar::showContextCategory` method to display it. To hide the context tab page, you can use `SARibbonBar::hideContextCategory`. `SARibbonContextCategory` also has `show`/`hide` slot functions to show and hide the context tab page.

The following code demonstrates how to create a Context Category and add two tab pages:

```cpp
// m_contextCategory is a member variable of MainWindow: SARibbonContextCategory* m_contextCategory;

void MainWindow::createContextCategory(){
    SARibbonBar* ribbon = ribbonBar();
    m_contextCategory    = ribbon->addContextCategory(tr("context"), QColor(), 1);

    SARibbonCategory* contextCategoryPage1 = m_contextCategory->addCategoryPage(tr("Page1"));
    // Create content for contextCategoryPage1
    createContextCategoryPage1(contextCategoryPage1);

    SARibbonCategory* contextCategoryPage2 = m_contextCategory->addCategoryPage(tr("Page2"));
    // Create content for contextCategoryPage2
    createContextCategoryPage2(contextCategoryPage2);
}
```

The Context Category created by the above code will not be displayed. If you need to display it, you need to trigger it under specific conditions:

```cpp
void MainWindow::onShowContextCategory(bool on)
{
    if (m_contextCategory == nullptr) {
        createContextCategory();
    }
    if (on) {
        m_contextCategory->show();
    } else {
        m_contextCategory->hide();
    }
}
```

The effect of the above code is as follows:

![SARibbonBar-Context-Category](../../assets/screenshot/SARibbonBar-Context-Category.png)

To distinguish context tab pages from ordinary tab pages, context tab pages are marked with a special color, as shown in the figure above. The color of this mark can be set via `SARibbonBar::setContextCategoryColorList`.

## Application Button

The `Application Button` is the main menu button in the upper left corner of the Ribbon interface, usually used for "File" operations.

Since 3.0 a `SARibbonBar` does **not** create an Application Button by default: an empty button in the title row only looks like a defect. Applications that want the "File" entry create a `SARibbonApplicationButton` (or any `QAbstractButton`) and install it with `SARibbonBar::setApplicationButton`.

Once installed you can obtain a pointer to the button through `SARibbonBar::applicationButton` and operate on it: set text, icon, shortcut, menu, and so on.

For example:

```cpp
void MainWindow::createRibbonApplicationButton()
{
    SARibbonBar* ribbon = ribbonBar();
    // No default button since 3.0: create and install one
    auto* btn = new SARibbonApplicationButton(tr("&File"));
    ribbon->setApplicationButton(btn);

    SARibbonApplicationButton* appBtn = qobject_cast< SARibbonApplicationButton* >(btn);
    if (appBtn) {
        QMenu* menu = new QMenu(this);
        ...
        appBtn->setMenu(menu);
    }
}
```

If you have a custom button, install it the same way through `SARibbonBar::setApplicationButton`; pass `nullptr` to remove the `Application Button`.

```cpp
ribbonBar()->setApplicationButton(nullptr); // Remove the button
```

The application button can be styled richly using QSS. The following is a QSS demonstration imitating the Win7-style ribbon:

```css
SARibbonApplicationButton{
  color:white;
  border: 1px solid #416ABD;
  border-top-left-radius: 4px;
  border-top-right-radius: 4px;
  background-color: qlineargradient(spread:pad, x1:0, y1:0, x2:0, y2:1,stop:0 #467FBD, stop:0.5 #2A5FAC,stop:0.51 #1A4088,
stop:1 #419ACF);
}

SARibbonApplicationButton:hover{
  background-color: qlineargradient(spread:pad, x1:0, y1:0, x2:0, y2:1,stop:0 #7BB2EB, stop:0.5 #477ECD,stop:0.51 #114ECF,
stop:1 #80E1FF);
}

SARibbonApplicationButton:pressed{
  background-color: qlineargradient(spread:pad, x1:0, y1:0, x2:0, y2:1,stop:0 #467BBB, stop:0.5 #2F63AE,stop:0.51 #1C438A,
stop:1 #358BC9);
}

SARibbonApplicationButton:focus{
  outline: none;
}

SARibbonApplicationButton::menu-indicator {
  /*subcontrol-position: right;*/
  width:0px;
}
```

The effect is as follows:

![win7style-application-button](../../assets/pic/win7style-application-button.png)

In loose mode, the `Application Button` can be set to vertical expansion. In this case, the `Application Button` will occupy the space of both the title bar and the tab bar.

Example:

```cpp
ribbonBar()->setApplicationButtonVerticalExpansion(true);
```

The effect of the above code is as shown in the figure:

![set-application-btn-expand](../../assets/pic/set-application-btn-expand.png)

!!! warning "Note"
    `SARibbonBar::setApplicationButtonVerticalExpansion` also adjusts `titleIconWidget` visibility: enabling hides the title icon, disabling restores the visibility it had before the call. If you explicitly call `setTitleIconVisible(false)` while expanded, that choice is remembered and the icon stays hidden afterwards.
    Since 3.0 the switch also works in compact styles (when the tab row is merged into the title row, the application button fills the merged row).

## Application Widget

In many modern applications (such as Microsoft Office), clicking the `Application Button` does not pop up a simple drop-down menu, but a full-screen or half-screen complex page. This page can contain rich content such as a list of recent files, template selection, account settings, and application options.

SARibbon provides `SARibbonApplicationWidget`, which can automatically help you cover the main window. Your pop-up window can inherit from `SARibbonApplicationWidget` to implement this.

`SARibbonApplicationWidget` provides a `resizeToParent` function to determine how to scale relative to the parent window. By default, it completely covers the parent window. If you want to cover half or other sizes, you can override this function.

An example of using `Application Widget` is as follows:

Inherit `SARibbonApplicationWidget` to implement your own window:

```cpp
class ApplicationWidget : public SARibbonApplicationWidget
{
    Q_OBJECT
public:
    explicit ApplicationWidget(SARibbonMainWindow* parent = nullptr);
    ~ApplicationWidget();
};
```

Create a member variable pointer `m_appWidget` of `Application Widget` in MainWindow and bind it to the application button with `SARibbonMainWindow::setApplicationWidget` during initialization:

```cpp
void MainWindow::createRibbonApplicationButton()
{
    SARibbonBar* ribbon = ribbonBar();
    if (!ribbon) {
        return;
    }
    // The application button is opt-in since 3.0: create and install it (nullptr removes it)
    auto* btn = new SARibbonApplicationButton(tr("&File"));
    ribbon->setApplicationButton(btn);
    // This demonstrates using SARibbonApplicationWidget to implement an Office-like pop-up window
    m_appWidget = new ApplicationWidget(this);
    // setApplicationWidget() owns the click-to-toggle wiring and the reparenting,
    // so no manual connect(btn, &QAbstractButton::clicked, ...) is needed
    setApplicationWidget(m_appWidget);
}
```

After `setApplicationWidget` the application button toggles the widget on and off; Esc, the
close button in its header or a mask click closes it. The widget then reports its commands to
the main window through a signal - see `examples/widgets/MainWindowExample/ApplicationWidget.*`,
which mimics Word's File backstage (skeleton in the `.ui`, data filled in code).

The effect of the above code is as follows:

![application-widget](../../assets/screenshot/application-widget.gif)

### API Summary

| Method | Return Value | Description |
|--------|--------|------|
| `SARibbonApplicationWidget(SARibbonMainWindow* parent)` | Constructor | Create an application widget |
| `setWidthRatio(qreal ratio)` | void | Width ratio against the parent window (1.0 covers it, 0.6 makes a left panel) |
| `setMaskWidgetEnabled(bool on)` | void | Show a translucent mask over the rest of the window; a mask click closes it |
| `setAnimationEnabled(bool on)` / `setAnimationDuration(int ms)` | void | Slide-in animation and its duration |
| `resizeToParent(const QSize& parentSize)` | void | Scale relative to parent window (overridable) |
| `eventFilter(QObject*, QEvent*)` | bool | Filter parent window events |
| `showEvent(QShowEvent*)` | void | Handle show events |
| `keyPressEvent(QKeyEvent*)` | void | Handle keyboard events (ESC to close) |

On the main-window side, `SARibbonMainWindow::setApplicationWidget(SARibbonApplicationWidget*)`
performs the binding and the visibility toggle; pass `nullptr` to unbind.

## Quick Access Bar

The Quick Access Toolbar is located at the top of the window and is used to place the most commonly used operations, such as save, undo, and redo. The class corresponding to the Quick Access Toolbar is `SARibbonQuickAccessBar`, which is based on `SARibbonButtonRow` and provides a QToolBar-like API subset. Its buttons are icon-only by default (a command without an icon shows its caption), matching the 2.x `QToolBar` behaviour; to show icon+text for a single entry, override it with `quickAccessBar->widgetForAction(action)->setToolButtonStyle(Qt::ToolButtonTextBesideIcon)`.

SARibbon creates a Quick Access Toolbar by default. You can call the `SARibbonBar::quickAccessBar` function to obtain a pointer to the Quick Access Toolbar and then operate on it.

The following is an example of using the Quick Access Toolbar:

```cpp
void MainWindow::createQuickAccessBar()
{
    SARibbonQuickAccessBar* quickAccessBar = ribbonBar()->quickAccessBar();

    QAction* actionSave = new QAction(QIcon(":/icon/icon/save.svg"),"save",this);
    quickAccessBar->addAction(actionSave);
    quickAccessBar->addSeparator();

    QAction* actionUndo = new QAction(QIcon(":/icon/icon/undo.svg"),"undo",this);
    quickAccessBar->addAction(actionUndo);

    QAction* actionRedo = new QAction(QIcon(":/icon/icon/redo.svg"),"redo",this);
    quickAccessBar->addAction(actionRedo);

    quickAccessBar->addSeparator();

    QMenu* menu1 = new QMenu("Presentation File 1", this);
    menu1->setIcon(QIcon(":/icon/icon/presentationFile.svg"));
    // Create menu
    ...
    // Create QAction
    quickAccessBar->addMenuAction(menu1->menuAction());// Equivalent to quickAccessBar->addMenuAction(menu1);

    QMenu* menu2 = new QMenu("Presentation File 2", this);
    menu2->setIcon(QIcon(":/icon/icon/presentationFile.svg"));
    // Create menu
    ...
    quickAccessBar->addMenuAction(menu2, QToolButton::MenuButtonPopup);
    ...
    mSearchEditor = new QLineEdit(this);
    mSearchEditor->setMinimumWidth(150);
    mSearchEditor->setPlaceholderText("Search");
    quickAccessBar->addWidget(mSearchEditor);
}
```

The above code creates a Quick Access Toolbar with the following effect:

![quick-access-bar](../../assets/pic/quick-access-bar.png)

## Right Button Group

The Accessory Bar is the button row at the trailing end of the tab row, usually used for operations such as "Help", "Settings", and "About". The class is `SARibbonAccessoryBar` (based on `SARibbonButtonRow`); its buttons are icon-only by default (a command without an icon shows its caption).

SARibbon creates the accessory bar lazily. Call the `SARibbonBar::accessoryBar` function to obtain it (created on first use) and then operate on it.

The following is an example of using the `Right Button Group`:

```cpp
void MainWindow::createaccessoryBar()
{
    SARibbonBar* ribbon = ribbonBar();
    SARibbonButtonRow* rightBar = ribbon->accessoryBar();
    QAction* actionHelp                 = new QAction(QIcon(":/icon/icon/help.svg"),"help",this);
    QAction* actionVisible                   = new QAction(QIcon(":/icon/icon/visible-true.svg"),"Visible",this);
    rightBar->addAction(actionHelp);
    rightBar->addAction(actionVisible);
}
```

The effect of the `Right Button Group` is as follows:

![right-button-group](../../assets/pic/right-button-group.png)

## Window Button Bar

The `Window Button Bar` is the toolbar next to the system title bar buttons in the Ribbon interface. The class name corresponding to the `Window Button Bar` is `SARibbonSystemButtonBar`. It creates the necessary maximize, minimize, and close buttons for the window by default. It automatically adjusts the display of system buttons according to the window state. `SARibbonSystemButtonBar` has a `SARibbonButtonRow` inside, which provides functions such as `addAction`, `addSeparator`, and `addWidget` for adding buttons next to the maximize and minimize buttons.

You can obtain the `SARibbonSystemButtonBar` pointer through the `windowButtonBar` function of `SARibbonMainWindow`.

!!! warning "Note"
    `SARibbonSystemButtonBar` is not a child window of `SARibbonBar`, but a child window of `SARibbonMainWindow`.

An example of using `SARibbonSystemButtonBar` is as follows:

```cpp
void MainWindow::createWindowButtonGroupBar()
{
    SARibbonSystemButtonBar* wbar = windowButtonBar();
    if (!wbar) {
        return;
    }
    QAction* actionLogin = new QAction(QIcon(), "Login",this);
    QAction* actionHelp = new QAction(QIcon(":/icon/icon/help.svg"),"help",this);
    ...
    wbar->addAction(actionLogin);
    wbar->addAction(actionHelp);
}
```

The effect of the above code is as follows:

![window-button-bar](../../assets/pic/window-button-bar.png)

## SARibbonMenu Detailed Usage

`SARibbonMenu` is a menu class designed specifically for Ribbon interfaces, inheriting from `QMenu`. It can be styled independently via StyleSheet without affecting the global `QMenu` style, making it suitable for use in Ribbon environments.

### Differences from QMenu

| Feature | QMenu | SARibbonMenu |
|------|-------|-------------|
| Style isolation | QSS affects all QMenu instances | Only affects SARibbonMenu instances |
| Submenu type | Returns plain QMenu | Returns SARibbonMenu |
| Widget support | Supports addWidget | Provides addWidget method |

### API Summary

| Method | Return Value | Description |
|--------|--------|------|
| `SARibbonMenu(QWidget* parent)` | Constructor | Create an empty menu |
| `SARibbonMenu(const QString& title, QWidget* parent)` | Constructor | Create a menu with a title |
| `addRibbonMenu(SARibbonMenu* menu)` | `QAction*` | Add an existing SARibbonMenu as a submenu |
| `addRibbonMenu(const QString& title)` | `SARibbonMenu*` | Create and add a submenu with the specified title |
| `addRibbonMenu(const QIcon& icon, const QString& title)` | `SARibbonMenu*` | Create and add a submenu with an icon and title |
| `addWidget(QWidget* w)` | `QAction*` | Add a custom widget to the menu |

### Code Example

```cpp
// Create SARibbonMenu
SARibbonMenu* mainMenu = new SARibbonMenu(tr("File Operations"), panel);

// Add regular actions
mainMenu->addAction("New");
mainMenu->addAction("Open");
mainMenu->addSeparator();

// Add a submenu (using addRibbonMenu)
SARibbonMenu* recentSubmenu = mainMenu->addRibbonMenu(tr("Recent Files"));
recentSubmenu->addAction("document1.docx");
recentSubmenu->addAction("document2.docx");

// Add a submenu with an icon
SARibbonMenu* exportSubmenu = mainMenu->addRibbonMenu(
    QIcon(":/icon/export.svg"), tr("Export"));
exportSubmenu->addAction("PDF");
exportSubmenu->addAction("HTML");

// Add a custom widget to the menu
QLabel* label = new QLabel(tr("Custom Content"));
label->setStyleSheet("padding: 8px;");
mainMenu->addWidget(label);

// Associate the menu with a panel button
actionExport->setMenu(mainMenu);
panel->addLargeAction(actionExport, QToolButton::MenuButtonPopup);
```

## SARibbonGalleryGroup API Details

`SARibbonGalleryGroup` is an action group within the Gallery control, inheriting from `QListView`. It is responsible for displaying and managing a set of `SARibbonGalleryItem` in a grid format.

### Enum Types

#### GalleryGroupStyle Display Style

| Enum Value | Description |
|--------|------|
| `IconWithText` | Icon + text (text displayed in one line) |
| `IconWithWordWrapText` | Icon + word-wrapped text (only effective under DisplayOneRow) |
| `IconOnly` | Display icon only |

#### DisplayRow Display Row Count

| Enum Value | Description |
|--------|------|
| `DisplayOneRow` (1) | Display 1 row (default) |
| `DisplayTwoRow` (2) | Display 2 rows |
| `DisplayThreeRow` (3) | Display 3 rows |

### API Summary

| Method | Return Value | Description |
|--------|--------|------|
| `setGalleryGroupStyle(GalleryGroupStyle)` | void | Set the display style |
| `galleryGroupStyle()` | `GalleryGroupStyle` | Get the current display style |
| `setDisplayRow(DisplayRow)` | void | Set the number of display rows |
| `displayRow()` | `DisplayRow` | Get the current number of display rows |
| `setGridMinimumWidth(int)` | void | Set the minimum grid width (default 0: no limit) |
| `gridMinimumWidth()` | int | Get the minimum grid width |
| `setGridMaximumWidth(int)` | void | Set the maximum grid width (default 0: no limit) |
| `gridMaximumWidth()` | int | Get the maximum grid width |
| `addItem(const QString&, const QIcon&)` | void | Add an item |
| `addItem(SARibbonGalleryItem*)` | void | Add an item object |
| `addActionItem(QAction*)` | void | Add a QAction as an item |
| `addActionItemList(const QList<QAction*>&)` | void | Batch add QAction items |
| `removeActionItem(QAction*)` | bool | Remove the specified QAction item |
| `setGroupTitle(const QString&)` | void | Set the group title |
| `groupTitle()` | QString | Get the group title |
| `groupModel()` | `SARibbonGalleryGroupModel*` | Get the underlying model |
| `actionGroup()` | `QActionGroup*` | Get the managed QActionGroup |
| `gridRowCount()` | int | Get the number of grid rows |
| `gridColumnCount()` | int | Get the number of grid columns |
| `selectByIndex(int)` | void | Select an item by index |
| `recalcGridSize()` | void | Recalculate grid size |
| `preferredHeightForWidth(int)` | int | Get the preferred height for a given width |

### Code Example

```cpp
// Create a Gallery Group and set its style
SARibbonGalleryGroup* group = gallery->addCategoryActions(tr("Styles"), actions);
group->setGalleryGroupStyle(SARibbonGalleryGroup::IconWithWordWrapText);
group->setDisplayRow(SARibbonGalleryGroup::DisplayTwoRow);
group->setGridMinimumWidth(80);
group->setGridMaximumWidth(120);

// Respond to trigger signal
connect(group, &SARibbonGalleryGroup::triggered, this, [](QAction* act) {
    qDebug() << "Selected:" << act->text();
});

// Listen for hover signal (mouse tracking must be enabled)
group->setMouseTracking(true);
connect(group, &SARibbonGalleryGroup::hovered, this, [](QAction* act) {
    qDebug() << "Hovered:" << act->text();
});
```

## SARibbonGalleryItem Usage

`SARibbonGalleryItem` is a single data item in the Gallery, similar to `QStandardItem`. It is used to set icons, text, associated actions, and other data.

### API Summary

| Method | Return Value | Description |
|--------|--------|------|
| `SARibbonGalleryItem()` | Constructor | Create an empty item |
| `SARibbonGalleryItem(const QString&, const QIcon&)` | Constructor | Create an item with text and icon |
| `SARibbonGalleryItem(QAction*)` | Constructor | Create from a QAction |
| `setText(const QString&)` | void | Set the text |
| `text()` | QString | Get the text |
| `setToolTip(const QString&)` | void | Set the tooltip |
| `toolTip()` | QString | Get the tooltip |
| `setIcon(const QIcon&)` | void | Set the icon |
| `icon()` | QIcon | Get the icon |
| `setAction(QAction*)` | void | Set the associated action |
| `action()` | `QAction*` | Get the associated action |
| `setSelectable(bool)` | void | Set whether the item is selectable |
| `isSelectable()` | bool | Whether the item is selectable |
| `setEnable(bool)` | void | Set whether the item is enabled |
| `isEnable()` | bool | Whether the item is enabled |
| `setTextAlignment(Qt::Alignment)` | void | Set the text alignment |
| `textAlignment()` | `Qt::Alignment` | Get the text alignment |
| `setData(int role, const QVariant&)` | void | Set data for the specified role |
| `data(int role)` | QVariant | Get data for the specified role |

### Code Example

```cpp
// Method 1: Direct construction
SARibbonGalleryItem* item1 = new SARibbonGalleryItem(
    tr("Heading Style 1"), QIcon(":/icons/style1.svg"));
item1->setToolTip(tr("Apply Heading Style 1"));
group->addItem(item1);

// Method 2: Create from QAction
QAction* act = new QAction(QIcon(":/icons/style2.svg"), tr("Style 2"), this);
SARibbonGalleryItem* item2 = new SARibbonGalleryItem(act);
item2->setTextAlignment(Qt::AlignHCenter | Qt::AlignBottom);
group->addItem(item2);

// Method 3: Create and set data afterwards
SARibbonGalleryItem* item3 = new SARibbonGalleryItem();
item3->setText(tr("Custom Style"));
item3->setIcon(QIcon(":/icons/style3.svg"));
item3->setToolTip(tr("Apply Custom Heading Style"));
item3->setSelectable(true);
group->addItem(item3);
```

## SARibbonGalleryViewport Details

`SARibbonGalleryViewport` is the viewport window that displays all GalleryGroups when `SARibbonGallery` is expanded, inheriting from `QScrollArea`. It uses a vertical layout internally to manage multiple GalleryGroups.

### API Summary

| Method | Return Value | Description |
|--------|--------|------|
| `addWidget(QWidget*)` | void | Add a widget (without title) |
| `addWidget(QWidget*, const QString&)` | void | Add a widget with a title |
| `titleLabel(QWidget*)` | `QLabel*` | Get the title label corresponding to the widget |
| `removeWidget(QWidget*)` | void | Remove a widget |
| `galleryGroupList()` | `QList<SARibbonGalleryGroup*>` | Get all GalleryGroups |
| `galleryHeight()` | int | Get the Gallery height |
| `heightHintForWidth(int)` | int | Get the recommended height based on width |
| `popupGeometry(anchor, available)` | `QRect` | Compute the popup geometry from the gallery anchor and screen rectangles |
| `userPopupSize()` | `QSize` | Remembered user popup size (invalid when never resized) |
| `setUserPopupSize(QSize)` | void | Remember a size for the following popups |
| `clearUserPopupSize()` | void | Forget the remembered size |
| `hasUserPopupSize()` | bool | Whether a user size is remembered |

### Code Example

```cpp
// Get the Viewport and customize it
SARibbonGalleryViewport* viewport = gallery->getPopupViewPort();
if (viewport) {
    // Modify the title style of a GalleryGroup
    QLabel* title = viewport->titleLabel(group1);
    if (title) {
        title->setStyleSheet("font-size: 14px; font-weight: bold; color: #333;");
    }

    // Add a custom widget to the Viewport
    QWidget* customWidget = new QWidget(viewport);
    viewport->addWidget(customWidget, tr("Custom Area"));

    // Remove unwanted widgets
    // viewport->removeWidget(someWidget);
}

// Respond to the expand button to show more
connect(gallery, &SARibbonGallery::triggered, this, [](QAction* act) {
    qDebug() << "Gallery item triggered:" << act->text();
});
```

## SARibbonSystemButtonBar Detailed Methods

`SARibbonSystemButtonBar` is the system button bar on the right side of the window title bar, containing minimize, maximize, and close buttons. It also supports adding custom buttons and widgets.

### API Summary

| Method | Return Value | Description |
|--------|--------|------|
| `addAction(QAction*)` | void | Add an action button |
| `addMenuAction(QAction*, popupMode)` | void | Add a menu action |
| `addMenuAction(QMenu*, popupMode)` | `QAction*` | Add a menu and return the menu action |
| `addSeparator()` | `QAction*` | Add a separator |
| `addWidget(QWidget*)` | `QAction*` | Add a custom widget |
| `setupMinimizeButton(bool)` | void | Set the visibility of the minimize button |
| `setupMaximizeButton(bool)` | void | Set the visibility of the maximize button |
| `setupCloseButton(bool)` | void | Set the visibility of the close button |
| `setButtonWidthStretch(close, max, min)` | void | Set the button width ratio |
| `setWindowTitleHeight(int)` | void | Set the title bar height |
| `windowTitleHeight()` | int | Get the title bar height |
| `setWindowButtonWidth(int)` | void | Set the system button width |
| `windowButtonWidth()` | int | Get the system button width |
| `setWindowStates(Qt::WindowStates)` | void | Set the window state |
| `windowButtonFlags()` | `Qt::WindowFlags` | Get the button flags |
| `minimizeButton()` | `QAbstractButton*` | Get the minimize button |
| `maximizeButton()` | `QAbstractButton*` | Get the maximize button |
| `closeButton()` | `QAbstractButton*` | Get the close button |
| `setIconSize(const QSize&)` | void | Set the icon size |
| `iconSize()` | QSize | Get the icon size |
| `updateWindowFlag()` | void | Update window flags |

### Code Example

```cpp
void MainWindow::setupSystemButtonBar()
{
    SARibbonSystemButtonBar* sysBar = windowButtonBar();
    if (!sysBar) {
        return;
    }

    // Customize button width ratio
    sysBar->setButtonWidthStretch(4, 3, 3);

    // Add a separator
    sysBar->addSeparator();

    // Add a login button
    QAction* loginAction = new QAction(QIcon(":/icon/login.svg"), tr("Login"), this);
    sysBar->addAction(loginAction);
    connect(loginAction, &QAction::triggered, this, &MainWindow::onLogin);

    // Add a dropdown button with a menu
    QMenu* themeMenu = new QMenu(tr("Theme"), this);
    themeMenu->addAction(tr("Light"));
    themeMenu->addAction(tr("Dark"));
    sysBar->addMenuAction(themeMenu, QToolButton::MenuButtonPopup);

    // Add a custom widget
    QLabel* statusLabel = new QLabel(tr("Online"), sysBar);
    statusLabel->setStyleSheet("color: green; padding: 0 4px;");
    sysBar->addWidget(statusLabel);

    // Customize system button icon and size
    sysBar->setIconSize(QSize(16, 16));
}
```
