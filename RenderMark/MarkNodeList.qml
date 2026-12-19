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
    property real availableWidth: -1
    readonly property real layoutWidth: root.availableWidth > 0
        ? root.availableWidth
        : (root.renderMark && root.renderMark.wrapContent ? root.renderMark.width : -1)
    readonly property bool wraps: root.renderMark && root.renderMark.wrapContent
        && root.layoutWidth > 0

    readonly property real topMargin: astStyle.listStyle.topMargin
    readonly property real bottomMargin: astStyle.listStyle.bottomMargin
    readonly property real itemSpacing: node.listTight
        ? Math.min(astStyle.listStyle.spacing, 2)
        : astStyle.listStyle.spacing

    width: root.wraps ? root.layoutWidth : contentColumn.width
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
                availableWidth: root.wraps ? root.layoutWidth : -1
            }
        }
    }
}
