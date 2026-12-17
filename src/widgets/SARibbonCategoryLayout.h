#ifndef SARIBBONCATEGORYLAYOUT_H
#define SARIBBONCATEGORYLAYOUT_H
#include "SARibbonGlobal.h"
#include <SARibbonCore/SARibbonAbstractLayoutItem.h>
#include <SARibbonCore/SARibbonCategoryLayoutEngine.h>
#include <QLayout>
#include <QList>
#include <QMap>
#include "SARibbonCategory.h"

class SARibbonPanel;
class SARibbonCategoryLayoutItem;
class SARibbonSeparatorWidget;
class SARibbonPanelCompressedButton;
class SARibbonPanelPopup;

/**
 * \if ENGLISH
 * @brief Layout class for SARibbonCategory
 * @details This class handles the layout of panels in a SARibbonCategory, including scrolling and animation support
 * \endif
 *
 * \if CHINESE
 * @brief SARibbonCategory 的布局类
 * @details 此类处理 SARibbonCategory 中面板的布局，包括滚动和动画支持
 * \endif
 */
class SA_RIBBON_EXPORT SARibbonCategoryLayout : public QLayout
{
    Q_OBJECT
    // plan-02 S6 Step B: category layout algorithm moved into the core engine
    SARibbon::Core::SARibbonCategoryLayoutEngine mCategoryLayoutEngine;
    SA_RIBBON_DECLARE_PRIVATE(SARibbonCategoryLayout)
public:
    Q_PROPERTY(int scrollPosition READ scrollPosition WRITE setScrollPosition)
    // == Cache members (mutable for const lazy evaluation) ==
private:
    mutable QSize mCachedSizeHint;
    mutable QSize mCachedMinSizeHint;
public:
    // Constructor for SARibbonCategoryLayout
    explicit SARibbonCategoryLayout(SARibbonCategory* parent);
    // Destructor for SARibbonCategoryLayout
    ~SARibbonCategoryLayout();

    // Get the parent SARibbonCategory
    SARibbonCategory* ribbonCategory() const;

    // Add a layout item (overridden from QLayout)
    virtual void addItem(QLayoutItem* item) override;
    // Get the layout item at the specified index (overridden from QLayout)
    virtual QLayoutItem* itemAt(int index) const override;
    // Take the layout item at the specified index (overridden from QLayout)
    virtual QLayoutItem* takeAt(int index) override;
    // Take the panel item at the specified index
    SARibbonCategoryLayoutItem* takePanelItem(int index);
    // Take the panel item for the specified panel
    SARibbonCategoryLayoutItem* takePanelItem(SARibbonPanel* panel);
    // Remove a panel and its separator
    bool takePanel(SARibbonPanel* panel);
    // Get the number of layout items (overridden from QLayout)
    virtual int count() const override;
    // Set the geometry of the layout (overridden from QLayout)
    void setGeometry(const QRect& rect) override;
    // Get the size hint of the layout (overridden from QLayout)
    QSize sizeHint() const override;
    // Get the minimum size of the layout (overridden from QLayout)
    QSize minimumSize() const override;
    // Get the expanding directions of the layout (overridden from QLayout)
    Qt::Orientations expandingDirections() const override;
    // Invalidate the layout (overridden from QLayout)
    void invalidate() override;
    // Add a panel to the layout
    void addPanel(SARibbonPanel* panel);
    // Insert a panel at the specified index
    void insertPanel(int index, SARibbonPanel* panel);
    // Get the content size of the category
    QSize categoryContentSize() const;
    // Update geometry of the layout
    void updateGeometryArr();

    // Execute layout adjustment
    void doLayout();

    // Get all panels in the layout
    QList< SARibbonPanel* > panels() const;

    // Find a panel by its object name
    SARibbonPanel* panelByObjectName(const QString& objname) const;
    // Find a panel by its name
    SARibbonPanel* panelByName(const QString& panelname) const;
    // Find a panel by its index
    SARibbonPanel* panelByIndex(int i) const;
    // Move a panel from one position to another
    void movePanel(int from, int to);
    // Get the number of panels
    int panelCount() const;
    // Find the index of a panel
    int panelIndex(SARibbonPanel* p) const;
    // Get all panels in the layout
    QList< SARibbonPanel* > panelList() const;
    // Execute scrolling
    void scroll(int px);
    // Scroll to a specified position
    void scrollTo(int targetX);
    // Animate scrolling by a specified distance
    void scrollByAnimate(int px);
    // Animate scrolling to a specified position
    void scrollToByAnimate(int targetX);
    // Get the current scroll position
    int scrollPosition() const;
    // Set the scroll position
    void setScrollPosition(int pos);
    // Check if scrolling animation is in progress
    bool isAnimatingScroll() const;
    // Check if the layout has been scrolled
    bool isScrolled() const;
    // Get the total width of the content
    int categoryTotalWidth() const;
    // Set the alignment of the category
    void setCategoryAlignment(SARibbonAlignment al);
    // Get the alignment of the category
    SARibbonAlignment categoryAlignment() const;
    // Set the duration of the animation
    void setAnimationDuration(int duration);
    // Get the duration of the animation
    int animationDuration() const;

