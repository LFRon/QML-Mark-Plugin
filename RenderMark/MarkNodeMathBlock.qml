pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief Display-math block rendered by MathTextItem.
 *
 * Block math is detected by MarkNodeParagraph from a paragraph whose textual
 * content is enclosed in $$...$$. The preview is centered and
 * scaled down only when it would exceed the available column width.
 */
Item {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark
    property string formula: ""

    readonly property var astStyle: renderMark.style

    width: mathItem.width
    implicitHeight: mathItem.height
    height: implicitHeight

    MathTextItem {
        id: mathItem
        latex: root.formula
        fontSize: Math.round(root.astStyle.baseFontSize * 1.25)
        color: root.astStyle.textColor
        padding: 4
        width: implicitWidth
        height: implicitHeight
    }
}
