pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief 行内 HTML（html_inline）渲染组件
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

    color: root.astStyle.htmlInlineStyle.color

    font.pixelSize: root.astStyle.htmlInlineStyle.fontSize
}
