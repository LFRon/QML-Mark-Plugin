pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief 垂直容器，用于块级节点（document、list、item content 等）
 */
Column {
    id: root

    required property markNodeRow node
    readonly property var astStyle: renderMark.style
    required property MarkRenderHost renderMark

    Repeater {
        model: root.node.childModel

        MarkNodeComponent {
            renderMark: root.renderMark
        }
    }
}
