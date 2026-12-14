pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief 斜体（emphasis）渲染组件
 *
 * 通过 MarkRowNodeComponent 递归渲染所有子节点，
 * 内部文本由 MarkNodeText.qml 检测祖先节点自动斜体。
 */
Row {
    id: root

    required property markNodeRow node
    readonly property var astStyle: renderMark.style
    required property MarkRenderHost renderMark

    spacing: 0

    MarkRowNodeComponent {
        node: root.node
        renderMark: root.renderMark
    }
}
