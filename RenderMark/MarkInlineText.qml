pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief Rich-text renderer for one Markdown inline container.
 *
 * The actual inline model traversal and safe HTML emission live in C++
 * (MarkdownInlineRenderer). That renderer also injects image and inline-math
 * resources into this TextEdit's QTextDocument, so mixed text/image
 * paragraphs, linked images, multiple images, footnotes and $...$ formulas
 * all flow correctly inside one selectable rich-text block.
 */
TextEdit {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark

    /** 0 = paragraph/table cell; 1..6 = heading level. */
    property int headingLevel: 0

    /** Table cells use the paragraph style and may be bold in the header. */
    property bool isTableCell: false
    property bool isHeaderCell: false

    /** Table cells wrap inside their measured column width. */
    property bool wrapLines: false

    /** Width available from the enclosing block when wrapContent is enabled. */
    property real availableWidth: -1

    readonly property var astStyle: renderMark.style
    readonly property bool wrapToHost: renderMark ? renderMark.wrapContent : false
    readonly property real resolvedLineHeight: {
        if (headingLevel > 0)
            return astStyle.headingStyle.lineHeight
        if (isTableCell)
            return astStyle.tableStyle.lineHeight
        return astStyle.paragraphStyle.lineHeight
    }

    function escapeHtml(value) {
        var text = value === undefined || value === null ? "" : String(value)
        return text
            .replace(/&/g, "&amp;")
            .replace(/</g, "&lt;")
            .replace(/>/g, "&gt;")
            .replace(/"/g, "&quot;")
            .replace(/'/g, "&#39;")
    }

    readonly property int effectiveFontSize: {
        if (headingLevel >= 1 && headingLevel <= 6) {
            switch (headingLevel) {
            case 1: return astStyle.headingStyle.h1Size
            case 2: return astStyle.headingStyle.h2Size
            case 3: return astStyle.headingStyle.h3Size
            case 4: return astStyle.headingStyle.h4Size
            case 5: return astStyle.headingStyle.h5Size
            case 6: return astStyle.headingStyle.h6Size
            }
        }
        if (isTableCell && astStyle.tableStyle.fontSize > 0)
            return astStyle.tableStyle.fontSize
        return astStyle.paragraphStyle.fontSize
    }

    readOnly: true
    selectByMouse: true
    persistentSelection: true
    cursorVisible: false
    activeFocusOnPress: false
    textFormat: TextEdit.RichText
    wrapMode: (wrapLines || wrapToHost) ? TextEdit.Wrap : TextEdit.NoWrap
    textMargin: 0
    padding: 0
    leftPadding: 0
    rightPadding: 0
    topPadding: 0
    bottomPadding: 0

    width: wrapToHost && availableWidth > 0 ? availableWidth : implicitWidth
    height: contentHeight

    color: headingLevel > 0 ? astStyle.headingStyle.color : astStyle.paragraphStyle.color
    font.pixelSize: effectiveFontSize
    font.bold: headingLevel > 0 || isHeaderCell

    MarkdownInlineRenderer {
        id: inlineRenderer
        node: root.node
        renderMark: root.renderMark
        textDocument: root.textDocument
        headingLevel: root.headingLevel
        isTableCell: root.isTableCell
        isHeaderCell: root.isHeaderCell
        availableWidth: (root.wrapToHost || root.wrapLines) ? root.width : 0
        styleConfig: root.renderMark.inlineStyleConfig()
    }

    text: inlineRenderer.html

    function applyLineSpacing() {
        if (!inlineRenderer)
            return
        inlineRenderer.applyLineHeight(resolvedLineHeight > 0 ? resolvedLineHeight : 1.0)
    }

    onTextChanged: Qt.callLater(applyLineSpacing)
    onResolvedLineHeightChanged: Qt.callLater(applyLineSpacing)
    Component.onCompleted: Qt.callLater(applyLineSpacing)

    onLinkActivated: function(link) {
        if (link.indexOf("footnote://") === 0) {
            var index = parseInt(link.substring("footnote://".length))
            if (!isNaN(index) && root.renderMark.activateFootnote)
                root.renderMark.activateFootnote(index, root.node)
            return
        }
        if (link.indexOf("markdown-image-click://") === 0) {
            var raw = link.substring("markdown-image-click://".length)
            try {
                raw = decodeURIComponent(raw)
            } catch (error) {
            }
            if (root.renderMark.activateImage)
                root.renderMark.activateImage(raw, root.node)
            return
        }
        if (root.renderMark.activateLink)
            root.renderMark.activateLink(link, root.node)
        else
            root.renderMark.openLink(link)
    }
}
