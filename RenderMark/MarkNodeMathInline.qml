pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief Fallback renderer for an inline math row outside MarkInlineText.
 *
 * Paragraphs, headings and table cells route inline nodes through
 * MarkdownInlineRenderer, which embeds formulas as rich-text image resources.
 * This component keeps direct MarkNodeComponent dispatch complete.
 */
Item {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark
    readonly property var astStyle: renderMark.style
    readonly property string formula: node.content

    width: mathItem.implicitWidth
    implicitWidth: mathItem.implicitWidth
    implicitHeight: mathItem.implicitHeight
    height: implicitHeight

    MathTextItem {
        id: mathItem
        latex: root.formula
        fontSize: Math.round(root.astStyle.baseFontSize)
        color: root.astStyle.textColor
        padding: 2
    }
}
