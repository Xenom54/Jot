import QtQuick
import QtQuick.Controls
import QtQuick.Shapes

// A bar button: optional stroked icon, a label, and the key that does the
// same thing, so the shortcuts teach themselves. (Follows Omacut, MIT,
// David Heinemeier Hansson.)
Rectangle {
    id: button

    property string text: ""
    property string icon: ""        // SVG path data on a 24×24 grid
    property string key: ""
    property string toolTipText: ""
    property bool primary: false
    property bool active: false
    property color accent: "#FFD60A"
    property color accentForeground: "black"
    signal clicked()

    readonly property bool iconOnly: text === "" && key === ""
    implicitWidth: iconOnly ? 36 : row.implicitWidth + 28
    implicitHeight: iconOnly ? 36 : 34
    radius: theme.radius
    color: primary ? accent : (clickArea.containsMouse && enabled ? "#3a3a3d" : "#2c2c2f")
    border.color: active ? accent : "transparent"
    border.width: active ? 2 : 0
    opacity: enabled ? 1 : 0.4

    // A plain MouseArea: the grab is deterministic, so a click lands on the
    // button even above an accepting MouseArea (the dialog's click-blocker) —
    // passive pointer handlers let that MouseArea cancel the tap.
    MouseArea {
        id: clickArea
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        enabled: button.enabled
    }

    ToolTip.visible: toolTipText !== "" && clickArea.containsMouse
    ToolTip.text: toolTipText
    ToolTip.delay: 600

    Row {
        id: row
        anchors.centerIn: parent
        spacing: 8

        Shape {
            visible: button.icon !== ""
            width: 16
            height: 16
            anchors.verticalCenter: parent.verticalCenter
            preferredRendererType: Shape.CurveRenderer
            ShapePath {
                scale: Qt.size(16 / 24, 16 / 24)
                strokeColor: button.primary ? button.accentForeground : "white"
                strokeWidth: 2
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                joinStyle: ShapePath.RoundJoin
                PathSvg { path: button.icon }
            }
        }

        Label {
            anchors.verticalCenter: parent.verticalCenter
            visible: button.text !== ""
            text: button.text
            color: button.primary ? button.accentForeground : "white"
            font.pixelSize: 13
            font.weight: button.primary ? Font.DemiBold : Font.Normal
        }

        Label {
            visible: button.key !== ""
            anchors.verticalCenter: parent.verticalCenter
            text: button.key
            color: button.primary ? Qt.rgba(0, 0, 0, 0.45) : "#7a7a80"
            font.pixelSize: 11
            font.family: "monospace"
        }
    }
}
