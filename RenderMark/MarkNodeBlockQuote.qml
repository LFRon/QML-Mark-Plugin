pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief 引用块（block_quote）渲染组件
 *
 * 左侧带竖线标识，背景使用 blockQuoteStyle.background，内部垂直排列子节点。
 */
Rectangle {
    id: root

    required property markNodeRow node
    readonly property var astStyle: renderMark.style
    required property MarkRenderHost renderMark

    color: root.astStyle.blockQuoteStyle.background
    radius: root.astStyle.blockQuoteStyle.radius

    width: leftBar.width + contentColumn.implicitWidth
        + (root.astStyle.blockQuoteStyle.leftPadding)
    height: contentColumn.implicitHeight

    // 左侧竖线
    Rectangle {
        id: leftBar
        width: root.astStyle.blockQuoteStyle.borderWidth
        height: root.height
        color: root.astStyle.blockQuoteStyle.borderColor
        radius: 2
    }

    // 内容区域
    MarkColumnNodeComponent {
        id: contentColumn
        anchors.left: leftBar.right
        anchors.top: parent.top
        anchors.leftMargin: root.astStyle.blockQuoteStyle.leftPadding
        node: root.node
        renderMark: root.renderMark
    }
}
