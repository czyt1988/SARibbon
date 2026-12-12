#ifndef HOMEPAGE_H
#define HOMEPAGE_H

#include <QWidget>

class QLabel;
class QVBoxLayout;
class QHBoxLayout;

/**
 * \if ENGLISH
 * @brief Start page of the demo workspace
 * @details The landing surface of MainWindowExample: a hero card with the product identity and the
 *          two headline commands, a row of quick-action cards (new document, theme, layout style,
 *          MDI workspace), a feature grid that jumps to the ribbon tab demonstrating each library
 *          capability, and the demo log console docked at the bottom.
 *
 *          The page is presentation only: every card emits commandTriggered() with a stable id and
 *          MainWindow decides what happens, so the page never needs to know about the ribbon.
 *          It paints with AppTheme tokens and repaints on palette/style changes, which makes it
 *          follow all 30 built-in themes.
 * @note Command ids: "new", "open", "backstage", "customize", "theme-light", "theme-dark",
 *       "toggle-mode", "layout", "mdi", "tab:0".."tab:6", "help".
 * @see AppTheme
 * \endif
 *
 * \if CHINESE
 * @brief 示例工作区的起始页
 * @details MainWindowExample 的落地页：产品标识与两个主命令的 Hero 卡片、一排快捷操作卡片
 *          （新建文档、主题、布局样式、MDI 工作区）、跳转到各 ribbon 标签页的功能网格，以及
 *          停靠在底部的演示日志控制台。
 *
 *          本页只负责呈现：每张卡片以稳定的 id 发出 commandTriggered()，由 MainWindow 决定
 *          具体行为，因此页面本身不需要了解 ribbon。它使用 AppTheme 令牌绘制，并在调色板/样式
 *          变化时重绘，因此能跟随全部 30 个内置主题。
 * @note 命令 id："new"、"open"、"backstage"、"customize"、"theme-light"、"theme-dark"、
 *       "toggle-mode"、"layout"、"mdi"、"tab:0".."tab:6"、"help"。
 * @see AppTheme
 * \endif
 */
class HomePage : public QWidget
{
    Q_OBJECT
public:
    // Constructor
    explicit HomePage(QWidget* parent = nullptr);

    // Show the document name in the hero subtitle
    void setDocumentName(const QString& name);

    // Hand the demo log console to the page so it can be embedded at the bottom
    void setConsoleWidget(QWidget* console);

    // Re-read AppTheme tokens and repaint
    void refreshTheme();

Q_SIGNALS:
    // Emitted when a card or button is activated, with one of the documented command ids
    void commandTriggered(const QString& command);

protected:
    // Repaint when the palette or the style changes
    void changeEvent(QEvent* event) override;

private:
    void buildUi();
    QWidget* createHeroCard();
    QWidget* createQuickActions();
    QWidget* createFeatureGrid();
    QWidget* createConsoleCard();

    QString mDocumentName;
    QLabel* mDocumentLabel { nullptr };
    QLabel* mHeroTitle { nullptr };
    QLabel* mHeroSubtitle { nullptr };
    QWidget* mConsoleHost { nullptr };
    QVBoxLayout* mConsoleLayout { nullptr };
};

#endif  // HOMEPAGE_H
