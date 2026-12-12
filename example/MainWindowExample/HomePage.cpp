#include "HomePage.h"

#include "AppIcons.h"
#include "AppTheme.h"
#include "SARibbonBar.h"

#include <QAbstractButton>
#include <QCoreApplication>
#include <QEvent>
#include <QFontMetrics>
#include <QFrame>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QIcon>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QPolygonF>
#include <QPushButton>
#include <QScrollArea>
#include <QSizePolicy>
#include <QStyle>
#include <QVBoxLayout>
#include <QtGlobal>
#include <QtMath>

/**
 * \if ENGLISH
 * @brief Private widgets and painting helpers of the start page
 * @details The start page needs three things QSS cannot give it: a rounded surface that owns a
 *          layout (the hero and the log card), a clickable card with hover, pressed and focus
 *          states painted from the same tokens the rest of the chrome uses, and a few measurements
 *          shared by all of them. They live here so HomePage.h stays a presentation contract.
 *
 *          Painting rule for every class in this namespace: read AppTheme::colors() at paint time,
 *          never cache a QColor, and repaint from changeEvent() on QEvent::PaletteChange and
 *          QEvent::StyleChange. That is what makes the page follow a theme switch without being
 *          rebuilt.
 * @note The classes are declared in a named namespace (not an anonymous one) because moc has to
 *       emit meta objects for them; HomePage.cpp ends with the matching `#include
 *       "HomePage.moc"`.
 * \endif
 *
 * \if CHINESE
 * @brief 起始页的私有控件与绘制辅助
 * @details 起始页有三件事是 QSS 给不了的：带圆角且承载布局的表面（Hero 卡片与日志卡片）、
 *          具备悬停/按下/焦点状态且用同一套令牌自绘的可点击卡片，以及它们共用的若干度量。
 *          它们放在这里，让 HomePage.h 保持为一份呈现契约。
 *
 *          本命名空间内所有类的绘制规则：在绘制时读取 AppTheme::colors()，绝不缓存 QColor，
 *          并在 changeEvent() 里对 QEvent::PaletteChange 与 QEvent::StyleChange 重绘。
 *          这正是页面无需重建就能跟随主题切换的原因。
 * @note 这些类放在具名命名空间（而非匿名命名空间）里，因为 moc 需要为它们生成元对象；
 *       HomePage.cpp 末尾有配套的 `#include "HomePage.moc"`。
 * \endif
 */
namespace HomePagePrivate
{

/// Card corner radius, matching the 8px of the design spec
constexpr int kCardRadius = 8;

/// Badge corner radius, one step tighter than the card
constexpr int kBadgeRadius = 6;

/// Inner padding of a painted card
constexpr int kCardPadding = 12;

/// Height of a quick action card; uniform, so one row never looks ragged
constexpr int kQuickHeight = 84;

/// Height of a feature card; uniform, so the two grid rows match
constexpr int kFeatureHeight = 100;

/// Smallest height a quick action card may be squeezed to before the page scrolls
constexpr int kQuickMinHeight = 64;

/// Smallest height a feature card may be squeezed to before the page scrolls
constexpr int kFeatureMinHeight = 68;

/**
 * \if ENGLISH
 * @brief Rounded surface that owns a layout
 * @details The start page has exactly two "elevated" surfaces: the hero and the log card. They are
 *          painted rather than QSS styled so the page keeps its hierarchy even when the
 *          application stylesheet has not been installed yet, and so the hero can tint its
 *          background with the brand accent instead of the spec's drop shadow (a shadow on a white
 *          page reads as dirt, an accent tint reads as hierarchy).
 * @note Add children through its layout; the paint event only draws the surface.
 * \endif
 *
 * \if CHINESE
 * @brief 承载布局的圆角表面
 * @details 起始页只有两个"抬升"表面：Hero 卡片与日志卡片。它们自绘而不是交给 QSS，这样即使应用
 *          样式表尚未安装页面也保持层次；同时 Hero 可以用品牌色微调背景，而不必使用规范里的投影
 *          （白底上的投影像脏点，而强调色微调能清晰表达层次）。
 * @note 子控件通过它的布局添加；绘制事件只画表面。
 * \endif
 */
class SurfaceCard : public QWidget
{
    Q_OBJECT
public:
    /// Which surface this card is; decides the tint of the fill and the border
    enum Variant
    {
        Hero,
        Console
    };

    // Constructor
    SurfaceCard(Variant variant, QWidget* parent)
        : QWidget(parent), mVariant(variant)
    {
        setAttribute(Qt::WA_StyledBackground, false);
    }

    // Variant of this surface
    Variant variant() const
    {
        return mVariant;
    }

protected:
    // Paints the rounded surface with the current tokens
    void paintEvent(QPaintEvent* event) override
    {
        Q_UNUSED(event);
        const AppTheme::Colors& colors = AppTheme::colors();
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const QRectF body = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        QColor fill        = colors.surface;
        QColor border      = colors.border;
        if (mVariant == Hero) {
            // A single accent tint over the card surface: the hero reads as the primary surface
            // without adding a second hue or a shadow.
            fill   = AppTheme::blend(colors.surface, colors.accent, AppTheme::isDark() ? 0.07 : 0.04);
            border = AppTheme::blend(colors.border, colors.accent, 0.30);
        }
        painter.setPen(QPen(border, 1.0));
        painter.setBrush(fill);
        painter.drawRoundedRect(body, kCardRadius, kCardRadius);
    }

