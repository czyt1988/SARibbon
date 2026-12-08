import QtQuick 2.12
import SARibbon 3.0

// RibbonTab default visual leaf.
//
// The indicator style follows the theme family (RibbonTheme.tabIndicator):
//   - Modern:  accent underline under the selected tab,
//   - Tonal:   short centered pill,
//   - Engineering / legacy / Classic: no C++ indicator; the selected tab is a
//     filled surface (RibbonTheme.tabBg) because their QSS does the same.
// Click handling stays in the C++ host (SARibbonQml::RibbonTab::mousePressEvent);
// the HoverHandler here only drives the indicator and never touches mouse events.
Rectangle {
    id: root

    property QtObject cppHost: null
    onCppHostChanged: if (cppHost) cppHost.qmlLeaf = root

    readonly property string label: cppHost ? cppHost.text : ""
    readonly property bool current: cppHost ? cppHost.current : false
    readonly property int indicator: RibbonTheme.tabIndicator
    readonly property color selectedFill: RibbonTheme.tabBg
    readonly property bool hasSelectedFill: current && selectedFill.a > 0
    // Modern (underline) and Tonal (pill) keep the accent-colored label; the
    // QSS-filled families (Engineering / legacy / Classic) supply tab-text.
    readonly property color selectedTextColor: indicator === Ribbon.IndicatorNone
                                                ? RibbonTheme.tabText
                                                : RibbonTheme.tabAccent

    anchors.fill: parent
    color: "transparent"

    // Filled selected tab: Engineering and the legacy families join the tab to
    // the content surface; Modern/Tonal leave this transparent. No inset: the
    // fill must reach the bottom edge, otherwise a 1px header-colored seam shows
    // between the tab and the content (the same seam the widgets template
    // removed).
    Rectangle {
        anchors.fill: parent
        color: root.selectedFill
        visible: root.hasSelectedFill
    }

    // widgets parity: context tabs keep the SAME text/indicator colors as
    // normal tabs (QSS SARibbonTabBar::tab uses text-color/tab-accent for
    // every tab). Painting the text in the context color would drop it
    // invisibly onto the same-colored band behind the tab row; the context
    // identity is carried by the band itself, which shows through the
    // transparent tab background.
    Text {
        // keep the optical center of the text above the indicator
        anchors.centerIn: parent
        anchors.verticalCenterOffset: -2
        text: root.label
        color: root.current ? root.selectedTextColor : RibbonTheme.titleText
    }

    // Modern underline.
    Rectangle {
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        height: 3
        // Hover uses the same accent underline as the selected tab instead of
        // tabAccentHover: the hover token is brand-derived and, on a brand-colored
        // header (Modern Blue), it vanished into the header color.
        color: RibbonTheme.tabAccent
        visible: root.indicator === Ribbon.IndicatorUnderline && (root.current || tabHover.hovered)
    }

    // Tonal pill: a short rounded indicator hugging the bottom edge. The tab is
    // only as tall as the tab bar, so a larger bottom margin pushed the pill
    // through the caption and it read as a strikethrough; keep it at the very
    // bottom like the widgets SARibbonTabBar::paintEvent Pill branch.
    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 1
        width: Math.max(20, Math.min(parent.width * 0.5, 48))
        height: 3
        radius: 1.5
        color: RibbonTheme.tabAccent
        visible: root.indicator === Ribbon.IndicatorPill && (root.current || tabHover.hovered)
    }

    HoverHandler {
        id: tabHover
    }
}
