import QtQuick
import QtQuick.Controls

// Every shortcut, on one card. Press ? (or click anywhere) to close it.
Rectangle {
    id: hints

    property color accent: "#FFD60A"
    signal closed()

    readonly property var rows: [
        { key: "P · H · T · E", action: qsTr("Pen, highlighter, text, eraser") },
        { key: "1 – 6", action: qsTr("Color for the active tool") },
        { key: "[ · ]", action: qsTr("Stroke and text size") },
        { key: "Ctrl+Z · Ctrl+Shift+Z", action: qsTr("Undo and redo") },
        { key: "Ctrl+O", action: qsTr("Open a PDF") },
        { key: "Ctrl+S", action: qsTr("Save a copy") },
        { key: "Ctrl+Shift+S", action: qsTr("Save a copy somewhere else") },
        { key: "+ · − · Ctrl+0", action: qsTr("Zoom in, zoom out, fit the width") },
        { key: "← · → · Space", action: qsTr("Previous page, next page") },
        { key: "B", action: qsTr("Show and hide the tool bars") },
        { key: "?", action: qsTr("Show and hide this card") },
        { key: "Q", action: qsTr("Quit") }
    ]

    color: "#d0000000"

    MouseArea { anchors.fill: parent; onClicked: hints.closed() }
    Keys.onEscapePressed: hints.closed()
    onVisibleChanged: if (visible) forceActiveFocus()

    Rectangle {
        anchors.centerIn: parent
        width: Math.min(hints.width - 80, 660)
        height: column.implicitHeight + 56
        radius: theme.radius
        color: "#1c1c1e"
        border.color: "#2c2c2f"

        Column {
            id: column
            anchors.centerIn: parent
            width: parent.width - 56
            spacing: 12

            Label {
                text: qsTr("Keyboard shortcuts")
                color: "white"
                font.pixelSize: 16
                font.weight: Font.DemiBold
                bottomPadding: 4
            }

            Repeater {
                model: hints.rows
                delegate: Row {
                    required property var modelData
                    spacing: 24

                    Label {
                        width: 220
                        text: modelData.key
                        color: hints.accent
                        font.pixelSize: 13
                        font.family: "monospace"
                        horizontalAlignment: Text.AlignRight
                    }
                    Label {
                        text: modelData.action
                        color: "#d6d6da"
                        font.pixelSize: 13
                    }
                }
            }
        }
    }
}
