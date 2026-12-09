#ifndef RIBBONWIDGET_H
#define RIBBONWIDGET_H

#include "SARibbonWidget.h"
#include <QList>

class QAction;
class SARibbonBar;
class SARibbonCategory;
class SARibbonGallery;
class SARibbonPanel;

class RibbonWidget : public SARibbonWidget
{
    Q_OBJECT

public:
    // One demonstration ribbon layout per preset
    enum class RibbonPreset
    {
        TextEditor,
        ImageEditor,
        DataAnalysis
    };
    Q_ENUM(RibbonPreset)

    // Default constructor keeps the historical TextEditor ribbon
    RibbonWidget(QWidget* parent = nullptr);
    // Build the ribbon described by preset
    explicit RibbonWidget(RibbonPreset preset, QWidget* parent = nullptr);
    ~RibbonWidget();

    // Get the preset this widget was built from
    RibbonPreset preset() const;
    // Preset name used as the feedback log prefix
    QString presetName() const;

private:
    void setupRibbonBar(SARibbonBar* bar);
    void buildRibbon(SARibbonBar* bar);
    void buildTextEditor(SARibbonBar* bar);
    void buildImageEditor(SARibbonBar* bar);
    void buildDataAnalysis(SARibbonBar* bar);

    SARibbonCategory* createCategory(SARibbonBar* bar, const QString& title, const QString& objectName);
    SARibbonPanel* createPanel(SARibbonCategory* category, const QString& title, const QString& objectName);
    SARibbonGallery* createGallery(SARibbonPanel* panel,
                                   const QString& objectName,
                                   const QString& groupTitle,
                                   const QList< QAction* >& actions);
    QAction* createAction(const QString& text,
                          const QString& iconPath,
                          const QString& objectName,
                          bool checkable = false);

    QString qualifiedName(const QString& localName) const;
    void appendLog(const QString& message);

private:
    RibbonPreset m_preset;
};

#endif  // RIBBONWIDGET_H
