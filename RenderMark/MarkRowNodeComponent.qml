pragma ComponentBehavior: Bound

import QtQuick

/**
 * @brief 水平容器，用于行内节点（paragraph、heading 等）
 */
Row {
    id: root

    property var node: null
    readonly property var astStyle: renderMark ? renderMark.style : null
    readonly property var cache: renderMark ? renderMark.compCache : null
    property var renderMark: null

    function init(nodeData, rm) {
        node = nodeData
        renderMark = rm;
    }

    Repeater {
        model: root.node ? root.node.childModel : null

        MarkNodeComponent {
            renderMark: root.renderMark
        }
    }
}
