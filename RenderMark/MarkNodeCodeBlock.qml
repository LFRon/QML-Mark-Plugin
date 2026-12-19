pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import RenderMark

/**
 * @brief Fenced / indented code block renderer.
 *
 * The block is sized by its content, so long lines widen it instead of
 * wrapping. Block margins are applied outside the background rectangle. The
 * copy action selects the whole code body before copying, so it does not depend
 * on a previous manual selection.
 */
Item {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark

    readonly property var astStyle: renderMark.style
    property real availableWidth: -1
    readonly property bool wraps: renderMark && renderMark.wrapContent
        && root.availableWidth > 0
    readonly property string code: root.node.content
    readonly property string language: root.node.language
    readonly property real topMargin: astStyle.codeBlockStyle.topMargin
    readonly property real bottomMargin: astStyle.codeBlockStyle.bottomMargin
    readonly property real padding: astStyle.codeBlockStyle.padding
    readonly property string monoFamily: astStyle.codeBlockStyle.fontFamily
        ? astStyle.codeBlockStyle.fontFamily : "monospace"

    function copyAll() {
        codeEdit.selectAll()
        codeEdit.copy()
        codeEdit.deselect()
    }

    width: root.wraps ? root.availableWidth : codeRect.width
    implicitHeight: topMargin + codeRect.height + bottomMargin
    height: implicitHeight

    Rectangle {
        id: codeRect
        y: root.topMargin
        width: root.wraps
            ? root.availableWidth
            : contentColumn.implicitWidth + root.padding * 2
        height: contentColumn.implicitHeight + root.padding * 2
        color: root.astStyle.codeBlockStyle.background
        radius: root.astStyle.codeBlockStyle.radius

        Column {
            id: contentColumn
            x: root.padding
            y: root.padding
            width: root.wraps
                ? Math.max(0, codeRect.width - root.padding * 2)
                : implicitWidth
            spacing: 6

            RowLayout {
                spacing: 8

                Rectangle {
                    visible: root.language !== ""
                    implicitWidth: langLabel.implicitWidth + 16
                    implicitHeight: langLabel.implicitHeight + 8
                    radius: 4
                    color: root.astStyle.codeBlockStyle.langLabelBackground

                    Text {
                        id: langLabel
                        anchors.centerIn: parent
                        text: root.language
                        color: root.astStyle.codeBlockStyle.langLabelColor
                        font.pixelSize: root.astStyle.codeBlockStyle.fontSize * 0.8
                        font.family: root.monoFamily
                    }
                }

                Rectangle {
                    id: copyButton
                    implicitWidth: copyLabel.implicitWidth + 16
                    implicitHeight: copyLabel.implicitHeight + 8
                    radius: 4
                    color: copyMouse.containsMouse
                        ? Qt.rgba(0.5, 0.5, 0.5, 0.18)
                        : Qt.rgba(0.5, 0.5, 0.5, 0.08)

                    Accessible.role: Accessible.Button
                    Accessible.name: copyLabel.text

                    Text {
                        id: copyLabel
                        anchors.centerIn: parent
                        text: qsTr("复制")
                        color: root.astStyle.codeBlockStyle.langLabelColor
                        font.pixelSize: root.astStyle.codeBlockStyle.fontSize * 0.8
                    }

                    MouseArea {
                        id: copyMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.copyAll()
                    }
                }
            }

            Flickable {
                id: codeFlick
                width: root.wraps ? contentColumn.width : codeEdit.width
                height: codeEdit.height
                contentWidth: codeEdit.width
                contentHeight: codeEdit.height
                clip: root.wraps
                interactive: root.wraps && codeEdit.width > width
                flickableDirection: Flickable.HorizontalFlick
                boundsBehavior: Flickable.StopAtBounds

                TextEdit {
                    id: codeEdit
                    width: contentWidth
                    text: root.code
                    height: contentHeight
                    readOnly: true
                    selectByMouse: true
                    persistentSelection: true
                    textFormat: TextEdit.PlainText
                    wrapMode: TextEdit.NoWrap
                    textMargin: 0
                    padding: 0
                    leftPadding: 0
                    rightPadding: 0
                    topPadding: 0
                    bottomPadding: 0
                    color: root.astStyle.codeBlockStyle.color
                    font.pixelSize: root.astStyle.codeBlockStyle.fontSize
                    font.family: root.monoFamily
                }
            }
        }
    }
}
