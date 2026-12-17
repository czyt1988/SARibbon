#ifndef SARIBBONTOOLBUTTON_H
#define SARIBBONTOOLBUTTON_H
#include "SARibbonGlobal.h"
#include <QToolButton>
#include <QDebug>

/**
 * \if ENGLISH
 * @brief Ribbon interface adapted tool button
 *
 * This button is designed specifically for the Ribbon interface, supporting two display modes: large buttons and small
 * buttons. It also supports automatic text wrapping for large buttons to optimize space usage.
 *
 * @note The icon size is dynamically adjusted according to the button size and cannot be set manually via `setIconSize`
 * \endif
 *
 * \if CHINESE
 * @brief Ribbon界面适用的toolButton
 *
 * 该按钮专为Ribbon界面设计，支持大按钮和小按钮两种显示模式。
 * 图标尺寸会根据按钮尺寸动态调整，无法通过 `setIconSize` 手动设置。
 * 大按钮模式下还支持文字自动换行，以优化空间利用。
 *
 * @note `setIconSize` 函数不在起作用，iconsize是根据当前尺寸动态调整的
 * \endif
 */
class SA_RIBBON_EXPORT SARibbonToolButton : public QToolButton
{
    Q_OBJECT
    SA_RIBBON_DECLARE_PRIVATE(SARibbonToolButton)
public:
    /**
     * @brief Button type enumeration / 按钮样式枚举
     */
    enum RibbonButtonType
    {
        /**
         * @brief Large button type, corresponding to the large button in SARibbonBar / 大按钮类型，此类型对应SARibbonBar的大按钮
         */
        LargeButton,

        /**
         * @brief Small button type, corresponding to the small button in SARibbonBar, equivalent to a normal toolbar
         * button / 小按钮类型，此类型对应SARibbonBar的小按钮，等同于普通工具条的按钮
         */
        SmallButton
    };
    Q_ENUM(RibbonButtonType)

    /**
     * @brief Layout factor structure for fine-tuning button appearance / 用于微调按钮外观的布局系数结构体
     */
    struct LayoutFactor
    {
        /**
         * @brief Coefficient for the height of two-line text in large button mode / 大按钮模式下，两行文本高度系数
         *
         * This coefficient determines the height of the rectangle for two-line text when word wrapping is enabled.
         * Two-line text area height = fontMetrics.lineSpacing * coefficient.
         *
         * 这个系数决定了文字换行时2行文本的矩形高度。
         * 两行文本区域高度 = fontMetrics.lineSpacing*系数
         *
         * @note This value should be greater than 2. / 此值应该大于2
         * @default 2.05
         */
        qreal twoLineHeightFactor { 2.05 };  // Note: Kept as literal for header inline initialization compatibility

        /**
         * @brief Coefficient for the height of single-line text in large button mode / 大按钮模式下，单行文本高度系数
         *
         * This coefficient determines the line height for single-line text.
         * Single-line text area height = fontMetrics.lineSpacing * coefficient.
         *
         * 这个系数决定了单行文本的行高度。
         * 单行文本区域高度 = fontMetrics.lineSpacing*系数
         *
         * @note This value should be greater than 1. / 此值应该大于1
         * @default 1.2
         */
        qreal oneLineHeightFactor { 1.2 };

        /**
         * @brief Maximum aspect ratio (width/height) for the button / 按钮最大宽高比
         *
         * The maximum width of the button text is determined by its height multiplied by this coefficient.
         * For example, if the button height is `h`, then the maximum caption width is `maxw = h * buttonMaximumAspectRatio`.
         * If the text cannot be fully displayed, an ellipsis (...) is appended and the button reserves its width, so the
         * visible width can exceed `h * ratio` by the ellipsis width. When a menu indicator shares the caption row, its
         * width is added to the button as well instead of shrinking the text area.
         *
         * 按钮文字部分的最大宽度为按钮高度*此系数，例如按钮高度为h，那么文字的最大宽度maxw=h*buttonMaximumAspectRatio。
         * 如果在此宽度下文字还无法完整显示，将使用省略号“…”截断；按钮会为省略号额外留出宽度，因此可见宽度最多比
         * h*ratio 多出一个省略号的宽度。当标题与菜单下拉指示器位于同一行时，按钮还会额外加宽一个指示器的宽度，
         * 而不是压缩文字区域。
         *
         * @default 1.4
         */
        qreal buttonMaximumAspectRatio { 1.4 };