    // Repaint when the palette or the style changes
    void changeEvent(QEvent* event) override
    {
        switch (event->type()) {
        case QEvent::PaletteChange:
        case QEvent::StyleChange:
        case QEvent::FontChange:
            update();
            break;
        default:
            break;
        }
        QWidget::changeEvent(event);
    }

private:
    Variant mVariant;  ///< Which surface this card is
};

/**
 * \if ENGLISH
 * @brief Clickable card of the start page
 * @details A quick action or a feature entry. It is an abstract button, not a styled widget, so
 *          keyboard activation, focus traversal, accessibility and click semantics come from Qt
 *          while the painting stays fully token driven: rounded 8px surface, 1px hairline border,
 *          hover fill and accent border on hover, a 2px accent ring on keyboard focus.
 *
 *          Two variants share the painting: Quick is a horizontal tile used by the quick action
 *          row, Feature is a vertical tile with a navigation chevron used by the feature grid.
 *          A missing icon is a normal state (the icon set is regenerated independently), so the
 *          card simply paints without the badge instead of leaving an empty hole.
 * @note The card emits commandTriggered() only through HomePage; it stores the command id and lets
 *       the page connect clicked() to the signal.
 * \endif
 *
 * \if CHINESE
 * @brief 起始页的可点击卡片
 * @details 快捷操作或功能入口。它继承自抽象按钮而不是样式化控件：键盘激活、焦点遍历、可访问性和点击
 *          语义由 Qt 提供，绘制则完全由令牌驱动：8px 圆角表面、1px 发丝边框、悬停填充与强调色边框、
 *          键盘焦点时 2px 强调色描边。
 *
 *          两种变体共用绘制：Quick 是快捷操作行使用的横向磁贴，Feature 是功能网格使用的带导航箭头的
 *          纵向磁贴。图标缺失是正常状态（图标集独立重新生成），因此卡片直接不带徽标绘制，而不是留下
 *          空洞。
 * @note 卡片不直接发出 commandTriggered()；它保存命令 id，由页面把 clicked() 连接到信号。
 * \endif
 */
class HomeCard : public QAbstractButton
{
    Q_OBJECT
public:
    /// Card shape used by the painted layout and by sizeHint()
    enum Variant
    {
        Quick,
        Feature
    };

    // Constructor
    HomeCard(const QString& command, Variant variant, QWidget* parent)
        : QAbstractButton(parent), mCommand(command), mVariant(variant)
    {
        setFocusPolicy(Qt::StrongFocus);
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_Hover, true);
        // Preferred, not Fixed: a short window may compress the cards down to minimumSizeHint()
        // instead of forcing the start page into a scroll area.
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        refreshFonts();
    }

    // Command id emitted through HomePage
    QString command() const
    {
        return mCommand;
    }

    // Set the icon by name from the design manifest
    void setIconName(const QString& name)
    {
        mIconName = name;
        mIcon     = AppIcons::icon(name);
        setAccessibleDescription(name);
        update();
    }

    // Set the primary line of the card
    void setTitle(const QString& title)
    {
        mTitle = title;
        setAccessibleName(title);
        updateGeometry();
        update();
    }

    // Set the secondary line of the card
    void setCaption(const QString& caption)
    {
        mCaption = caption;
        updateGeometry();
        update();
    }

    // Re-read the fonts of the active theme
    void refreshFonts()
    {
        mTitleFont   = AppTheme::titleFont();
        mCaptionFont = AppTheme::captionFont();
        const qreal basePointSize = QGuiApplication::font().pointSizeF();
        if (basePointSize > 0.0) {
            // One step above body size: cards carry short labels, the display font would shout.
            mTitleFont.setPointSizeF(qMax(6.0, basePointSize + 1.0));
        }
        updateGeometry();
        update();
    }

    // Preferred size derived from the painted content
    QSize sizeHint() const override
    {
        const QFontMetrics titleMetrics(mTitleFont);
        const QFontMetrics captionMetrics(mCaptionFont);
        const int textWidth = qMax(titleMetrics.horizontalAdvance(mTitle), captionMetrics.horizontalAdvance(mCaption));
        const int badge     = badgeSize() + 12;
        const int height    = (mVariant == Quick ? kQuickHeight : kFeatureHeight);
        return QSize(textWidth + badge + 2 * kCardPadding + 24, height);
    }

