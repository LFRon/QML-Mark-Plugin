pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief 行内 HTML（html_inline）渲染组件
 *
 * 直接显示原始文本内容。
 */
Text {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark
    readonly property var astStyle: renderMark.style
    readonly property int htmlPolicy: renderMark ? renderMark.htmlPolicy : 1
    readonly property string safeContent: htmlPolicy === 1 && renderMark
        && renderMark.sanitizeHtml
        ? renderMark.sanitizeHtml(root.node.content, renderMark.allowRemoteImages)
        : root.node.content

    text: root.safeContent

    textFormat: root.htmlPolicy === 0 ? Text.PlainText : Text.RichText
    wrapMode: renderMark && renderMark.wrapContent ? Text.Wrap : Text.NoWrap
    width: renderMark && renderMark.wrapContent ? renderMark.width : implicitWidth

    color: root.astStyle.htmlInlineStyle.color

    font.pixelSize: root.astStyle.htmlInlineStyle.fontSize

    onLinkActivated: function(link) {
        if (root.renderMark && root.renderMark.activateLink)
            root.renderMark.activateLink(link, root.node)
    }
}
