pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief 脚注引用（footnote_reference）渲染组件
 *
 * 行内脚注引用通常由 MarkdownInlineRenderer 渲染为带 footnote:// 链接的
 * 上标数字；此组件用于直接节点分发场景。
 */
Text {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark
    readonly property var astStyle: renderMark.style

    text: root.node.footnoteIndex > 0
        ? "[" + root.node.footnoteIndex + "]" : "[" + root.node.content + "]"
    color: root.astStyle.footnoteReferenceStyle.color
    font.pixelSize: root.astStyle.footnoteReferenceStyle.fontSize * 0.75

    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: {
            if (root.node.footnoteIndex > 0 && root.renderMark.activateFootnote)
                root.renderMark.activateFootnote(root.node.footnoteIndex, root.node)
        }
    }
}
