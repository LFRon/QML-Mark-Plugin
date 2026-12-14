pragma ComponentBehavior: Bound

import QtQuick

/**
 * @brief 垂直容器，用于块级节点（document、list、item content 等）
 */
Column {
    id: root

    property var node: null
    readonly property var astStyle: renderMark ? renderMark.style : null
    readonly property var cache: renderMark ? renderMark.compCache : null
    property var renderMark: null

    function init(nodeData, rm) {
        node = nodeData
        renderMark = rm;
    }

    width: parent ? parent.width : implicitWidth

    Repeater {
        model: root.node ? root.node.childModel : null

        MarkNodeComponent {
            width: root.width
            renderMark: root.renderMark
        }
    }
}
