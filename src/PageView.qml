import QtQuick
import QtQuick.Controls
import Jot 1.0

// One page: its render, the marks on it, and the input that makes new marks.
Item {
    id: page

    property int pageIndex: 0
    property real viewScale: 1
    readonly property bool editingActive: textEditor.visible
    property bool drawing: false
    property bool erasing: false
    property int renderWidth: 0

    readonly property size pageSize: {
        // pageWidth() is a call QML can't watch, so the generation is read to
        // measure again when a document with as many pages replaces this one.
        backend.generation;
        return Qt.size(backend.pageWidth(pageIndex), backend.pageHeight(pageIndex));
    }

    width: parent ? parent.width : 0
    height: paper.height + 32

    function updateRenderWidth() {
        renderWidth = Math.ceil(paper.width * Screen.devicePixelRatio / 64) * 64;
    }
    onPageSizeChanged: renderTimer.restart()
    onViewScaleChanged: renderTimer.restart()
    Component.onCompleted: updateRenderWidth()

    // Re-render only once a zoom settles, in steps, so dragging the zoom
    // doesn't queue a render per frame.
    Timer { id: renderTimer; interval: 120; onTriggered: page.updateRenderWidth() }

    Item {
        id: paper
        x: Math.round((page.width - width) / 2)
        y: 0
        width: Math.round(page.pageSize.width * page.viewScale)
        height: Math.round(page.pageSize.height * page.viewScale)

        Rectangle {
            anchors.fill: parent
            anchors.margins: -1
            anchors.topMargin: 2
            anchors.bottomMargin: -6
            color: "#56000000"
            radius: Math.min(2, theme.radius)
        }
        Rectangle { anchors.fill: parent; color: "white" }

        // The last finished render stays up while a sharper one loads behind
        // it, but never one of the document this replaced.
        Image {
            id: shown
            anchors.fill: parent
            cache: true
            smooth: true
        }
        Connections {
            target: backend
            function onDocumentChanged() { shown.source = "" }
        }
        Image {
            id: loader
            visible: false
            asynchronous: true
            cache: true
            source: page.renderWidth > 0
                    ? "image://pages/" + backend.generation + "/" + page.pageIndex + "/" + page.renderWidth
                    : ""
            onStatusChanged: if (status === Image.Ready) shown.source = source
        }

        AnnotationItem {
            anchors.fill: parent
            page: page.pageIndex
            paintScale: page.viewScale
            backendRef: backend
        }

        MouseArea {
            id: input
            anchors.fill: parent
            preventStealing: true
            cursorShape: backend.tool === 2 ? Qt.IBeamCursor : Qt.CrossCursor
            onPressed: function (mouse) {
                const x = mouse.x / page.viewScale;
                const y = mouse.y / page.viewScale;
                if (backend.tool === 2) {          // text
                    textEditor.openAt(mouse.x, mouse.y);
                } else if (backend.tool === 3) {   // eraser
                    backend.beginErase();
                    backend.eraseAt(page.pageIndex, x, y);
                    page.erasing = true;
                } else {                           // pen and highlighter
                    backend.beginStroke(page.pageIndex, x, y);
                    page.drawing = true;
                }
            }
            onPositionChanged: function (mouse) {
                if (page.drawing)
                    backend.extendStroke(mouse.x / page.viewScale, mouse.y / page.viewScale);
                else if (page.erasing)
                    backend.eraseAt(page.pageIndex, mouse.x / page.viewScale, mouse.y / page.viewScale);
            }
            onReleased: page.finishInput()
            onCanceled: page.finishInput()
        }

        // Where new text starts: type, then Ctrl+Enter, or click away.
        TextArea {
            id: textEditor
            visible: false
            font.family: "Noto Sans"
            font.pixelSize: Math.max(8, backend.textSize * page.viewScale)
            color: backend.textColor
            selectionColor: theme.accent
            selectedTextColor: theme.accentForeground
            wrapMode: TextArea.Wrap
            placeholderText: qsTr("Type text…")
            // No padding: the box's top-left is where the placed text starts,
            // so what you see while typing is where the mark lands.
            leftPadding: 0
            topPadding: 0
            rightPadding: 6
            bottomPadding: 4
            font.hintingPreference: Font.PreferNoHinting
            background: Rectangle {
                border.color: theme.accent
                border.width: 1
                color: "transparent"
                radius: 2
            }
            property point textPos: Qt.point(0, 0)

            function openAt(x, y) {
                const posX = Math.max(0, Math.min(x, paper.width - 64));
                const posY = Math.max(0, Math.min(y, paper.height - 40));
                textPos = Qt.point(posX, posY);
                textEditor.text = "";
                textEditor.visible = true;
                textEditor.forceActiveFocus();
            }

            function commit() {
                if (textEditor.visible && textEditor.text.trim() !== "")
                    backend.placeText(page.pageIndex, textPos.x / page.viewScale,
                                      textPos.y / page.viewScale, textEditor.text);
                textEditor.visible = false;
                // A hidden editor must not keep the window's focus, or it
                // would swallow every shortcut typed afterwards.
                textEditor.focus = false;
            }

            function cancel() {
                textEditor.visible = false;
                textEditor.focus = false;
            }

            x: textPos.x
            y: textPos.y
            width: Math.max(80, Math.min(440 * page.viewScale, paper.width - textPos.x - 4))
            height: Math.min(paper.height - textPos.y - 4, Math.max(implicitHeight, 24))

            Keys.onEscapePressed: cancel()
            Keys.onReturnPressed: function (event) {
                if (event.modifiers & Qt.ControlModifier) { event.accepted = true; commit() }
            }
            Keys.onEnterPressed: function (event) {
                if (event.modifiers & Qt.ControlModifier) { event.accepted = true; commit() }
            }
            onActiveFocusChanged: if (!activeFocus && visible) commit()
        }

        Label {
            visible: textEditor.visible
            x: textEditor.x
            y: Math.min(textEditor.y + textEditor.height + 4, paper.height - 14)
            text: qsTr("Ctrl+Enter to place · Esc to cancel")
            color: "#80000000"
            font.pixelSize: 10
        }
    }

    function finishInput() {
        if (drawing) {
            backend.endStroke();
            drawing = false;
        }
        if (erasing) {
            backend.endErase();
            erasing = false;
        }
    }

    Label {
        x: paper.x
        width: paper.width
        y: paper.height + 6
        horizontalAlignment: Text.AlignHCenter
        text: Number(page.pageIndex + 1).toLocaleString(Qt.locale(), 'f', 0)
        color: "#6f6f75"
        font.pixelSize: 11
    }
}
