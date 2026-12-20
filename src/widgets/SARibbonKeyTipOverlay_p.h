#ifndef SARIBBONKEYTIPOVERLAY_P_H
#define SARIBBONKEYTIPOVERLAY_P_H
#include <QColor>
#include <QRectF>
#include <QString>
#include <QVector>
#include <QWidget>

/**
 * \if ENGLISH
 * @brief Private window-level painting overlay for widgets Key Tips
 * @details A plain child widget of the top-level window. It paints all badges
 * in one pass, is transparent to mouse input and never takes focus.
 * \endif
 *
 * \if CHINESE
 * @brief Widgets Key Tips 的私有窗口级绘制覆盖层
 * @details 作为顶层窗口的普通子控件，一次绘制全部徽标，鼠标穿透且从不获取焦点。
 * \endif
 */
class SARibbonKeyTipOverlay : public QWidget
{
public:
    struct Entry
    {
        QString id;
        QRectF rect;
        QString text;
        bool enabled { true };
    };

    explicit SARibbonKeyTipOverlay(QWidget* parent = nullptr);
    ~SARibbonKeyTipOverlay() override;

    void setEntries(const QVector< Entry >& entries);
    const QVector< Entry >& entries() const;

    QColor accentColor() const;
    QColor contrastColor() const;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QVector< Entry > mEntries;
};

#endif  // SARIBBONKEYTIPOVERLAY_P_H
