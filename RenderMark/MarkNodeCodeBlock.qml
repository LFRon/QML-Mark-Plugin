pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

/**
 * @brief Fenced code block renderer.
 *
 * The block is sized by its content, so long lines widen it instead of
 * wrapping. The copy action selects the whole code body before copying, so it
 * does not depend on a previous manual selection.
 */
Rectangle {
    id: root

    property var node: null
    property var renderMark: null

    readonly property var astStyle: renderMark ? renderMark.style : null
    readonly property string code: root.node ? root.node.content : ""
    readonly property string language: root.node ? root.node.language : ""

    function init(nodeData, rm) {
        node = nodeData
        renderMark = rm
    }

    function copyAll() {
        codeEdit.selectAll()
        codeEdit.copy()
        codeEdit.deselect()
    }

    width: contentColumn.implicitWidth + (root.astStyle ? root.astStyle.codeBlockStyle.padding * 2 : 24)
    implicitHeight: contentColumn.implicitHeight + (root.astStyle ? root.astStyle.codeBlockStyle.padding * 2 : 24)
    height: implicitHeight
    color: root.astStyle ? root.astStyle.codeBlockStyle.background : "#f8fafc"
    radius: root.astStyle ? root.astStyle.codeBlockStyle.radius : 4

    Column {
        id: contentColumn
        x: root.astStyle ? root.astStyle.codeBlockStyle.padding : 12
        y: root.astStyle ? root.astStyle.codeBlockStyle.padding : 12
        spacing: 6

        RowLayout {
            spacing: 8

            Rectangle {
                visible: root.language !== ""
                implicitWidth: langLabel.implicitWidth + 16
                implicitHeight: langLabel.implicitHeight + 8
                radius: 4
                color: root.astStyle ? root.astStyle.codeBlockStyle.langLabelBackground : Qt.rgba(0, 0, 0, 0.05)

                Text {
                    id: langLabel
                    anchors.centerIn: parent
                    text: root.language
                    color: root.astStyle ? root.astStyle.codeBlockStyle.langLabelColor : "#1a1a2e"
                    font.pixelSize: root.astStyle ? root.astStyle.codeBlockStyle.fontSize * 0.8 : 11
                    font.family: "monospace"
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
                    color: root.astStyle ? root.astStyle.codeBlockStyle.langLabelColor : "#1a1a2e"
                    font.pixelSize: root.astStyle ? root.astStyle.codeBlockStyle.fontSize * 0.8 : 11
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
            width: codeEdit.width
            height: codeEdit.height
            contentWidth: codeEdit.width
            contentHeight: codeEdit.height
            clip: true
            flickableDirection: Flickable.HorizontalFlick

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
                color: root.astStyle ? root.astStyle.codeBlockStyle.color : "#1a1a2e"
                font.pixelSize: root.astStyle ? root.astStyle.codeBlockStyle.fontSize : 14
                font.family: "monospace"
            }
        }
    }
}
