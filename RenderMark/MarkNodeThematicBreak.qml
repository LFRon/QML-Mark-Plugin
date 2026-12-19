pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief 主题分隔线（thematic_break）渲染组件
 */
Item {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark
    readonly property var astStyle: renderMark.style

    readonly property real topMargin: astStyle.thematicBreakStyle.topMargin
    readonly property real bottomMargin: astStyle.thematicBreakStyle.bottomMargin
    readonly property real lineHeight: astStyle.thematicBreakStyle.height

    width: Math.max(renderMark.width, 0)
    implicitHeight: topMargin + lineHeight + bottomMargin
    height: implicitHeight

    Rectangle {
        y: root.topMargin
        width: root.width
        height: root.lineHeight
        color: root.astStyle.thematicBreakStyle.color
    }
}
