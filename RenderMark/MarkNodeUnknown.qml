pragma ComponentBehavior: Bound

import QtQuick

/**
 * @brief 未知节点（unknown）渲染组件
 *
 * 直接显示原始文本内容。
 */
Text {
    id: root

    property var node: null
    property var renderMark: null
    readonly property var astStyle: renderMark ? renderMark.style : null

    function init(nodeData, rm) {
        node = nodeData
        renderMark = rm;
    }

    Binding on text {
        value: root.node ? root.node.content : ""
        when: root.node !== null
    }

    Binding on color {
        value: root.astStyle.unknownStyle.color
        when: root.astStyle !== null
    }

    Binding on font.pixelSize {
        value: root.astStyle.unknownStyle.fontSize
        when: root.astStyle !== null
    }
}
