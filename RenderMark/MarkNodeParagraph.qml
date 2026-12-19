pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief Paragraph renderer.
 *
 * A paragraph is normally one inline text flow. When the paragraph contains
 * only an image (the common Markdown image-block form) or only a display
 * formula, use the block-level image/math component instead. Tight-list
 * paragraphs suppress their vertical margins.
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
    readonly property string soleMathFormula: root.node.soleMathFormula
    readonly property string soleImageUrl: root.node.soleImageUrl
    readonly property real topMargin: root.node.inTightList ? 0 : astStyle.paragraphStyle.topMargin
    readonly property real bottomMargin: root.node.inTightList ? 0 : astStyle.paragraphStyle.bottomMargin

    readonly property Item contentItem: root.soleMathFormula !== ""
        ? mathLoader.item : (root.soleImageUrl !== "" ? imageLoader.item : inlineItem)

    width: root.wraps ? root.layoutWidth : (contentItem ? contentItem.width : 0)
    implicitHeight: topMargin + (contentItem ? contentItem.height : 0) + bottomMargin
    height: implicitHeight

    MarkInlineText {
        id: inlineItem
        visible: root.soleMathFormula === "" && root.soleImageUrl === ""
        y: root.topMargin
        node: root.node
        renderMark: root.renderMark
        availableWidth: root.wraps ? root.layoutWidth : -1
    }

    Loader {
        id: mathLoader
        active: root.soleMathFormula !== ""
        y: root.topMargin
        sourceComponent: Component {
            MarkNodeMathBlock {
                node: root.node
                renderMark: root.renderMark
                formula: root.soleMathFormula
                availableWidth: root.wraps ? root.layoutWidth : -1
            }
        }
    }

    Loader {
        id: imageLoader
        active: root.soleImageUrl !== ""
        y: root.topMargin
        sourceComponent: Component {
            MarkNodeImage {
                node: ({ type: "image", url: root.soleImageUrl,
                         plainText: root.node.plainText })
                renderMark: root.renderMark
                availableWidth: root.wraps ? root.layoutWidth : -1
            }
        }
    }
}
