#include "SARibbonKeyTipOverlay_p.h"
#include <SARibbonCore/SARibbonThemeData.h>
#include <QPainter>
#include <QPaintEvent>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>

SARibbonKeyTipOverlay::SARibbonKeyTipOverlay(QWidget* parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("SARibbonKeyTipOverlay"));
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAttribute(Qt::WA_NoSystemBackground);
    setFocusPolicy(Qt::NoFocus);
    setAutoFillBackground(false);
}

SARibbonKeyTipOverlay::~SARibbonKeyTipOverlay()
{
}

void SARibbonKeyTipOverlay::setEntries(const QVector< Entry >& entries)
{
    mEntries = entries;
    QVariantList model;
    model.reserve(mEntries.size());
    for (const Entry& entry : mEntries) {
        QVariantMap row;
        row.insert(QStringLiteral("id"), entry.id);
        row.insert(QStringLiteral("x"), entry.rect.x());
        row.insert(QStringLiteral("y"), entry.rect.y());
        row.insert(QStringLiteral("w"), entry.rect.width());
        row.insert(QStringLiteral("h"), entry.rect.height());
        row.insert(QStringLiteral("text"), entry.text);
        row.insert(QStringLiteral("enabled"), entry.enabled);
        model.append(row);
    }
    setProperty("keyTipModel", model);
    update();
}

const QVector< SARibbonKeyTipOverlay::Entry >& SARibbonKeyTipOverlay::entries() const
{
    return mEntries;
}

QColor SARibbonKeyTipOverlay::accentColor() const
{
    const SARibbon::Core::SARibbonThemePalette themePalette = SARibbon::Core::SARibbonThemeData::instance()->palette();
    QColor accent                                           = themePalette.color(QStringLiteral("accent"));
    if (!accent.isValid()) {
        accent = palette().color(QPalette::Highlight);
    }
    if (!accent.isValid()) {
        accent = palette().color(QPalette::Active, QPalette::Highlight);
    }
    if (!accent.isValid()) {
        accent = QColor(Qt::darkBlue);
    }
    return accent;
}

QColor SARibbonKeyTipOverlay::contrastColor() const
{
    const SARibbon::Core::SARibbonThemePalette themePalette = SARibbon::Core::SARibbonThemeData::instance()->palette();
    QColor contrast                                         = themePalette.color(QStringLiteral("accent-text"));
    if (!contrast.isValid()) {
        contrast = palette().color(QPalette::HighlightedText);
    }
    if (!contrast.isValid()) {
        contrast = palette().color(QPalette::Active, QPalette::HighlightedText);
    }
    if (!contrast.isValid()) {
        contrast = QColor(Qt::white);
    }
    return contrast;
}

void SARibbonKeyTipOverlay::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
    if (mEntries.isEmpty()) {
        return;
    }
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const QColor accent   = accentColor();
    const QColor contrast = contrastColor();
    for (const Entry& entry : mEntries) {
        painter.save();
        painter.setOpacity(entry.enabled ? 1.0 : 0.42);
        painter.setPen(Qt::NoPen);
        painter.setBrush(accent);
        painter.drawRoundedRect(entry.rect, 3.0, 3.0);
        painter.setPen(contrast);
        painter.drawText(entry.rect, Qt::AlignCenter, entry.text);
        painter.restore();
    }
}
