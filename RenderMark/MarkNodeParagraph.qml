import QtQuick
import RenderMark

/**
 * @brief Paragraph renderer.
 *
 * A paragraph is normally one inline text flow. When the paragraph contains
 * only an image (the common Markdown image-block form), use the native Image
 * component instead; QML rich text cannot load arbitrary file:// images. Mixed
 * text/image paragraphs keep the inline form and show the image as a link
 * placeholder.
 */
Item {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark

    readonly property var astStyle: renderMark.style
    readonly property string soleMathFormula: root.node.soleMathFormula
    readonly property string soleImageUrl: root.node.soleImageUrl

    width: root.soleMathFormula !== ""
        ? mathLoader.width
        : (root.soleImageUrl !== "" ? imageLoader.width : inlineItem.width)
    implicitHeight: root.soleMathFormula !== ""
        ? mathLoader.height
        : (root.soleImageUrl !== "" ? imageLoader.height : inlineItem.height)
    height: implicitHeight

    MarkInlineText {
        id: inlineItem
        visible: root.soleMathFormula === "" && root.soleImageUrl === ""
        node: root.node
        renderMark: root.renderMark
    }

    Loader {
        id: mathLoader
        active: root.soleMathFormula !== ""
        sourceComponent: Component {
            MarkNodeMathBlock {
                node: root.node
                renderMark: root.renderMark
                formula: root.soleMathFormula
            }
        }
    }

    Loader {
        id: imageLoader
        active: root.soleImageUrl !== ""
        sourceComponent: Component {
            MarkNodeImage {
                node: ({ url: root.soleImageUrl })
                renderMark: root.renderMark
            }
        }
    }
}