    // Minimum size that still paints a readable card; the gap to sizeHint() is what lets a short
    // window compress the grid instead of showing a scroll bar.
    QSize minimumSizeHint() const override
    {
        return mVariant == Quick ? QSize(180, kQuickMinHeight) : QSize(200, kFeatureMinHeight);
    }

protected:
    // Paint the card from the current tokens
    void paintEvent(QPaintEvent* event) override
    {
        Q_UNUSED(event);
        const AppTheme::Colors& colors = AppTheme::colors();
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setRenderHint(QPainter::TextAntialiasing, true);

        const bool hovered = mHover && isEnabled();
        const bool focused = hasFocus() && isEnabled();
        const bool down    = isDown() && isEnabled();

        const qreal borderWidth = focused ? 2.0 : 1.0;
        const qreal half        = borderWidth / 2.0;
        const QRectF body       = QRectF(rect()).adjusted(half, half, -half, -half);

        QColor fill = colors.surface;
        if (!isEnabled()) {
            fill = colors.surfaceAlt;
        } else if (down) {
            fill = colors.pressed;
        } else if (hovered) {
            fill = colors.hover;
        }

        QColor border = colors.border;
        if (!isEnabled()) {
            border = colors.divider;
        } else if (focused) {
            border = colors.accent;
        } else if (hovered) {
            border = colors.accent;
        }

        painter.setPen(QPen(border, borderWidth));
        painter.setBrush(fill);
        painter.drawRoundedRect(body, kCardRadius, kCardRadius);

        const QRectF inner = body.adjusted(kCardPadding, kCardPadding, -kCardPadding, -kCardPadding);
        QRectF badgeRect;
        if (!mIcon.isNull() && !inner.isEmpty()) {
            const int badge = badgeSize();
            badgeRect       = QRectF(inner.left(), inner.center().y() - badge / 2.0, badge, badge);
            // The badge is an accent tint in light themes. In dark themes an accent tinted tile would
            // swallow the accent detail of the glyph (blue on blue), so the tile lifts neutrally
            // instead and the glyph keeps its contrast.
            const QColor badgeFill = AppTheme::isDark() ? AppTheme::blend(colors.surface, colors.text, 0.10)
                                                        : colors.accentSoft;
            painter.setPen(Qt::NoPen);
            painter.setBrush(badgeFill);
            painter.drawRoundedRect(badgeRect, kBadgeRadius, kBadgeRadius);
            // ~60% of the tile: the icon viewBox has its own 2.5px margin, so a smaller ratio reads
            // as a faint blob rather than a glyph.
            const int iconSide = qRound(badge * 0.62);
            const QRectF iconRect(badgeRect.center().x() - iconSide / 2.0,
                                  badgeRect.center().y() - iconSide / 2.0,
                                  iconSide,
                                  iconSide);
            mIcon.paint(&painter,
                        iconRect.toRect(),
                        Qt::AlignCenter,
                        isEnabled() ? QIcon::Normal : QIcon::Disabled);
        }

        // Both variants are horizontal tiles: a left aligned icon badge, a two line text block and,
        // for the feature grid, a navigation chevron on the right. Keeping one layout makes the row
        // heights independent of which icons the active icon set happens to provide.
        const qreal left         = badgeRect.isNull() ? inner.left() : badgeRect.right() + 12.0;
        const qreal rightReserve = mVariant == Feature ? 20.0 : 0.0;
        const QRectF textRect(left,
                              inner.top(),
                              qMax(0.0, inner.right() - left - rightReserve),
                              qMax(0.0, inner.height()));

        const QFontMetrics titleMetrics(mTitleFont);
        const QFontMetrics captionMetrics(mCaptionFont);
        const int titleHeight   = titleMetrics.height();
        const int captionHeight = captionMetrics.height();
        const int blockHeight   = titleHeight + 2 + captionHeight;
        const qreal textTop     = textRect.center().y() - blockHeight / 2.0;

        painter.setFont(mTitleFont);
        painter.setPen(isEnabled() ? colors.text : colors.textDisabled);
        const QString titleText = titleMetrics.elidedText(mTitle, Qt::ElideRight, qRound(textRect.width()));
        painter.drawText(QRectF(textRect.left(), textTop, textRect.width(), titleHeight),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         titleText);

        painter.setFont(mCaptionFont);
        painter.setPen(isEnabled() ? colors.textMuted : colors.textDisabled);
        const QString captionText = captionMetrics.elidedText(mCaption, Qt::ElideRight, qRound(textRect.width()));
        painter.drawText(QRectF(textRect.left(), textTop + titleHeight + 2, textRect.width(), captionHeight),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         captionText);

        // Navigation affordance of the feature grid: a painted chevron, so the card needs no icon
        if (mVariant == Feature && isEnabled()) {
            QPen chevronPen(hovered || focused ? colors.accent : colors.textMuted, 1.5);
            chevronPen.setCapStyle(Qt::RoundCap);
            chevronPen.setJoinStyle(Qt::RoundJoin);
            painter.setPen(chevronPen);
            painter.setBrush(Qt::NoBrush);
            const qreal cx = body.right() - kCardPadding + 1.0;
            const qreal cy = body.center().y();
            QPolygonF chevron;
            chevron << QPointF(cx - 4.0, cy - 4.5) << QPointF(cx, cy) << QPointF(cx - 4.0, cy + 4.5);
            painter.drawPolyline(chevron);
        }
    }

