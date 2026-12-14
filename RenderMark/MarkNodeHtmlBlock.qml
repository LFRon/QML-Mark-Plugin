pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief HTML 块（html_block）渲染组件
 *
 * 直接显示原始文本内容。
 */
Text {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark
    readonly property var astStyle: renderMark.style

    text: root.node.content

    textFormat: Text.PlainText
    wrapMode: Text.NoWrap
    width: implicitWidth

    color: root.astStyle.htmlBlockStyle.color

    font.pixelSize: root.astStyle.htmlBlockStyle.fontSize
}
