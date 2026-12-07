#ifndef SARIBBONPANELLAYOUT_H
#define SARIBBONPANELLAYOUT_H
#include "SARibbonGlobal.h"
#include <SARibbonCore/SARibbonPanelLayoutEngine.h>
#include <QLayout>
#include <QHash>
#include <QToolButton>
#include "SARibbonPanelItem.h"
class QToolButton;
class SARibbonPanel;
class SARibbonPanelLabel;

/**
 * \if ENGLISH
 * @brief Layout manager for SARibbonPanel
 * @details `SARibbonPanelLayout` is a custom `QLayout` subclass responsible for arranging `SARibbonToolButton`
 * @details and other widgets within a `SARibbonPanel`. It handles the complex Ribbon-specific layout logic,
 * @details including Large, Medium, and Small button proportions, and the optional title and option button.
 * \endif
 *
 * \if CHINESE
 * @brief SARibbonPanel的布局管理器
 * @details `SARibbonPanelLayout` 是一个自定义的 `QLayout` 子类，负责在 `SARibbonPanel` 内排列 `SARibbonToolButton`
 * @details 和其他窗口部件。它处理复杂的Ribbon特定布局逻辑，包括大、中、小按钮比例，以及可选的标题和选项按钮。
 * \endif
 */
class SA_RIBBON_EXPORT SARibbonPanelLayout : public QLayout
{
    Q_OBJECT
    friend class SARibbonPanel;

public:
    // Constructor for SARibbonPanelLayout
    explicit SARibbonPanelLayout(QWidget* p = nullptr);
    // Destructor for SARibbonPanelLayout
    ~SARibbonPanelLayout();
    // Gets the SARibbonPanel that owns this layout
    SARibbonPanel* ribbonPanel() const;

    // Inserts an action at a specific index with explicit placement (plan-07: popup mode is a placement param, no longer read from the action)
    void insertAction(int index,
                      QAction* act,
                      SARibbonPanelItem::RowProportion rp = SARibbonPanelItem::None,
                      QToolButton::ToolButtonPopupMode popMode = QToolButton::InstantPopup);

    // Sets the option action for the panel
    void setOptionAction(QAction* action);

    // Checks if an option action is set
    bool isHaveOptionAction() const;

    // Retrieves the SARibbonPanelItem associated with an action
    SARibbonPanelItem* panelItem(QAction* action) const;

    // Gets the last item added to the layout
    SARibbonPanelItem* lastItem() const;

    // Gets the widget associated with the last item
    QWidget* lastWidget() const;

    // Moves an item from one index to another
    void move(int from, int to);
    // Checks if layout needs to be reorganized
    bool isDirty() const;
    // Updates size
    void updateGeomArray();
    /// Invalidate cached button sizeHints
    void invalidateButtonSizeHintCache();
    /// Invalidate cached sizeHint for a specific widget
    void invalidateButtonSizeHintCache(QWidget* w);

    // Finds the index of an action in the layout
    int indexByAction(QAction* action) const;

    // Gets the height of the panel's title
    int panelTitleHeight() const;

    // Sets the height of the panel's title
    void setPanelTitleHeight(int newTitleHeight);

    // Checks if the panel's title is enabled for display
    bool isEnableShowPanelTitle() const;

    // Sets whether the panel's title is enabled for display
    void setEnableShowPanelTitle(bool on);

    // Gets the height of large buttons
    int largeButtonHeight() const;

    // Checks whether largeButtonHeight() comes from a real layout pass
    bool hasLayoutGeometry() const;

    // Gets the spacing between the title and the buttons
    int panelTitleSpace() const;

    // Sets the spacing between the title and the buttons
    void setPanelTitleSpace(int newTitleSpace);

    // Gets the panel's title label
    SARibbonPanelLabel* panelTitleLabel() const;

    // Sets the default icon size for tool buttons
    void setToolButtonIconSize(const QSize& smallSize, const QSize& largeSize);
    // Gets the default icon size for tool buttons
    QPair< QSize, QSize > toolButtonIconSize() const;

    // Large button icon size
    void setLargeIconSize(const QSize& largeSize);
    // Get large icon size
    QSize largeIconSize() const;

    // Small button icon size
    void setSmallIconSize(const QSize& largeSize);
    // Get small icon size
    QSize smallIconSize() const;

    // Check if word wrap is enabled
    bool isEnableWordWrap() const;
    // Maximum width this layout can use when its panel expands, 0 means unlimited
    int maximumExpandedWidth() const;
    // Maximum aspect ratio of buttons, this coefficient determines the maximum width of buttons
    qreal buttonMaximumAspectRatio() const;
    // Minimum width ratio of large buttons (relative to button height), this coefficient determines the minimum width of large buttons
    qreal largeButtonMinimumWidthRatio() const;

public:
    // Adds an item to the layout (SARibbonPanelLayout not supported)
    void addItem(QLayoutItem* item) Q_DECL_OVERRIDE;

