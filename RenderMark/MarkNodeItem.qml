pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief List item renderer (normal bullet/number and GFM task items).
 *
 * cmark-gfm exposes task items as a "tasklist" node with a checked flag.
 * Earlier builds only handled "item", so task items fell through to the
 * unknown-node renderer. Render both node types here and show a native
 * checkbox for task items.
 */
Row {
    id: root

    required property markNodeRow node
    readonly property var astStyle: renderMark.style
    required property MarkRenderHost renderMark

    readonly property bool isTasklist: node.isTasklist
    readonly property bool isChecked: node.tasklistChecked

    // Item index inside the parent list, provided by the model row.
    property int _itemIndex: root.node.indexInParent

    spacing: root.astStyle.itemStyle.bulletRightMargin

    // Marker: checkbox for task items, bullet/number otherwise.
    Item {
        id: marker
        width: root.isTasklist
            ? 16
            : markerText.implicitWidth
        height: Math.max(root.isTasklist ? 16 : markerText.implicitHeight,
                         contentColumn.height)

        Text {
            id: markerText
            visible: !root.isTasklist
            text: {
                if (!root.node.inList)
                    return "•"
                if (root.node.listOrdered)
                    return (root._itemIndex + root.node.listStart) + "."
                return "•"
            }
            color: root.astStyle.itemStyle.color
            font.pixelSize: root.astStyle.itemStyle.fontSize
            y: root.isTasklist ? 0 : 0
        }

        Rectangle {
            id: checkbox
            visible: root.isTasklist
            width: 16
            height: 16
            radius: 3
            color: root.isChecked
                ? (root.astStyle.linkStyle.color)
                : "transparent"
            border.width: 1
            border.color: root.astStyle.itemStyle.color

            Text {
                anchors.centerIn: parent
                text: "✓"
                visible: root.isChecked
                color: "white"
                font.pixelSize: 12
                font.bold: true
            }
        }
    }

    // Right-hand content: paragraphs, nested lists, etc.
    MarkColumnNodeComponent {
        id: contentColumn
        node: root.node
        renderMark: root.renderMark
    }
}
