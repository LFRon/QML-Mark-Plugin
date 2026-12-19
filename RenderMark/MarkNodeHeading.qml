pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief Heading renderer.
 *
 * Heading text is an inline flow just like a paragraph; reuse the rich-text
 * renderer so links, emphasis, code and wrapping behave consistently. A thin
 * wrapper applies heading margins from MarkStyle.
 */
Item {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark
    readonly property var astStyle: renderMark.style
    readonly property int headingLevel: node.level > 0 ? node.level : 1
    readonly property real topMargin: node.inTightList ? 0 : astStyle.headingStyle.topMargin
    readonly property real bottomMargin: node.inTightList ? 0 : astStyle.headingStyle.bottomMargin

    width: inlineHeading.width
    implicitHeight: topMargin + inlineHeading.height + bottomMargin
    height: implicitHeight

    MarkInlineText {
        id: inlineHeading
        y: root.topMargin
        node: root.node
        renderMark: root.renderMark
        headingLevel: root.headingLevel
    }
}
