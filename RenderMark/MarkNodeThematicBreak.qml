pragma ComponentBehavior: Bound

import QtQuick

/**
 * @brief 主题分隔线（thematic_break）渲染组件
 *
 * 一条占满容器宽度的水平分割线。
 */
Rectangle {
    id: root

    required property var node
    required property var renderMark
    readonly property var astStyle: renderMark.style

    color: root.astStyle.thematicBreakStyle.color
    height: root.astStyle.thematicBreakStyle.height

    width: parent && parent.parent ? parent.parent.width : 0
}
