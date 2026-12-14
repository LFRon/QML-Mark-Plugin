import QtQuick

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

    property var node: null
    property var renderMark: null

    readonly property var astStyle: renderMark ? renderMark.style : null
    readonly property string soleMathFormula: root.node ? root.node.soleMathFormula : ""
    readonly property string soleImageUrl: root.node ? root.node.soleImageUrl : ""

    function init(nodeData, rm) {
        node = nodeData
        renderMark = rm
    }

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
            MarkNodeMathBlock {}
        }
        onLoaded: {
            item.node = Qt.binding(() => root.node)
            item.renderMark = Qt.binding(() => root.renderMark)
            item.formula = Qt.binding(() => root.soleMathFormula)
        }
    }

    Loader {
        id: imageLoader
        active: root.soleImageUrl !== ""
        sourceComponent: Component {
            MarkNodeImage {}
        }
        onLoaded: {
            item.node = Qt.binding(() => ({ url: root.soleImageUrl }))
            item.renderMark = Qt.binding(() => root.renderMark)
        }
    }
}
