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
    property real availableWidth: -1

    readonly property var astStyle: renderMark.style
    readonly property bool wraps: renderMark && renderMark.wrapContent
        && root.availableWidth > 0
    readonly property real topMargin: astStyle.mathBlockStyle.topMargin
    readonly property real bottomMargin: astStyle.mathBlockStyle.bottomMargin
    readonly property bool centered: renderMark !== null
        && root.node.blockQuoteDepth === 0 && !root.node.inList

    readonly property real fittedWidth: {
        if (!root.wraps || mathItem.implicitWidth <= 0)
            return mathItem.implicitWidth
        return Math.min(mathItem.implicitWidth, root.availableWidth)
    }
    width: root.wraps
        ? (root.centered ? root.availableWidth : root.fittedWidth)
        : (root.centered ? Math.max(mathItem.implicitWidth, renderMark.width)
                         : mathItem.width)
    implicitHeight: topMargin + mathItem.height + bottomMargin
    height: implicitHeight

    MathTextItem {
        id: mathItem
        x: root.centered
            ? Math.max(0, (root.width - (root.wraps ? root.fittedWidth : implicitWidth)) / 2)
            : 0
        y: root.topMargin
        latex: root.formula
        fontSize: Math.round(root.astStyle.baseFontSize * 1.25)
        color: root.astStyle.textColor
        padding: 4
        width: root.wraps ? root.fittedWidth : implicitWidth
        height: {
            if (root.wraps && implicitWidth > 0 && root.fittedWidth < implicitWidth)
                return implicitHeight * root.fittedWidth / implicitWidth
            return implicitHeight
        }
    }
}
