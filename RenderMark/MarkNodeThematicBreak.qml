pragma ComponentBehavior: Bound

import QtQuick

/**
 * @brief 主题分隔线（thematic_break）渲染组件
 *
 * 一条占满容器宽度的水平分割线。
 */
Rectangle {
    id: root

    property var node: null
    property var renderMark: null
    readonly property var astStyle: renderMark ? renderMark.style : null

    function init(nodeData, rm) {
        node = nodeData
        renderMark = rm;
    }

    Binding on color {
        value: root.astStyle.thematicBreakStyle.color
        when: root.astStyle !== null
    }
    Binding on height {
        value: root.astStyle ? root.astStyle.thematicBreakStyle.height : 2
        when: root.astStyle !== null
    }

    width: parent && parent.parent ? parent.parent.width : 0
}
