pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief Table cell renderer.
 *
 * Cell text goes through the same inline rich-text flow as paragraphs so inline
 * formatting, images and formulas work. Column width is assigned by
 * MarkNodeTable; alignment and header state come from the model row.
 */
Rectangle {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark
    property bool isHeaderRow: node.isHeader
    property int alignment: node.alignment

    readonly property var astStyle: renderMark.style
    readonly property real cellPadding: astStyle.tableStyle.cellPadding

    width: implicitWidth
    height: implicitHeight
    implicitWidth: Math.max(0, cellText.implicitWidth) + cellPadding * 2
    implicitHeight: cellText.height + cellPadding * 2

    color: root.isHeaderRow ? astStyle.tableStyle.headerBg : astStyle.tableStyle.cellBg
    border.color: astStyle.tableStyle.borderColor
    border.width: astStyle.tableStyle.borderWidth

    MarkInlineText {
        id: cellText
        x: root.cellPadding
        y: root.cellPadding
        width: Math.max(0, root.width - x * 2)
        node: root.node
        renderMark: root.renderMark
        isTableCell: true
        isHeaderCell: root.isHeaderRow
        wrapLines: true
        horizontalAlignment: root.alignment === 1
            ? Text.AlignHCenter
            : (root.alignment === 2 ? Text.AlignRight : Text.AlignLeft)
    }
}
