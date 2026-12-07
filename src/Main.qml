import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Shapes

import "icons.js" as Icons

ApplicationWindow {
    id: win

    width: 1180
    height: 780
    minimumWidth: 680
    minimumHeight: 470
    visible: true
    title: backend.hasDocument
           ? (backend.dirty ? "• " : "") + backend.fileName + " — " + qsTr("Jot")
           : qsTr("Jot")
    color: "#0e0e10"

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    property bool helpVisible: false
    property bool textEditing: false
    property bool barsHidden: false
    property real zoom: 1
    property bool userZoomed: false
    property int currentPage: 0
    property var pendingAction: null

    // The palette every tool picks from: ten fixed marker colors plus the
    // theme accent, deduped by value, so no swatch is ever shown twice.
    readonly property var paletteColors: {
        const fixed = ["#ff6b6b", "#ff8c42", "#f5d90a", "#51cf66", "#38d9c6",
                       "#4dabf7", "#9775fa", "#ff66c4", "#f8f9fa", "#212529"];
        const all = [theme.accent].concat(fixed);
        const unique = [];
        for (const color of all) {
            const value = Qt.color(color).toString().toUpperCase();
            if (!unique.some(function (existing) {
                    return Qt.color(existing).toString().toUpperCase() === value;
                }))
                unique.push(color);
        }
        return unique;
    }

    function fitZoom() {
        if (!backend.hasDocument)
            return;
        zoom = Math.max(0.15, Math.min(4, (pageList.width - 88) / backend.widestPage));
        userZoomed = false;
    }

    function zoomBy(factor) {
        zoom = Math.max(0.15, Math.min(4, zoom * factor));
        userZoomed = true;
    }

    function scrollToPage(index) {
        const target = Math.max(0, Math.min(backend.pageCount - 1, index));
        pageList.positionViewAtIndex(target, ListView.Beginning);
        currentPage = target;
    }

    // Run an action, but first ask about unsaved marks when there are any.
    // Actions close through the window's own close event — never Qt.quit() —
    // because accepting the close event is what this desktop honors.
    function withSave(action) {
        if (!backend.hasDocument || !backend.dirty) {
            action();
            return;
        }
        pendingAction = action;
        unsavedDialog.visible = true;
    }

    // The dialog's Discard: really drop the marks and the history, then go on
    // with whatever was asked — opening another PDF, or closing.
    function discardChanges() {
        backend.clearMarks();
        unsavedDialog.visible = false;
        if (pendingAction) {
            const run = pendingAction;
            pendingAction = null;
            run();
        }
    }

    onWidthChanged: if (!userZoomed) fitZoom()
    // Super+W and the X close through the window's own close event: accept it
    // whenever there is nothing unsaved, ask first when there is, and accept
    // it unconditionally when asked a second time — the window must never be
    // trapped by its own dialog.
    onClosing: function (close) {
        if (unsavedDialog.visible) {
            close.accepted = true;
            return;
        }
        if (backend.hasDocument && backend.dirty) {
            close.accepted = false;
            withSave(function () { win.close() });
            return;
        }
        close.accepted = true;
    }

    Connections {
        target: backend
        function onDocumentChanged() {
            win.fitZoom();
            Qt.callLater(function () { win.scrollToPage(0) });
        }
        function onSaved() {
            unsavedDialog.visible = false;
            if (win.pendingAction) {
                const run = win.pendingAction;
                win.pendingAction = null;
                run();
            }
        }
    }

    // ---- Keyboard ----
    Shortcut { sequence: "Ctrl+O"; context: Qt.ApplicationShortcut; onActivated: win.withSave(function () { backend.open() }) }
    Shortcut { sequence: "Ctrl+S"; context: Qt.ApplicationShortcut; onActivated: backend.save() }
    Shortcut { sequence: "Ctrl+Shift+S"; context: Qt.ApplicationShortcut; onActivated: backend.saveAs() }
    Shortcut { sequence: "Ctrl+Z"; context: Qt.ApplicationShortcut; enabled: !win.textEditing; onActivated: backend.undo() }
    Shortcut { sequences: ["Ctrl+Shift+Z", "Ctrl+Y"]; context: Qt.ApplicationShortcut; enabled: !win.textEditing; onActivated: backend.redo() }
    Shortcut { sequence: "P"; context: Qt.ApplicationShortcut; enabled: !win.textEditing; onActivated: backend.tool = 0 }
    Shortcut { sequence: "H"; context: Qt.ApplicationShortcut; enabled: !win.textEditing; onActivated: backend.tool = 1 }
    Shortcut { sequence: "T"; context: Qt.ApplicationShortcut; enabled: !win.textEditing; onActivated: backend.tool = 2 }
    Shortcut { sequence: "E"; context: Qt.ApplicationShortcut; enabled: !win.textEditing; onActivated: backend.tool = 3 }
    Shortcut { sequence: "1"; context: Qt.ApplicationShortcut; enabled: !win.textEditing; onActivated: editorBar.setToolColor(win.paletteColors[0]) }
    Shortcut { sequence: "2"; context: Qt.ApplicationShortcut; enabled: !win.textEditing; onActivated: editorBar.setToolColor(win.paletteColors[1]) }
    Shortcut { sequence: "3"; context: Qt.ApplicationShortcut; enabled: !win.textEditing; onActivated: editorBar.setToolColor(win.paletteColors[2]) }
    Shortcut { sequence: "4"; context: Qt.ApplicationShortcut; enabled: !win.textEditing; onActivated: editorBar.setToolColor(win.paletteColors[3]) }
    Shortcut { sequence: "5"; context: Qt.ApplicationShortcut; enabled: !win.textEditing; onActivated: editorBar.setToolColor(win.paletteColors[4]) }
    Shortcut { sequence: "6"; context: Qt.ApplicationShortcut; enabled: !win.textEditing; onActivated: editorBar.setToolColor(win.paletteColors[5]) }
    Shortcut { sequence: "["; context: Qt.ApplicationShortcut; enabled: !win.textEditing; onActivated: editorBar.sizeStep(-1) }
    Shortcut { sequence: "]"; context: Qt.ApplicationShortcut; enabled: !win.textEditing; onActivated: editorBar.sizeStep(1) }
    Shortcut { sequence: "+"; context: Qt.ApplicationShortcut; enabled: !win.textEditing; onActivated: win.zoomBy(1.25) }
    Shortcut { sequence: "="; context: Qt.ApplicationShortcut; enabled: !win.textEditing; onActivated: win.zoomBy(1.25) }
    Shortcut { sequence: "-"; context: Qt.ApplicationShortcut; enabled: !win.textEditing; onActivated: win.zoomBy(0.8) }
    Shortcut { sequence: "Ctrl+0"; context: Qt.ApplicationShortcut; onActivated: win.fitZoom() }
    Shortcut { sequence: "Right"; context: Qt.ApplicationShortcut; onActivated: win.scrollToPage(win.currentPage + 1) }
    Shortcut { sequence: "Left"; context: Qt.ApplicationShortcut; onActivated: win.scrollToPage(win.currentPage - 1) }
    Shortcut { sequence: "PgDown"; context: Qt.ApplicationShortcut; onActivated: win.scrollToPage(win.currentPage + 1) }
    Shortcut { sequence: "PgUp"; context: Qt.ApplicationShortcut; onActivated: win.scrollToPage(win.currentPage - 1) }
    Shortcut { sequence: "Space"; context: Qt.ApplicationShortcut; enabled: !win.textEditing; onActivated: win.scrollToPage(win.currentPage + 1) }
    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; enabled: !win.textEditing; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut { sequences: ["Q", "Ctrl+Q"]; context: Qt.ApplicationShortcut; enabled: !win.textEditing; onActivated: win.withSave(function () { win.close() }) }
    Shortcut { sequence: "B"; context: Qt.ApplicationShortcut; onActivated: win.barsHidden = !win.barsHidden }
    Shortcut { sequence: "Esc"; context: Qt.ApplicationShortcut; onActivated: {
        if (win.helpVisible)
            win.helpVisible = false;
        else if (unsavedDialog.visible) {
            unsavedDialog.visible = false;
            win.pendingAction = null;
        }
    } }

    // Right-to-left languages mirror the window; the Translator sets the
    // application's layout direction.
    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        ListView {
            id: pageList
            anchors.fill: parent
            anchors.topMargin: 86
            anchors.bottomMargin: 70
            clip: true
            model: backend.pageCount
            spacing: 22
            boundsBehavior: Flickable.StopAtBounds
            cacheBuffer: 2400
            ScrollBar.vertical: ScrollBar { }
            onContentYChanged: {
                const index = indexAt(10, contentY + height * 0.45);
                if (index >= 0)
                    win.currentPage = index;
            }

            WheelHandler {
                acceptedModifiers: Qt.ControlModifier
                onWheel: function (event) { win.zoomBy(event.angleDelta.y > 0 ? 1.15 : 0.87) }
            }

            delegate: PageView {
                required property int modelData
                width: ListView.view.width
                pageIndex: modelData
                viewScale: win.zoom
                onEditingActiveChanged: win.textEditing = editingActive
            }
        }

        EditorBar {
            id: editorBar
            objectName: "editorBar"
            anchors.horizontalCenter: parent.horizontalCenter
            y: 14
            visible: !win.barsHidden
            paletteColors: win.paletteColors
            accent: theme.accent
            enabled: backend.hasDocument
            opacity: backend.hasDocument ? 1 : 0.4
            onSaveRequested: backend.save()
        }

        // ---- Page navigation and zoom ----
        Rectangle {
            id: nav
            visible: backend.hasDocument && !win.barsHidden
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 14
            radius: theme.radius
            color: "#1c1c1e"
            border.color: "#2c2c2f"
            implicitHeight: 46
            implicitWidth: navRow.implicitWidth + 20

            Row {
                id: navRow
                anchors.centerIn: parent
                spacing: 8

                BarButton {
                    icon: Icons.chevronLeft
                    enabled: win.currentPage > 0
                    onClicked: win.scrollToPage(win.currentPage - 1)
                }
                Label {
                    anchors.verticalCenter: parent.verticalCenter
                    text: Number(win.currentPage + 1).toLocaleString(Qt.locale(), 'f', 0) + " / "
                          + Number(backend.pageCount).toLocaleString(Qt.locale(), 'f', 0)
                    color: "#e8e8ea"
                    font.pixelSize: 13
                }
                BarButton {
                    icon: Icons.chevronRight
                    enabled: win.currentPage < backend.pageCount - 1
                    onClicked: win.scrollToPage(win.currentPage + 1)
                }

                Rectangle { width: 1; height: 26; color: "#333338" }

                BarButton { text: "−"; toolTipText: qsTr("Zoom out") + " (-)"; onClicked: win.zoomBy(0.8) }
                Label {
                    anchors.verticalCenter: parent.verticalCenter
                    text: Number(Math.round(win.zoom * 100)).toLocaleString(Qt.locale(), 'f', 0) + "%"
                    color: "#9a9aa0"
                    font.pixelSize: 12
                }
                BarButton { text: "+"; toolTipText: qsTr("Zoom in") + " (+)"; onClicked: win.zoomBy(1.25) }
                BarButton { text: qsTr("Fit"); toolTipText: qsTr("Fit the width") + " (Ctrl+0)"; onClicked: win.fitZoom() }
            }
        }

        // A quiet way back to the tool bars while B has hidden them.
        Rectangle {
            visible: win.barsHidden && backend.hasDocument
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 14
            width: barsHintLabel.implicitWidth + 24
            height: 30
            radius: theme.radius
            color: "#aa1c1c1e"
            border.color: "#2c2c2f"

            Label {
                id: barsHintLabel
                anchors.centerIn: parent
                text: qsTr("Show tools (B)")
                color: "#b0b0b6"
                font.pixelSize: 12
            }
            MouseArea {
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: win.barsHidden = false
            }
        }

        // ---- Empty state ----
        Column {
            visible: !backend.hasDocument
            anchors.centerIn: parent
            spacing: 16

            Item {
                width: 76
                height: 76
                anchors.horizontalCenter: parent.horizontalCenter
                Shape {
                    anchors.centerIn: parent
                    width: 56
                    height: 56
                    preferredRendererType: Shape.CurveRenderer
                    ShapePath {
                        scale: Qt.size(56 / 24, 56 / 24)
                        strokeColor: theme.accent
                        strokeWidth: 2
                        fillColor: "transparent"
                        capStyle: ShapePath.RoundCap
                        joinStyle: ShapePath.RoundJoin
                        PathSvg { path: Icons.pen }
                    }
                }
            }
            Label {
                text: "Jot"
                color: "white"
                font.pixelSize: 30
                font.weight: Font.Bold
                anchors.horizontalCenter: parent.horizontalCenter
            }
            Label {
                text: qsTr("Open a PDF and start marking it up.")
                color: "#9a9aa0"
                font.pixelSize: 14
                anchors.horizontalCenter: parent.horizontalCenter
            }
            BarButton {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Open PDF")
                key: "Ctrl+O"
                primary: true
                accent: theme.accent
                accentForeground: theme.accentForeground
                onClicked: backend.open()
            }
            Label {
                text: qsTr("…or drop a PDF anywhere in this window.")
                color: "#6f6f75"
                font.pixelSize: 12
                anchors.horizontalCenter: parent.horizontalCenter
            }
        }

        // ---- Drop a PDF to open it ----
        DropArea {
            anchors.fill: parent
            onDropped: function (drop) {
                const urls = (drop.urls || []).filter(function (url) {
                    return String(url).toLowerCase().endsWith(".pdf");
                });
                if (urls.length === 0)
                    return;
                win.withSave(function () { backend.openUrl(urls[0]) });
            }
        }

        // ---- Notices ----
        Rectangle {
            id: toast
            visible: backend.notice !== ""
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: nav.visible ? 70 : 20
            radius: theme.radius
            color: "#2c2c2f"
            border.color: "#3a3a3d"
            width: Math.min(toastLabel.implicitWidth + 28, parent.width - 40)
            height: toastLabel.implicitHeight + 16

            Label {
                id: toastLabel
                anchors.centerIn: parent
                text: backend.notice
                color: "#f0f0f2"
                font.pixelSize: 13
            }

            Timer {
                interval: 4000
                running: toast.visible
                onTriggered: backend.clearNotice()
            }
        }

        KeyHints {
            visible: win.helpVisible
            accent: theme.accent
            onClosed: win.helpVisible = false
        }

        // ---- Unsaved marks before leaving ----
        Rectangle {
            id: unsavedDialog
            objectName: "unsavedDialog"
            visible: false
            anchors.fill: parent
            color: "#000000cc"

            MouseArea {
                anchors.fill: parent
                // Clicking outside the card is a cancel, like the Esc key.
                onClicked: {
                    unsavedDialog.visible = false;
                    win.pendingAction = null;
                }
            }


            Rectangle {
                anchors.centerIn: parent
                width: Math.max(dialogColumn.implicitWidth, 380) + 56
                height: dialogColumn.implicitHeight + 48
                radius: theme.radius
                color: "#1c1c1e"

                Column {
                    id: dialogColumn
                    anchors.centerIn: parent
                    width: parent.width - 56
                    spacing: 8

                    Label {
                        text: qsTr("Unsaved marks")
                        color: "white"
                        font.pixelSize: 16
                        font.weight: Font.DemiBold
                    }
                    Label {
                        width: parent.width
                        text: qsTr("Save a copy of your marks before continuing?")
                        color: "#d6d6da"
                        font.pixelSize: 13
                        wrapMode: Text.WordWrap
                        bottomPadding: 12
                    }
                    Row {
                        anchors.right: parent.right
                        spacing: 10

                        BarButton {
                            text: qsTr("Cancel")
                            onClicked: {
                                unsavedDialog.visible = false;
                                win.pendingAction = null;
                            }
                        }
                        BarButton {
                            id: discardButton
                            objectName: "discardButton"
                            text: qsTr("Discard")
                            onClicked: win.discardChanges()
                        }
                        BarButton {
                            id: saveButton
                            text: qsTr("Save")
                            primary: true
                            accent: theme.accent
                            accentForeground: theme.accentForeground
                            // No `focus: true` here: this dialog starts
                            // invisible, and a focus claim from an invisible
                            // item steals the window's keys at startup. The
                            // dialog focuses this button when it opens.
                            Keys.onReturnPressed: backend.save()
                            Keys.onEnterPressed: backend.save()
                            onClicked: backend.save()
                        }
                    }
                }
            }
        }
    }
}
