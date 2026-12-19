pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief Bullet / ordered / task list renderer.
 *
 * Applies list-level margins and spacing from MarkStyle and delegates each
 * item to MarkNodeComponent so nodeSources / itemNodeCallback keep working.
 * Tight-list paragraphs drop their own vertical margins inside
 * MarkNodeParagraph / MarkNodeHeading.
 */
Item {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark
    readonly property var astStyle: renderMark.style

    readonly property real topMargin: astStyle.listStyle.topMargin
    readonly property real bottomMargin: astStyle.listStyle.bottomMargin
    readonly property real itemSpacing: node.listTight
        ? Math.min(astStyle.listStyle.spacing, 2)
        : astStyle.listStyle.spacing

    width: contentColumn.width
    implicitHeight: topMargin + contentColumn.height + bottomMargin
    height: implicitHeight

    Column {
        id: contentColumn
        y: root.topMargin
        spacing: root.itemSpacing

        Repeater {
            model: root.node.childModel

            MarkNodeComponent {
                renderMark: root.renderMark
            }
        }
    }
}
