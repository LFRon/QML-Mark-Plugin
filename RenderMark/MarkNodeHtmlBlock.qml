pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief HTML block renderer with a configurable safety policy.
 *
 * Policy 0 (Escape, default): show the original markup as visible plain text.
 * Policy 1 (SafeSubset): sanitize to the rich-text whitelist and render it.
 * Policy 2 (Raw): pass raw HTML to Qt rich text (scripts still never execute).
 */
Item {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark
    readonly property var astStyle: renderMark.style
    readonly property int htmlPolicy: renderMark ? renderMark.htmlPolicy : 0
    readonly property string rawContent: node.content
    readonly property string sanitizedContent: htmlPolicy === 1 && renderMark
        && renderMark.sanitizeHtml ? renderMark.sanitizeHtml(rawContent) : rawContent

    readonly property real topMargin: astStyle.htmlBlockStyle.topMargin !== undefined
        ? astStyle.htmlBlockStyle.topMargin : 0
    readonly property real bottomMargin: astStyle.htmlBlockStyle.bottomMargin !== undefined
        ? astStyle.htmlBlockStyle.bottomMargin : 8

    width: contentText.implicitWidth
    implicitHeight: topMargin + contentText.implicitHeight + bottomMargin
    height: implicitHeight

    Text {
        id: contentText
        y: root.topMargin
        width: implicitWidth
        height: implicitHeight
        text: root.htmlPolicy === 1 ? root.sanitizedContent : root.rawContent
        textFormat: root.htmlPolicy === 0 ? Text.PlainText : Text.RichText
        wrapMode: Text.NoWrap
        color: root.astStyle.htmlBlockStyle.color
        font.pixelSize: root.astStyle.htmlBlockStyle.fontSize
    }
}