        /**
         * @brief Minimum width ratio (relative to height) for large buttons / 大按钮最小宽度比例（相对于高度）
         *
         * The minimum width of a large button is determined by its height multiplied by this coefficient.
         * For example, if the button height is `h`, then the minimum width is `minw = h * largeButtonMinimumWidthRatio`.
         * When the text is short (e.g., two characters), the text width may be smaller than this minimum,
         * causing the button to look wider than necessary. Lowering this coefficient makes short-text buttons
         * more compact; setting it to 0 (or a negative value) removes the height-based minimum width constraint,
         * and only the icon width (plus margins) is kept as the lower bound.
         *
         * 大按钮的最小宽度为按钮高度*此系数，例如按钮高度为h，那么按钮最小宽度minw=h*largeButtonMinimumWidthRatio。
         * 当文字较短（如两个汉字）时，文字宽度可能小于此最小值，导致按钮显得过宽。调小此系数可以让短文字按钮更紧凑；
         * 设为0（或负值）则取消按高度计算的最小宽度约束，仅保留icon宽度（加边距）作为下限。
         *
         * @note Only effective for large buttons; small buttons are not affected. / 仅对大按钮生效，小按钮不受影响
         * @default 0.6
         */
        qreal largeButtonMinimumWidthRatio { 0.6 };
    };

public:
    explicit SARibbonToolButton(QWidget* parent = nullptr);
    explicit SARibbonToolButton(QAction* defaultAction, QWidget* parent = nullptr);
    ~SARibbonToolButton();

    // Get the current button type (LargeButton or SmallButton)
    RibbonButtonType buttonType() const;
    // Set the button type to LargeButton or SmallButton
    void setButtonType(const RibbonButtonType& buttonType);

    // Set whether text is displayed to the right of the icon
    void setEnableIconRightText(bool on);
    // Check if icon-right-text mode is enabled
    bool isEnableIconRightText() const;

    // Check if the button is a small ribbon button
    bool isSmallRibbonButton() const;
    // Check if the button is a large ribbon button
    bool isLargeRibbonButton() const;

    // Get the current spacing value
    int spacing() const;
    // Set the spacing between elements and the border
    void setSpacing(int v);

    // Force an update of the internal layout rectangles
    void updateRect();

    // Set the layout factor for fine-tuning the button's appearance
    void setLayoutFactor(const LayoutFactor& fac);
    // Get the layout factor for fine-tuning the button's appearance (const version)
    const LayoutFactor& layoutFactor() const;
    // Get the layout factor for fine-tuning the button's appearance (non-const version)
    LayoutFactor& layoutFactor();

    // Enables or disables automatic text wrapping for large buttons / 为大按钮启用或禁用自动文字换行
    void setEnableWordWrap(bool on);
    // Checks if automatic text wrapping is enabled / 检查是否启用了自动文字换行
    bool isEnableWordWrap() const;

    // Set whether the button shows a dropdown indicator even without a menu / 设置无菜单时是否也显示下拉箭头
    void setShowDropdownIndicator(bool on);
    // Check whether the button shows a dropdown indicator without a menu / 获取无菜单时是否也显示下拉箭头
    bool isShowDropdownIndicator() const;
    // Get the rect reserved for the dropdown indicator / 获取为下拉箭头预留的矩形
    QRect indicatorRect() const;
    // Get the rect used to draw the caption / 获取绘制文字用的矩形
    QRect textRect() const;

