pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief 行内代码（code）渲染组件
 *
 * 等宽字体、带背景色圆角矩形，用于渲染 `inline code` 节点。
 */
Rectangle {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark
    readonly property var astStyle: renderMark.style

    color: root.astStyle.codeStyle.background
    radius: root.astStyle.codeStyle.radius

    implicitWidth: textItem.implicitWidth + root.astStyle.codeStyle.hPadding * 2
    implicitHeight: textItem.implicitHeight + root.astStyle.codeStyle.vPadding * 2

    Text {
        id: textItem
        anchors.centerIn: parent
        text: root.node.content
        color: root.astStyle.codeStyle.color
        font.pixelSize: root.astStyle.codeStyle.fontSize
        font.family: "Consolas, Courier New, monospace"
    }
}
