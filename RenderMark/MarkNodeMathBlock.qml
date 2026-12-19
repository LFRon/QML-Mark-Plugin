pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief Display-math block rendered by MathTextItem.
 *
 * Block math is detected by MarkNodeParagraph from a paragraph whose textual
 * content is enclosed in $$...$$. The preview is scaled down only when it
 * would exceed the available width.
 */
Item {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark
    property string formula: root.node.soleMathFormula !== "" ? root.node.soleMathFormula : root.node.content

    readonly property var astStyle: renderMark.style
    readonly property real topMargin: astStyle.mathBlockStyle.topMargin
    readonly property real bottomMargin: astStyle.mathBlockStyle.bottomMargin
    readonly property bool centered: renderMark !== null
        && root.node.blockQuoteDepth === 0 && !root.node.inList

    width: root.centered ? Math.max(mathItem.implicitWidth, renderMark.width)
                         : mathItem.width
    implicitHeight: topMargin + mathItem.height + bottomMargin
    height: implicitHeight

    MathTextItem {
        id: mathItem
        x: root.centered ? Math.max(0, (root.width - implicitWidth) / 2) : 0
        y: root.topMargin
        latex: root.formula
        fontSize: Math.round(root.astStyle.baseFontSize * 1.25)
        color: root.astStyle.textColor
        padding: 4
        width: implicitWidth
        height: implicitHeight
    }
}