    // QLayout required override functions
    QLayoutItem* itemAt(int index) const Q_DECL_OVERRIDE;

    // Removes and returns the item at the specified index
    QLayoutItem* takeAt(int index) Q_DECL_OVERRIDE;

    // Gets the number of items in the layout
    int count() const Q_DECL_OVERRIDE;

    // Checks if the layout is empty
    bool isEmpty() const Q_DECL_OVERRIDE;

    // Invalidates the layout, marking it as dirty
    void invalidate() Q_DECL_OVERRIDE;

    // Returns the directions in which the layout can expand
    Qt::Orientations expandingDirections() const Q_DECL_OVERRIDE;
    // Set geometry
    void setGeometry(const QRect& rect) Q_DECL_OVERRIDE;
    // Get minimum size
    QSize minimumSize() const Q_DECL_OVERRIDE;
    // Get size hint
    QSize sizeHint() const Q_DECL_OVERRIDE;

protected:
    // Gets the size of the option action button
    QSize optionActionButtonSize() const;
    // Layout action
    void doLayout();
    // Convert action to item, for pure Action, this function will create SARibbonToolButton
    // rp is used to tell Layout what kind of window to generate, see SARibbonPanelItem::RowProportion for details
    // popMode is the placement popup mode applied to the created tool button (plan-07: carried by the caller, not the action)
    SARibbonPanelItem* createItem(QAction* action,
                                  SARibbonPanelItem::RowProportion rp = SARibbonPanelItem::None,
                                  QToolButton::ToolButtonPopupMode popMode = QToolButton::InstantPopup);
    // Update geometry array
    void updateGeomArray(const QRect& setrect);
    // Recalculate expansion bar code, this function must be called after updateGeomArray function
    // Set text wrap enabled
    void setEnableWordWrap(bool on);
    // Set maximum aspect ratio of buttons, this coefficient determines the maximum width of buttons
    void setButtonMaximumAspectRatio(qreal fac = 1.4);
    // Set minimum width ratio of large buttons (relative to button height), this coefficient determines the minimum width of large buttons
    void setLargeButtonMinimumWidthRatio(qreal fac = 0.75);

private:
    // Calculate window width and maximum width based on column count
    void columnWidthInfo(int colindex, int& width, int& maximum) const;

    // Sets the panel's title label
    void setPanelTitleLabel(SARibbonPanelLabel* newTitleLabel);

private:
    QList< SARibbonPanelItem* > mItems;
    int mColumnCount { 0 };                       ///< 记录有多少列
    QSize mSizeHint;                              ///< sizeHint返回的尺寸
    int mMaximumExpandedWidth { 0 };               ///< 扩展时内容能吸收的最大宽度，0 表示不限宽
    SARibbon::Core::SARibbonPanelLayoutEngine mPanelLayoutEngine;  // plan-02 S5 Step B: algorithm + sizeHint cache moved into the core engine
    QSize mSmallToolButtonIconSize { 22, 22 };    ///< 记录小按钮图标尺寸
    QSize mLargeToolButtonIconSize { 32, 32 };    ///< 记录大按钮图标尺寸
    bool mDirty { true };                         ///< 用于标记是否需要刷新元素，参考QToolBarLayout源码
    int mLargeHeight { 0 };                       ///< 记录大图标的高度
    bool mHasLayoutGeometry { false };            ///< mLargeHeight是否来自一次真实（有效尺寸）的布局
    QRect mLastLayoutRect;                        ///< 最近一次setGeometry传入的布局矩形
    int mTitleHeight { 15 };                      ///< 标题区域高度
    int mTitleSpace { 2 };                        ///< 标题区域和按钮的间隔
    bool mEnableShowTitle { true };               ///< 是否运行显示panel标题
    SARibbonPanelLabel* mTitleLabel { nullptr };  ///< titlelabel指针
    QRect mTitleLabelGeometry;                    ///< titlelabel的位置
    QToolButton* mOptionActionBtn { nullptr };    ///< optionAction对应的button
    QRect mOptionActionBtnGeometry;               ///< optionAction的位置
    bool mEnableWordWrap { true };                ///< 是否允许文字换行
    qreal mButtonMaximumAspectRatio { 1.4 };      ///< 按钮的宽高比
    qreal mLargeButtonMinWidthRatio { 0.6 };      ///< 大按钮最小宽度比例（相对于高度）
    bool mInDoLayout { false };                   ///< doLayout执行期间为true；子控件show()会让Qt同步activate本布局造成重入，用此标志跳过
};

#endif  // SARIBBONPANELLAYOUT_H
