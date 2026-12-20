import QtQuick 2.12
import SARibbon 3.0

// Pure rendering leaf for Key Tips: the host computes every badge rectangle
// in window/scene coordinates and publishes a plain list of {id,x,y,w,h,text,enabled}.
// No MouseArea, Keys, focus or input handling: the overlay is visual-only and
// never competes with focus navigation or the ribbon's own event filters.
Item {
    id: root
    objectName: "SARibbonKeyTipOverlay"
    property var entries: []
    x: 0
    y: 0
    width: parent ? parent.width : 0
    height: parent ? parent.height : 0
    z: 10000
    enabled: false
    activeFocusOnTab: false
    visible: entries.length > 0

    readonly property color badgeBackground: {
        var brand = RibbonTheme.tokenColor("brand")
        if (brand && brand.a > 0)
            return brand
        return RibbonTheme.accent
    }
    readonly property color badgeForeground: {
        var brandText = RibbonTheme.tokenColor("brand-text")
        if (brandText && brandText.a > 0)
            return brandText
        return RibbonTheme.tokenColor("accent-text")
    }

    Repeater {
        model: root.entries
        Rectangle {
            x: modelData.x
            y: modelData.y
            width: modelData.w
            height: modelData.h
            radius: 3
            color: root.badgeBackground
            opacity: modelData.enabled === false ? 0.42 : 1.0

            Text {
                anchors.fill: parent
                text: modelData.text
                color: root.badgeForeground
                font: RibbonMetrics.font
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideNone
            }
        }
    }
}