    // Track hover for the painted hover state
    bool event(QEvent* event) override
    {
        switch (event->type()) {
        case QEvent::HoverEnter:
        case QEvent::Enter:
            if (!mHover) {
                mHover = true;
                update();
            }
            break;
        case QEvent::HoverLeave:
        case QEvent::Leave:
            if (mHover) {
                mHover = false;
                update();
            }
            break;
        default:
            break;
        }
        return QAbstractButton::event(event);
    }

    // Space and Enter both activate a focused card
    void keyPressEvent(QKeyEvent* event) override
    {
        if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
            click();
            event->accept();
            return;
        }
        QAbstractButton::keyPressEvent(event);
    }

    // Repaint when the palette or the style changes
    void changeEvent(QEvent* event) override
    {
        switch (event->type()) {
        case QEvent::PaletteChange:
        case QEvent::StyleChange:
            refreshFonts();
            break;
        default:
            break;
        }
        QAbstractButton::changeEvent(event);
    }

private:
    // Side of the icon badge in logical pixels
    int badgeSize() const
    {
        return mVariant == Quick ? 40 : 36;
    }

    QString mCommand;    ///< Command id emitted through HomePage
    QString mIconName;   ///< Icon name from the design manifest
    QString mTitle;      ///< Primary line
    QString mCaption;    ///< Secondary line
    QIcon mIcon;         ///< Resolved themed icon, may be null
    QFont mTitleFont;    ///< Cached title font of the active theme
    QFont mCaptionFont;  ///< Cached caption font of the active theme
    Variant mVariant;    ///< Painted variant
    bool mHover { false };
};

// Section label shared by the page: uppercase, letter spread, muted
QLabel* makeSectionLabel(const QString& text, QWidget* parent)
{
    QLabel* label = new QLabel(parent);
    label->setObjectName(QStringLiteral("homeSectionLabel"));
    label->setText(text.toUpper());
    label->setFont(AppTheme::sectionFont());
    label->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    return label;
}

// Placeholder shown inside the log card until the host hands over the real console
QLabel* makeConsolePlaceholder(QWidget* parent)
{
    QLabel* placeholder = new QLabel(parent);
    placeholder->setObjectName(QStringLiteral("homeConsoleEmpty"));
    placeholder->setText(QCoreApplication::translate("HomePage",
                                                     "> The demo log is docked here: every command of this page "
                                                     "is echoed into it."));
    placeholder->setFont(AppTheme::monoFont());
    placeholder->setWordWrap(true);
    placeholder->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    placeholder->setContentsMargins(10, 8, 10, 8);
    return placeholder;
}

}  // namespace HomePagePrivate

using HomePagePrivate::HomeCard;
using HomePagePrivate::SurfaceCard;

/**
 * \if ENGLISH
 * @brief Build the start page
 * @details The page is created once and only ever restyled: refreshTheme() re-reads the tokens and
 *          repaints, so a ribbon theme switch never rebuilds the card tree.
 * @param parent Parent widget
 * \endif
 *
 * \if CHINESE
 * @brief 构建起始页
 * @details 页面只创建一次，之后只做样式刷新：refreshTheme() 重新读取令牌并重绘，因此 ribbon 主题切换
 *          不会重建卡片树。
 * @param parent 父控件
 * \endif
 */
HomePage::HomePage(QWidget* parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("homePage"));
    setAutoFillBackground(false);
    buildUi();
    refreshTheme();
}

/**
 * \if ENGLISH
 * @brief Show the document name in the hero subtitle block
 * @details The hero carries three lines: product name, tagline and document state. This updates the
 *          state line, which is the subtitle area of the hero.
 * @param name Document name; an empty string restores the "no document" state
 * \endif
 *
 * \if CHINESE
 * @brief 在 Hero 副标题区域显示文档名
 * @details Hero 有三行：产品名、标语与文档状态。本函数更新状态行，即 Hero 的副标题区域。
 * @param name 文档名；空字符串恢复"未打开文档"状态
 * \endif
 */
void HomePage::setDocumentName(const QString& name)
{
    mDocumentName = name;
    if (mDocumentLabel) {
        mDocumentLabel->setText(mDocumentName.isEmpty()
                                    ? tr("No document open - start with New document")
                                    : tr("Current document: %1").arg(mDocumentName));
    }
    if (mHeroSubtitle) {
        const QString tagline = tr("Office-style ribbon UI for Qt");
        mHeroSubtitle->setText(tagline);
    }
}

/**
 * \if ENGLISH
 * @brief Hand the demo log console to the page
 * @details The console belongs to MainWindow (it collects every demo command), so the page only
 *          adopts it into the card and lets the host keep ownership. Passing nullptr restores the
 *          placeholder, which is what a page without a console shows.
 * @note The previous occupant is never destroyed unless it is the page's own placeholder.
 * @param console Console widget, or nullptr to show the placeholder
 * \endif
 *
 * \if CHINESE
 * @brief 把演示日志控制台交给页面
 * @details 控制台属于 MainWindow（它收集所有演示命令），页面只是把它接纳进卡片，所有权仍在宿主手里。
 *          传入 nullptr 恢复占位提示，也就是没有控制台时页面显示的内容。
 * @note 除页面自己的占位提示外，之前的占用控件不会被销毁。
 * @param console 控制台控件；传 nullptr 显示占位提示
 * \endif
 */
