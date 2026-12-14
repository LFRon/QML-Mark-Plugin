pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief 未知节点（unknown）渲染组件
 *
 * 直接显示原始文本内容。
 */
Text {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark
    readonly property var astStyle: renderMark.style

    text: root.node.content

    color: root.astStyle.unknownStyle.color

    font.pixelSize: root.astStyle.unknownStyle.fontSize
}
