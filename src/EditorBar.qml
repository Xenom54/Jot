import QtQuick
import QtQuick.Controls

import "icons.js" as Icons

// The floating editing toolbar: tools, colors, sizes, history, and save.
Rectangle {
    id: bar

    property var paletteColors: []
    property color accent: "#FFD60A"
    signal openRequested()
    signal saveRequested()

    readonly property int penTool: 0
    readonly property int highlightTool: 1
    readonly property int textTool: 2
    readonly property int eraserTool: 3

    function toolColor() {
        if (backend.tool === textTool)
            return backend.textColor;
        if (backend.tool === highlightTool)
            return backend.highlightColor;
        return backend.penColor;
    }

    function setToolColor(color) {
        if (backend.tool === textTool)
            backend.textColor = color;
        else if (backend.tool === highlightTool)
            backend.highlightColor = color;
        else
            backend.penColor = color;
    }

    // Three sizes per tool; pen and highlighter widths are in points, text's
    // are font sizes, the eraser's is its diameter.
    function toolWidths() {
        if (backend.tool === highlightTool)
            return [10, 16, 24];
        if (backend.tool === textTool)
            return [11, 16, 24];
        if (backend.tool === eraserTool)
            return [8, 14, 24];
        return [2, 3.5, 6];
    }

    function toolWidth() {
        if (backend.tool === highlightTool)
            return backend.highlightWidth;
        if (backend.tool === textTool)
            return backend.textSize;
        if (backend.tool === eraserTool)
            return backend.eraserWidth;
        return backend.penWidth;
    }

    function setToolWidth(width) {
        if (backend.tool === highlightTool)
            backend.highlightWidth = width;
        else if (backend.tool === textTool)
            backend.textSize = width;
        else if (backend.tool === eraserTool)
            backend.eraserWidth = width;
        else
            backend.penWidth = width;
    }

    function activeWidthIndex() {
        const widths = toolWidths();
        let best = 0;
        for (let i = 1; i < widths.length; ++i)
            if (Math.abs(widths[i] - toolWidth()) < Math.abs(widths[best] - toolWidth()))
                best = i;
        return best;
    }

    function sizeStep(delta) {
        const widths = toolWidths();
        const index = Math.max(0, Math.min(widths.length - 1, activeWidthIndex() + delta));
        setToolWidth(widths[index]);
    }

    // The Row is centered inside the bar, so the bar's width comes from the
    // Row — without this the bar is zero pixels wide and, while its children
    // still paint, no mouse event can ever reach them.
    implicitWidth: row.implicitWidth + 20
    implicitHeight: 52
    radius: theme.radius
    color: "#1c1c1e"
    border.color: "#2c2c2f"

    Row {
        id: row
        anchors.centerIn: parent
        spacing: 6

        BarButton {
            id: openButton
            objectName: "openButton"
            icon: Icons.open
            toolTipText: qsTr("Open a PDF") + " (Ctrl+O)"
        }

        Rectangle { width: 1; height: 26; color: "#333338" }

        Repeater {
            model: [
                { icon: Icons.pen, tip: qsTr("Pen"), key: "P" },
                { icon: Icons.highlighter, tip: qsTr("Highlighter"), key: "H" },
                { icon: Icons.text, tip: qsTr("Text"), key: "T" },
                { icon: Icons.eraser, tip: qsTr("Eraser"), key: "E" }
            ]
            delegate: BarButton {
                required property var modelData
                required property int index
                icon: modelData.icon
                toolTipText: modelData.tip + " (" + modelData.key + ")"
                active: backend.tool === index
                onClicked: backend.tool = index
            }
        }

        Rectangle { width: 1; height: 26; color: "#333338" }

        Column {
            spacing: 4
            visible: backend.tool !== bar.eraserTool
            topPadding: 5

            Row {
                spacing: 4
                Repeater {
                    model: Math.min(6, bar.paletteColors.length)
                    delegate: Rectangle {
                        required property int index
                        width: 18
                        height: 18
                        radius: 9
                        color: bar.paletteColors[index]
                        border.color: bar.accent
                        border.width: Qt.color(bar.paletteColors[index]).toString().toUpperCase()
                                      === bar.toolColor().toString().toUpperCase() ? 2 : 0
                        MouseArea {
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: bar.setToolColor(bar.paletteColors[index])
                        }
                    }
                }
            }

            Row {
                spacing: 4
                Repeater {
                    model: Math.max(0, bar.paletteColors.length - 6)
                    delegate: Rectangle {
                        required property int index
                        width: 18
                        height: 18
                        radius: 9
                        color: bar.paletteColors[6 + index]
                        border.color: bar.accent
                        border.width: Qt.color(bar.paletteColors[6 + index]).toString().toUpperCase()
                                      === bar.toolColor().toString().toUpperCase() ? 2 : 0
                        MouseArea {
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: bar.setToolColor(bar.paletteColors[6 + index])
                        }
                    }
                }
            }
        }

        Row {
            spacing: 7
            topPadding: 13

            Repeater {
                model: 3
                delegate: Item {
                    required property int index
                    width: 22
                    height: 22
                    Rectangle {
                        anchors.centerIn: parent
                        width: 6 + index * 4
                        height: width
                        radius: width / 2
                        color: bar.activeWidthIndex() === index ? bar.accent : "#9a9aa0"
                    }
                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: bar.setToolWidth(bar.toolWidths()[index])
                    }
                }
            }
        }

        Rectangle { width: 1; height: 26; color: "#333338" }

        BarButton {
            icon: Icons.undo
            enabled: backend.canUndo
            toolTipText: qsTr("Undo") + " (Ctrl+Z)"
            onClicked: backend.undo()
        }
        BarButton {
            icon: Icons.redo
            enabled: backend.canRedo
            toolTipText: qsTr("Redo") + " (Ctrl+Shift+Z)"
            onClicked: backend.redo()
        }

        Rectangle { width: 1; height: 26; color: "#333338" }

        BarButton {
            text: qsTr("Save")
            primary: true
            accent: bar.accent
            accentForeground: theme.accentForeground
            toolTipText: qsTr("Save a copy") + " (Ctrl+S)"
            onClicked: bar.saveRequested()
        }
    }
}