void HomePage::setConsoleWidget(QWidget* console)
{
    if (!mConsoleHost || !mConsoleLayout) {
        return;
    }
    if (console && console->parentWidget() == mConsoleHost && mConsoleLayout->indexOf(console) >= 0) {
        return;
    }
    while (QLayoutItem* item = mConsoleLayout->takeAt(0)) {
        if (QWidget* occupant = item->widget()) {
            occupant->hide();
            if (occupant->objectName() == QLatin1String("homeConsoleEmpty")) {
                occupant->deleteLater();
            } else {
                // Keep the host's widget alive and parented, just out of the layout: reparenting it
                // to nullptr would turn it into a stray top level window.
                occupant->setParent(mConsoleHost);
            }
        }
        delete item;
    }
    if (console) {
        console->setParent(mConsoleHost);
        mConsoleLayout->addWidget(console);
        console->show();
        return;
    }
    mConsoleLayout->addWidget(HomePagePrivate::makeConsolePlaceholder(mConsoleHost));
}

/**
 * \if ENGLISH
 * @brief Re-read AppTheme tokens and repaint
 * @details Reapplies every font (the application font may have changed), refreshes the texts that
 *          embed the active appearance and asks the painted cards for a repaint. Called from
 *          changeEvent() and by MainWindow after applyApplicationTheme().
 * \endif
 *
 * \if CHINESE
 * @brief 重新读取 AppTheme 令牌并重绘
 * @details 重新应用所有字体（应用字体可能已变），刷新嵌入了当前外观的文本，并让自绘卡片重绘。
 *          由 changeEvent() 调用，MainWindow 在 applyApplicationTheme() 之后也会调用。
 * \endif
 */
void HomePage::refreshTheme()
{
    const QString tagline = tr("Office-style ribbon UI for Qt");
    if (mHeroTitle) {
        mHeroTitle->setFont(AppTheme::displayFont());
    }
    if (mHeroSubtitle) {
        mHeroSubtitle->setFont(AppTheme::captionFont());
        mHeroSubtitle->setText(tagline);
    }
    if (mDocumentLabel) {
        mDocumentLabel->setFont(AppTheme::captionFont());
        mDocumentLabel->setText(mDocumentName.isEmpty()
                                    ? tr("No document open - start with New document")
                                    : tr("Current document: %1").arg(mDocumentName));
    }

    const QString consoleHint = QStringLiteral("Qt %1 - theme %2 - %3")
                                    .arg(QStringLiteral(QT_VERSION_STR))
                                    .arg(static_cast< int >(AppTheme::ribbonTheme()))
                                    .arg(AppTheme::modeName());
    const QList< QLabel* > labels = findChildren< QLabel* >();
    for (QLabel* label : labels) {
        if (!label) {
            continue;
        }
        const QString name = label->objectName();
        if (name == QLatin1String("homeSectionLabel")) {
            label->setFont(AppTheme::sectionFont());
        } else if (name == QLatin1String("homeVersionPill")) {
            label->setFont(AppTheme::monoFont());
        } else if (name == QLatin1String("homeConsoleHint")) {
            label->setFont(AppTheme::monoFont());
            label->setText(consoleHint);
        } else if (name == QLatin1String("homeConsoleEmpty")) {
            label->setFont(AppTheme::monoFont());
        } else if (name == QLatin1String("homeFooterHint")) {
            label->setFont(AppTheme::captionFont());
        }
    }

    const QList< HomeCard* > cards = findChildren< HomeCard* >();
    for (HomeCard* card : cards) {
        if (card) {
            card->refreshFonts();
            card->update();
        }
    }
    update();
}

/**
 * \if ENGLISH
 * @brief Repaint the page when the palette or the style changes
 * @details Qt sends these events to every widget when the application palette or stylesheet is
 *          replaced, which is exactly what AppTheme::applyToApplication() does on a theme switch.
 * @param event Change event
 * \endif
 *
 * \if CHINESE
 * @brief 调色板或样式变化时重绘页面
 * @details 应用调色板或样式表被替换时 Qt 会向每个控件发送这些事件，而 AppTheme::applyToApplication()
 *          在主题切换时正是这么做的。
 * @param event 变更事件
 * \endif
 */
void HomePage::changeEvent(QEvent* event)
{
    switch (event->type()) {
    case QEvent::PaletteChange:
    case QEvent::StyleChange:
    case QEvent::FontChange:
        refreshTheme();
        break;
    default:
        break;
    }
    QWidget::changeEvent(event);
}

/**
 * \if ENGLISH
 * @brief Assemble the whole page
 * @details Vertical rhythm of the spec: 28 / 20 page margins, 16 / 12 / 8 spacing between the hero,
 *          the quick action row, the section labels, the feature grid and the console card.
 * \endif
 *
 * \if CHINESE
 * @brief 组装整个页面
 * @details 规范的纵向节奏：页面外边距 28 / 20，Hero、快捷操作行、小节标签、功能网格与日志卡片之间
 *          采用 16 / 12 / 8 的间距。
 * \endif
 */
