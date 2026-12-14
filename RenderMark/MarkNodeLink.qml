pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

/**
 * @brief 链接（link）渲染组件
 *
 * 递归渲染子节点（text、strong、emphasis 等），并叠加鼠标交互区域，
 * 支持点击跳转与手型光标。
 */
Item {
    id: root

    property var node: null
    readonly property var astStyle: renderMark ? renderMark.style : null
    readonly property var cache: renderMark ? renderMark.compCache : null
    property var renderMark: null

    function init(nodeData, rm) {
        node = nodeData
        renderMark = rm;
    }

    width: rowContent.width
    height: rowContent.height

    Row {
        id: rowContent
        spacing: 0

        MarkRowNodeComponent {
            node: root.node
            renderMark: root.renderMark
        }
    }

    MouseArea {
        id: mouseArea
        anchors.fill: rowContent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor

        ToolTip {
            visible: mouseArea.containsMouse
            Binding on text {
                value: root.node ? root.node.url : ""
                when: root.node !== null
            }
            delay: 500
            timeout: 5000
        }

        onClicked: {
            if (root.node && root.node.url && root.renderMark)
                root.renderMark.openLink(root.node.url)
        }
    }
}
