pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief 脚注定义（footnote_definition）渲染组件
 *
 * 左侧显示编号，右侧递归渲染脚注内容（可包含多段、列表、代码块等）。
 * 组件会向渲染宿主注册自身位置，供脚注引用点击时滚动定位。
 */
Item {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark
    readonly property var astStyle: renderMark.style

    readonly property int footnoteIndex: node.footnoteIndex
    readonly property string markerText: footnoteIndex > 0
        ? String(footnoteIndex) + "." : "[" + node.footnoteLabel + "]"
    readonly property real topMargin: astStyle.footnoteDefinitionStyle.topMargin !== undefined
        ? astStyle.footnoteDefinitionStyle.topMargin : 8
    readonly property real bottomMargin: astStyle.footnoteDefinitionStyle.bottomMargin !== undefined
        ? astStyle.footnoteDefinitionStyle.bottomMargin : 4

    Component.onCompleted: {
        if (renderMark && renderMark.registerFootnote)
            renderMark.registerFootnote(footnoteIndex, root)
    }
    Component.onDestruction: {
        if (renderMark && renderMark.unregisterFootnote)
            renderMark.unregisterFootnote(footnoteIndex, root)
    }

    width: contentRow.width
    implicitHeight: topMargin + separator.height + contentRow.height + bottomMargin
    height: implicitHeight

    Rectangle {
        id: separator
        y: root.topMargin
        width: root.width
        height: 1
        color: root.astStyle.tableStyle.borderColor
    }

    Row {
        id: contentRow
        y: root.topMargin + separator.height + 4
        spacing: 4

        Text {
            id: footnoteMarker
            width: Math.max(24, markerMetrics.advanceWidth(root.markerText) + 8)
            text: root.markerText
            color: root.astStyle.footnoteDefinitionStyle.color
            font.pixelSize: root.astStyle.footnoteDefinitionStyle.fontSize * 0.85
        }

        FontMetrics {
            id: markerMetrics
            font.pixelSize: root.astStyle.footnoteDefinitionStyle.fontSize
        }

        MarkColumnNodeComponent {
            id: contentColumn
            node: root.node
            renderMark: root.renderMark
        }
    }
}
