pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import RenderMark

/**
 * @brief 链接（link）渲染组件
 *
 * 递归渲染子节点（text、strong、emphasis 等），并叠加鼠标交互区域，
 * 支持点击跳转与手型光标。
 */
Item {
    id: root

    required property markNodeRow node
    readonly property var astStyle: renderMark.style
    required property MarkRenderHost renderMark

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
            text: root.node.url
            delay: 500
            timeout: 5000
        }

        onClicked: {
            if (root.node.url)
                root.renderMark.openLink(root.node.url)
        }
    }
}