    // Set whether panels can be compressed into buttons when they do not fit
    void setPanelCompressionEnabled(bool on);
    // Check whether panel compression is enabled
    bool isPanelCompressionEnabled() const;
    // Set the order in which panels are compressed, listed panels are compressed first
    void setPanelCollapseOrder(const QList< SARibbonPanel* >& order);
    // Get the order in which panels are compressed
    QList< SARibbonPanel* > panelCollapseOrder() const;
    // Check whether the given panel is currently compressed
    bool isPanelCompressed(SARibbonPanel* panel) const;
private Q_SLOTS:
    void onLeftScrollButtonClicked();
    void onRightScrollButtonClicked();

private:
    void setupAnimateScroll();
    // Update scroll offset by translating pre-calculated geometries without full recalculation
    void updateScrollOffset(int newXBase);
    // Update scroll button visibility flags based on current scroll position
    void updateScrollButtonVisibility();
    // Show the popup hosting the given compressed panel
    void showCompressedPanelPopup(SARibbonPanel* panel);
    // Create the compressed button of an item on demand
    SARibbonPanelCompressedButton* ensureCompressedButton(SARibbonCategoryLayoutItem* item);
    // Apply the category's button style to a compressed button
    void syncCompressedButtonStyle(SARibbonPanelCompressedButton* button);
    // Refresh the compressed button from its panel and return its width
    int compressedButtonWidth(SARibbonCategoryLayoutItem* item);
};

/**
 * \if ENGLISH
 * @brief Layout item for SARibbonCategoryLayout
 * @details This class is used to identify items in SARibbonCategoryLayout, including panels and their associated separators
 * \endif
 *
 * \if CHINESE
 * @brief SARibbonCategoryLayoutItem，用于标识SARibbonCategoryLayout的item
 * @details 此类用于标识 SARibbonCategoryLayout 中的项目，包括面板及其关联的分隔符
 * \endif
 */
class SA_RIBBON_EXPORT SARibbonCategoryLayoutItem : public QWidgetItem,
                                        public SARibbon::Core::SARibbonAbstractCategoryItem
{
public:
    // Constructor for SARibbonCategoryLayoutItem
    explicit SARibbonCategoryLayoutItem(SARibbonPanel* w);
    // Destructor for SARibbonCategoryLayoutItem
    ~SARibbonCategoryLayoutItem();
    SARibbonSeparatorWidget* separatorWidget;
    SARibbonPanelCompressedButton* compressedButton;  ///< Button shown in place of the panel when compressed
    // Convert the internal widget to a SARibbonPanel
    SARibbonPanel* toPanelWidget();
    // plan-02 S6：引擎写契约字段 resultGeometry/resultSeparatorGeometry（单真源），
    // 2.x 的两个字段名以引用成员绑定（存量 doLayout/updateScrollOffset 读写零改动）
    QRect& mWillSetGeometry;
    QRect& mWillSetSeparatorGeometry;
    // 契约：Category 侧 isHidden = QWidgetItem::isEmpty 默认语义（控件隐藏且非窗口）
    bool isHidden() const Q_DECL_OVERRIDE;
    // 契约：expandingDirections 精确映射 SARibbonPanel::isExpanding（2.x 判定源）
    void applyGeometry(const QRect& rect) Q_DECL_OVERRIDE;
    QSize sizeHint() const Q_DECL_OVERRIDE;
    Qt::Orientations expandingDirections() const Q_DECL_OVERRIDE;
    // Contract: content width ceiling of the expanding panel (forwards SARibbonPanel::maximumExpandedWidth, 0 = unlimited)
    int maximumExpandedWidth() const Q_DECL_OVERRIDE;
};
#endif  // SARIBBONCATEGORYLAYOUT_H
