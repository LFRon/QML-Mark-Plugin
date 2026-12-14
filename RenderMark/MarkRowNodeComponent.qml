pragma ComponentBehavior: Bound

import QtQuick

/**
 * @brief 水平容器，用于行内节点（paragraph、heading 等）
 */
Row {
    id: root

    required property var node
    readonly property var astStyle: renderMark.style
    required property var renderMark

    Repeater {
        model: root.node.childModel

        MarkNodeComponent {
            renderMark: root.renderMark
        }
    }
}
