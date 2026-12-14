pragma ComponentBehavior: Bound

import QtQuick

/**
 * @brief 脚注引用（footnote_reference）渲染组件
 *
 * 以上标形式显示引用标记。
 */
Text {
    id: root

    required property var node
    required property var renderMark
    readonly property var astStyle: renderMark.style

    text: "[" + root.node.content + "]"

    color: root.astStyle.footnoteReferenceStyle.color

    font.pixelSize: root.astStyle.footnoteReferenceStyle.fontSize * 0.75
}