    // Sets the button's maximum aspect ratio (width/height) / 设置按钮的最大宽高比
    void setButtonMaximumAspectRatio(qreal v = 1.4);
    // Gets the button's maximum aspect ratio (width/height) / 获取按钮的最大宽高比
    qreal buttonMaximumAspectRatio() const;

    // Sets the minimum width ratio (relative to height) for large buttons / 设置大按钮的最小宽度比例（相对于高度）
    void setLargeButtonMinimumWidthRatio(qreal v = 0.75);
    // Gets the minimum width ratio (relative to height) for large buttons / 获取大按钮的最小宽度比例
    qreal largeButtonMinimumWidthRatio() const;

    // Invalidates the cached size hint / 使缓存的size hint失效
    void invalidateSizeHint();

    /// Invalidate the cached icon pixmap so the next paint regenerates it
    void invalidateIconCache();

    /// Set the button icon, invalidating any cached icon pixmap first
    void setIcon(const QIcon& icon);

    // 大按钮尺寸
    void setLargeIconSize(const QSize& largeSize);
    QSize largeIconSize() const;

    // 小按钮尺寸
    void setSmallIconSize(const QSize& smallSize);
    QSize smallIconSize() const;

public:
    virtual QSize sizeHint() const Q_DECL_OVERRIDE;
    virtual QSize minimumSizeHint() const Q_DECL_OVERRIDE;

protected:
    virtual void paintEvent(QPaintEvent* e) Q_DECL_OVERRIDE;
    virtual void resizeEvent(QResizeEvent* e) Q_DECL_OVERRIDE;
    virtual void mouseMoveEvent(QMouseEvent* e) Q_DECL_OVERRIDE;
    virtual void mousePressEvent(QMouseEvent* e) Q_DECL_OVERRIDE;
    virtual void mouseReleaseEvent(QMouseEvent* e) Q_DECL_OVERRIDE;
    virtual void focusOutEvent(QFocusEvent* e) Q_DECL_OVERRIDE;
    virtual void leaveEvent(QEvent* e) Q_DECL_OVERRIDE;
    virtual bool hitButton(const QPoint& pos) const Q_DECL_OVERRIDE;
    virtual bool event(QEvent* e) Q_DECL_OVERRIDE;
    virtual void changeEvent(QEvent* e) Q_DECL_OVERRIDE;
    virtual void actionEvent(QActionEvent* e) Q_DECL_OVERRIDE;

    // Paints the button's background and frame / 绘制按钮的背景和边框
    virtual void paintButton(QPainter& p, const QStyleOptionToolButton& opt);
    // Paints the button's icon / 绘制按钮的图标
    virtual void paintIcon(QPainter& p, const QStyleOptionToolButton& opt, const QRect& iconDrawRect);
    // Paints the button's text / 绘制按钮的文字
    virtual void paintText(QPainter& p, const QStyleOptionToolButton& opt, const QRect& textDrawRect);
    // Paints the button's indicator (e.g., dropdown arrow) / 绘制按钮的指示器（例如下拉箭头）
    virtual void paintIndicator(QPainter& p, const QStyleOptionToolButton& opt, const QRect& indicatorDrawRect);

    /**
     * @brief 创建图标pixmap，子类可以重写此函数以自定义图标绘制
     * @param opt 样式选项
     * @param iconSize 图标尺寸
     * @return 图标pixmap
     * @note 此函数在paintIcon中被调用，提供扩展点给子类
     */
    virtual QPixmap createIconPixmap(const QStyleOptionToolButton& opt, const QSize& iconSize) const;

private:
    static void drawArrow(const QStyle* style,
                          const QStyleOptionToolButton* toolbutton,
                          const QRect& rect,
                          QPainter* painter,
                          const QWidget* widget = 0);
};

namespace SA
{
QDebug operator<<(QDebug debug, const QStyleOptionToolButton& opt);
}
#endif  // SARIBBONTOOLBUTTON_H
