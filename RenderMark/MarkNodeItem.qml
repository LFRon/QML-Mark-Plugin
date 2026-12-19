pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief List item renderer (normal bullet/number and GFM task items).
 *
 * Shows a fixed-width marker column so ordered numbers stay aligned, supports
 * nested bullet glyphs (• / ◦ / ▪), ordered-list delimiters, and renders both
 * the number and checkbox for ordered task lists.
 */
Row {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark
    readonly property var astStyle: renderMark.style
    property real availableWidth: -1
    readonly property real layoutWidth: root.availableWidth > 0
        ? root.availableWidth
        : (root.renderMark && root.renderMark.wrapContent ? root.renderMark.width : -1)
    readonly property bool wraps: root.renderMark && root.renderMark.wrapContent
        && root.layoutWidth > 0

    readonly property bool isTasklist: node.isTasklist
    readonly property bool isChecked: node.tasklistChecked
    readonly property bool isOrderedList: node.inList && node.listOrdered

    readonly property string orderedMarker: {
        if (!root.isOrderedList)
            return ""
        let start = root.node.listStart >= 0 ? root.node.listStart : 1
        return (start + root.node.indexInParent) + (root.node.listDelimiter || ".")
    }

    readonly property string bulletMarker: {
        var bullets = ["•", "◦", "▪"]
        let depth = Math.max(0, root.node.listDepth - 1)
        return bullets[depth % bullets.length]
    }

    readonly property real markerTextWidth: {
        if (root.isTasklist && !root.isOrderedList)
            return 16
        return Math.max(16, markerMetrics.advanceWidth(root.isOrderedList
                                                       ? root.orderedMarker
                                                       : root.bulletMarker))
    }

    readonly property real markerColumnWidth: {
        if (root.isTasklist && root.isOrderedList)
            return markerTextWidth + 4 + 16
        return markerTextWidth
    }

    FontMetrics {
        id: markerMetrics
        font.pixelSize: root.astStyle.itemStyle.fontSize
    }

    spacing: root.astStyle.itemStyle.bulletRightMargin
    width: root.wraps ? root.layoutWidth : marker.width + spacing + contentColumn.width
    height: Math.max(marker.height, contentColumn.height)

    Item {
        id: marker
        width: root.markerColumnWidth
        height: Math.max(18, contentColumn.height)

        Row {
            id: markerRow
            spacing: 4

            Text {
                id: markerText
                visible: !root.isTasklist || root.isOrderedList
                text: root.isOrderedList ? root.orderedMarker : root.bulletMarker
                color: root.astStyle.itemStyle.color
                font.pixelSize: root.astStyle.itemStyle.fontSize
                width: root.markerTextWidth
                horizontalAlignment: root.isOrderedList ? Text.AlignRight : Text.AlignLeft
            }

            Rectangle {
                id: checkbox
                visible: root.isTasklist
                width: 16
                height: 16
                radius: 3
                y: 1
                color: root.isChecked ? root.astStyle.linkStyle.color : "transparent"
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

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (root.renderMark.activateTasklist)
                            root.renderMark.activateTasklist(root.node, !root.isChecked)
                    }
                }
            }
        }
    }

    MarkColumnNodeComponent {
        id: contentColumn
        node: root.node
        renderMark: root.renderMark
        availableWidth: root.wraps
            ? Math.max(0, root.layoutWidth - marker.width - root.spacing)
            : -1
    }
}
