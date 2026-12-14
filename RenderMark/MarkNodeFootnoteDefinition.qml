pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief 脚注定义（footnote_definition）渲染组件
 *
 * 带标签前缀的块级容器，内部垂直排列子节点。
 */
Row {
    id: root

    required property markNodeRow node
    readonly property var astStyle: renderMark.style
    required property MarkRenderHost renderMark

    spacing: 4

    Text {
        text: "[" + root.node.content + "]:"
        color: root.astStyle.footnoteDefinitionStyle.color
        font.pixelSize: root.astStyle.footnoteDefinitionStyle.fontSize * 0.85
        anchors.top: parent.top
    }

    MarkColumnNodeComponent {
        node: root.node
        renderMark: root.renderMark
    }
}
