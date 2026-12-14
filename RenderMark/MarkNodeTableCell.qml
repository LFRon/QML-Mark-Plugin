pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import RenderMark

/**
 * @brief Table cell renderer.
 *
 * Cell text goes through the same inline rich-text flow as paragraphs so long
 * cells wrap and inline formatting works. Column alignment is supplied by
 * MarkNodeTable from the AST's GFM alignment data.
 */
Rectangle {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark
    property bool isHeaderRow: false
    property int alignment: 0

    readonly property var astStyle: renderMark.style

    Layout.fillWidth: true
    Layout.fillHeight: true

    implicitWidth: Math.max(0, cellText.implicitWidth)
        + (root.astStyle.tableStyle.cellPadding * 2)
    implicitHeight: cellText.height
        + (root.astStyle.tableStyle.cellPadding * 2)

    color: root.isHeaderRow
        ? (root.astStyle.tableStyle.headerBg)
        : (root.astStyle.tableStyle.cellBg)
    border.color: root.astStyle.tableStyle.borderColor
    border.width: root.astStyle.tableStyle.borderWidth

    MarkInlineText {
        id: cellText
        x: root.astStyle.tableStyle.cellPadding
        y: root.astStyle.tableStyle.cellPadding
        width: Math.max(0, root.width - x * 2)
        node: root.node
        renderMark: root.renderMark
        isTableCell: true
        isHeaderCell: root.isHeaderRow
        horizontalAlignment: root.alignment === 1
            ? Text.AlignHCenter
            : (root.alignment === 2 ? Text.AlignRight : Text.AlignLeft)
    }
}
