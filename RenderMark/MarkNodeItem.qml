pragma ComponentBehavior: Bound

import QtQuick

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

    property var node: null
    readonly property var astStyle: renderMark ? renderMark.style : null
    readonly property var cache: renderMark ? renderMark.compCache : null
    property var renderMark: null

    readonly property bool isTasklist: node ? node.isTasklist : false
    readonly property bool isChecked: node ? node.tasklistChecked : false

    // Item index inside the parent list, provided by the model row.
    property int _itemIndex: root.node ? root.node.indexInParent : 0

    function init(nodeData, rm) {
        node = nodeData
        renderMark = rm
    }

    spacing: root.astStyle ? root.astStyle.itemStyle.bulletRightMargin : 8
    width: parent ? parent.width : implicitWidth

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
                if (!root.node || !root.node.inList)
                    return "•"
                if (root.node.listOrdered)
                    return (root._itemIndex + root.node.listStart) + "."
                return "•"
            }
            color: root.astStyle ? root.astStyle.itemStyle.color : "#1a1a2e"
            font.pixelSize: root.astStyle ? root.astStyle.itemStyle.fontSize : 14
            y: root.isTasklist ? 0 : 0
        }

        Rectangle {
            id: checkbox
            visible: root.isTasklist
            width: 16
            height: 16
            radius: 3
            color: root.isChecked
                ? (root.astStyle ? root.astStyle.linkStyle.color : "#2563eb")
                : "transparent"
            border.width: 1
            border.color: root.astStyle ? root.astStyle.itemStyle.color : "#1a1a2e"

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
        width: Math.max(0, root.width - marker.width - root.spacing)
        node: root.node
        renderMark: root.renderMark
    }
}