void HomePage::buildUi()
{
    // The page keeps the content in a centred scrollable column so a wide window does not stretch
    // the cards into letterboxes and a short window can still reach the log card: on a 1400px
    // workspace the column stays at 1240px, the extra width becomes symmetric margin, and the
    // vertical scroll bar only appears when the window is too short for the content.
    QVBoxLayout* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    QScrollArea* scroll = new QScrollArea(this);
    scroll->setObjectName(QStringLiteral("homeScroll"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->viewport()->setAutoFillBackground(false);
    outer->addWidget(scroll);

    QWidget* content = new QWidget(scroll);
    content->setObjectName(QStringLiteral("homeContent"));
    content->setAutoFillBackground(false);

    QHBoxLayout* page = new QHBoxLayout(content);
    page->setContentsMargins(16, 14, 16, 12);
    page->setSpacing(0);
    page->addStretch(1);

    QWidget* column = new QWidget(content);
    column->setObjectName(QStringLiteral("homeColumn"));
    column->setMaximumWidth(1240);
    column->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    QVBoxLayout* root = new QVBoxLayout(column);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(8);
    page->addWidget(column, 0);

    page->addStretch(1);
    scroll->setWidget(content);

    root->addWidget(createHeroCard());

    root->addWidget(HomePagePrivate::makeSectionLabel(tr("Quick actions"), column));
    root->addWidget(createQuickActions());

    root->addWidget(HomePagePrivate::makeSectionLabel(tr("Explore the library"), column));
    root->addWidget(createFeatureGrid());

    // The log card is the only stretching item: it absorbs the leftover height of a tall window and
    // compresses last, which is what keeps the page scroll free from 1366x768 up.
    root->addWidget(createConsoleCard(), 1);
}

/**
 * \if ENGLISH
 * @brief Build the hero card
 * @details App logo, product name with the library version in a monospace pill, the tagline, the
 *          document state line, and the two headline commands on the right: the accent primary
 *          "Customize ribbon" and the secondary "Open backstage". The accent is spent only on the
 *          primary command, per the "one accent" principle.
 * @return The configured hero card
 * \endif
 *
 * \if CHINESE
 * @brief 构建 Hero 卡片
 * @details 应用图标、产品名与等宽版本胶囊、标语、文档状态行，右侧是两条主命令：强调色的主按钮
 *          "Customize ribbon" 与次级按钮 "Open backstage"。按"只有一个强调色"的原则，强调色只用在
 *          主命令上。
 * @return 配置好的 Hero 卡片
 * \endif
 */
QWidget* HomePage::createHeroCard()
{
    SurfaceCard* hero = new SurfaceCard(SurfaceCard::Hero, this);
    hero->setObjectName(QStringLiteral("homeHeroCard"));
    hero->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    QHBoxLayout* heroLayout = new QHBoxLayout(hero);
    heroLayout->setContentsMargins(22, 16, 22, 16);
    heroLayout->setSpacing(16);

    const qreal devicePixelRatio = devicePixelRatioF();

    QLabel* logo = new QLabel(hero);
    logo->setObjectName(QStringLiteral("homeHeroLogo"));
    const int logoSide = AppTheme::dp(52);
    const QPixmap logoPixmap = AppIcons::pixmap(QStringLiteral("app-logo"), logoSide, devicePixelRatio);
    if (logoPixmap.isNull()) {
        // The app logo is part of the regenerated icon set; drop the slot instead of leaving a hole.
        logo->hide();
    } else {
        logo->setPixmap(logoPixmap);
        logo->setFixedSize(logoPixmap.size() / devicePixelRatio);
        logo->setAlignment(Qt::AlignCenter);
        heroLayout->addWidget(logo, 0, Qt::AlignTop);
    }

    QVBoxLayout* textColumn = new QVBoxLayout();
    textColumn->setSpacing(3);
    textColumn->setContentsMargins(0, 0, 0, 0);

    QHBoxLayout* titleRow = new QHBoxLayout();
    titleRow->setSpacing(10);
    titleRow->setContentsMargins(0, 0, 0, 0);
    mHeroTitle = new QLabel(tr("SARibbon"), hero);
    mHeroTitle->setObjectName(QStringLiteral("homeHeroTitle"));
    mHeroTitle->setFont(AppTheme::displayFont());
    titleRow->addWidget(mHeroTitle, 0, Qt::AlignVCenter);

    QLabel* versionPill = new QLabel(tr("v%1").arg(SARibbonBar::versionString()), hero);
    versionPill->setObjectName(QStringLiteral("homeVersionPill"));
    versionPill->setFont(AppTheme::monoFont());
    versionPill->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    titleRow->addWidget(versionPill, 0, Qt::AlignVCenter);
    titleRow->addStretch(1);
    textColumn->addLayout(titleRow);

    mHeroSubtitle = new QLabel(tr("Office-style ribbon UI for Qt"), hero);
    mHeroSubtitle->setObjectName(QStringLiteral("homeHeroSubtitle"));
    mHeroSubtitle->setFont(AppTheme::captionFont());
    textColumn->addWidget(mHeroSubtitle);

    mDocumentLabel = new QLabel(tr("No document open - start with New document"), hero);
    mDocumentLabel->setObjectName(QStringLiteral("homeHeroDocument"));
    mDocumentLabel->setFont(AppTheme::captionFont());
    textColumn->addWidget(mDocumentLabel);

    heroLayout->addLayout(textColumn, 1);

    QVBoxLayout* actions = new QVBoxLayout();
    actions->setSpacing(6);
    actions->setContentsMargins(0, 0, 0, 0);

    QPushButton* primary = new QPushButton(tr("Customize ribbon"), hero);
    primary->setObjectName(QStringLiteral("homePrimaryButton"));
    primary->setCursor(Qt::PointingHandCursor);
    primary->setMinimumWidth(176);
    primary->setMinimumHeight(32);
    QFont actionFont = AppTheme::captionFont();
    actionFont.setWeight(QFont::DemiBold);
    primary->setFont(actionFont);
    connect(primary, &QPushButton::clicked, this, [this]() { Q_EMIT commandTriggered(QStringLiteral("customize")); });
    actions->addWidget(primary);

    QPushButton* secondary = new QPushButton(tr("Open backstage"), hero);
    secondary->setObjectName(QStringLiteral("homeSecondaryButton"));
    secondary->setCursor(Qt::PointingHandCursor);
    secondary->setMinimumWidth(176);
    secondary->setMinimumHeight(32);
    secondary->setFont(actionFont);
    connect(secondary, &QPushButton::clicked, this, [this]() { Q_EMIT commandTriggered(QStringLiteral("backstage")); });
    actions->addWidget(secondary);

    heroLayout->addLayout(actions, 0);
    return hero;
}

/**
 * \if ENGLISH
 * @brief Build the quick action row
 * @details Four command cards covering the first thing a user does: start a document, flip the
 *          appearance, change the ribbon layout, or open a second MDI window. Each card emits its
 *          command id and lets MainWindow run the real action.
 * @return The row container
 * \endif
 *
 * \if CHINESE
 * @brief 构建快捷操作行
 * @details 四张命令卡片，覆盖用户最先要做的事：新建文档、切换外观、改变 ribbon 布局、打开第二个 MDI
 *          窗口。每张卡片发出自己的命令 id，由 MainWindow 执行真正的动作。
 * @return 该行的容器
 * \endif
 */
QWidget* HomePage::createQuickActions()
{
    struct Entry
    {
        const char* command;
        const char* icon;
        const char* title;
        const char* caption;
    };
    const Entry entries[] = {
        { "new", "file-new", QT_TR_NOOP("New document"), QT_TR_NOOP("Start from a blank page") },
        { "toggle-mode", "theme-dark", QT_TR_NOOP("Toggle theme"), QT_TR_NOOP("Flip light and dark chrome") },
        { "layout", "ribbon-loose-3row", QT_TR_NOOP("Layout style"), QT_TR_NOOP("Loose or compact layouts") },
        { "mdi", "window-cascade", QT_TR_NOOP("MDI workspace"), QT_TR_NOOP("A second document window") },
    };

    QWidget* row = new QWidget(this);
    row->setObjectName(QStringLiteral("homeQuickActions"));
    QHBoxLayout* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);

    for (const Entry& entry : entries) {
        HomeCard* card = new HomeCard(QString::fromLatin1(entry.command), HomeCard::Quick, row);
        card->setIconName(QString::fromLatin1(entry.icon));
        card->setTitle(tr(entry.title));
        card->setCaption(tr(entry.caption));
        connect(card, &QAbstractButton::clicked, this, [this, card]() { Q_EMIT commandTriggered(card->command()); });
        layout->addWidget(card, 1);
    }
    return row;
}

/**
 * \if ENGLISH
 * @brief Build the feature grid
 * @details Six entries, three per row, each jumping to the ribbon tab that demonstrates the
 *          capability. The command ids are the documented "tab:N" ids, so the page never has to
 *          know which category index a feature lives in.
 * @return The grid container
 * \endif
 *
 * \if CHINESE
 * @brief 构建功能网格
 * @details 六个入口，每行三个，各自跳转到演示该能力的 ribbon 标签页。命令 id 使用约定的 "tab:N"，
 *          因此页面不需要知道某个能力位于哪个分类索引。
 * @return 网格容器
 * \endif
 */
QWidget* HomePage::createFeatureGrid()
{
    struct Entry
    {
        const char* command;
        const char* icon;
        const char* title;
        const char* caption;
    };
    const Entry entries[] = {
        { "tab:0", "ribbon-loose-3row", QT_TR_NOOP("Ribbon styles"), QT_TR_NOOP("Six layouts, loose and compact") },
        { "tab:1", "palette", QT_TR_NOOP("30 themes"), QT_TR_NOOP("Built-in palettes and QSS templates") },
        { "tab:2", "gallery", QT_TR_NOOP("Gallery and menus"), QT_TR_NOOP("Item galleries, menus and popups") },
        { "tab:3", "widget-combo", QT_TR_NOOP("Widgets"), QT_TR_NOOP("Combo boxes, grids and color pickers") },
        { "tab:4", "context-banner", QT_TR_NOOP("Contextual tabs"), QT_TR_NOOP("Show and hide context categories") },
        { "tab:5", "window-cascade", QT_TR_NOOP("MDI workspace"), QT_TR_NOOP("Cascade, tile and tabbed documents") },
    };

    QWidget* gridHost = new QWidget(this);
    gridHost->setObjectName(QStringLiteral("homeFeatureGrid"));
    QGridLayout* grid = new QGridLayout(gridHost);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(12);

    const int columns = 3;
    for (int i = 0; i < int(sizeof(entries) / sizeof(entries[0])); ++i) {
        const Entry& entry = entries[i];
        HomeCard* card     = new HomeCard(QString::fromLatin1(entry.command), HomeCard::Feature, gridHost);
        card->setIconName(QString::fromLatin1(entry.icon));
        card->setTitle(tr(entry.title));
        card->setCaption(tr(entry.caption));
        connect(card, &QAbstractButton::clicked, this, [this, card]() { Q_EMIT commandTriggered(card->command()); });
        grid->addWidget(card, i / columns, i % columns);
    }
    for (int column = 0; column < columns; ++column) {
        grid->setColumnStretch(column, 1);
    }
    return gridHost;
}

/**
 * \if ENGLISH
 * @brief Build the log card
 * @details The demo log belongs to MainWindow; the card provides the frame, the section label and a
 *          monospace readout of the environment (Qt version, theme index, appearance), which is the
 *          kind of technical detail this demo is about. MainWindow swaps the placeholder for the
 *          real console with setConsoleWidget().
 * @return The log card
 * \endif
 *
 * \if CHINESE
 * @brief 构建日志卡片
 * @details 演示日志属于 MainWindow；卡片只提供外框、小节标签和环境读数（Qt 版本、主题索引、外观），
 *          这类技术细节正是本示例要展示的内容。MainWindow 通过 setConsoleWidget() 把占位提示换成
 *          真正的控制台。
 * @return 日志卡片
 * \endif
 */
QWidget* HomePage::createConsoleCard()
{
    SurfaceCard* card = new SurfaceCard(SurfaceCard::Console, this);
    card->setObjectName(QStringLiteral("homeConsoleCard"));
    card->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    // Compresses last: the log is the one panel whose content is allowed to get short.
    card->setMinimumHeight(112);

    QVBoxLayout* layout = new QVBoxLayout(card);
    layout->setContentsMargins(14, 10, 14, 8);
    layout->setSpacing(6);

    QHBoxLayout* header = new QHBoxLayout();
    header->setContentsMargins(0, 0, 0, 0);
    header->setSpacing(12);
    header->addWidget(HomePagePrivate::makeSectionLabel(tr("Demo log"), card));
    header->addStretch(1);
    QLabel* hint = new QLabel(card);
    hint->setObjectName(QStringLiteral("homeConsoleHint"));
    hint->setFont(AppTheme::monoFont());
    hint->setText(QStringLiteral("Qt %1 - theme %2 - %3")
                      .arg(QStringLiteral(QT_VERSION_STR))
                      .arg(static_cast< int >(AppTheme::ribbonTheme()))
                      .arg(AppTheme::modeName()));
    header->addWidget(hint, 0, Qt::AlignVCenter);
    layout->addLayout(header);

    mConsoleHost = new QWidget(card);
    mConsoleHost->setObjectName(QStringLiteral("homeConsoleHost"));
    mConsoleHost->setAttribute(Qt::WA_StyledBackground, true);
    mConsoleHost->setMinimumHeight(46);
    mConsoleHost->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    mConsoleLayout = new QVBoxLayout(mConsoleHost);
    mConsoleLayout->setContentsMargins(0, 0, 0, 0);
    mConsoleLayout->setSpacing(0);
    mConsoleLayout->addWidget(HomePagePrivate::makeConsolePlaceholder(mConsoleHost));
    layout->addWidget(mConsoleHost, 1);
    // Breathing room above the footer divider, so the log view never touches the rule.
    layout->addSpacing(2);

    // Keyboard hint as the footer row of the card: it belongs to the log panel, not to the page
    // background, where it read like a stray status bar line.
    QFrame* divider = new QFrame(card);
    divider->setObjectName(QStringLiteral("homeConsoleDivider"));
    divider->setFrameShape(QFrame::HLine);
    divider->setFrameShadow(QFrame::Plain);
    divider->setFixedHeight(1);
    layout->addWidget(divider);

    QLabel* footer = new QLabel(tr("Tab moves between cards, Enter runs the focused card."), card);
    footer->setObjectName(QStringLiteral("homeFooterHint"));
    footer->setFont(AppTheme::captionFont());
    layout->addWidget(footer);
    return card;
}

#include "HomePage.moc"
