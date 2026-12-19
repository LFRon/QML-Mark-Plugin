pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief 引用块（block_quote）渲染组件
 *
 * 左侧带竖线标识，背景使用 blockQuoteStyle.background，内部垂直排列子节点。
 */
Item {
    id: root

    required property markNodeRow node
    readonly property var astStyle: renderMark.style
    required property MarkRenderHost renderMark

    readonly property real topMargin: astStyle.blockQuoteStyle.topMargin
    readonly property real bottomMargin: astStyle.blockQuoteStyle.bottomMargin

    width: quoteRect.width
    implicitHeight: topMargin + quoteRect.height + bottomMargin
    height: implicitHeight

    Rectangle {
        id: quoteRect
        y: root.topMargin
        width: leftBar.width + root.astStyle.blockQuoteStyle.leftPadding
            + contentColumn.implicitWidth
        height: contentColumn.implicitHeight
        color: root.astStyle.blockQuoteStyle.background
        radius: root.astStyle.blockQuoteStyle.radius

        Rectangle {
            id: leftBar
            width: root.astStyle.blockQuoteStyle.borderWidth
            height: parent.height
            color: root.astStyle.blockQuoteStyle.borderColor
            radius: 2
        }

        MarkColumnNodeComponent {
            id: contentColumn
            anchors.left: leftBar.right
            anchors.top: parent.top
            anchors.leftMargin: root.astStyle.blockQuoteStyle.leftPadding
            node: root.node
            renderMark: root.renderMark
        }
    }
}
