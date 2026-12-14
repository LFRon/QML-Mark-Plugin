pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import RenderMark

/**
 * @brief 文本节点（text）渲染组件
 *
 * 样式依赖模型行上的继承态 role（bold / italic / underline / strikeout /
 * headingLevel / colorKind），无需回溯父节点链。
 */
Label {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark
    readonly property var astStyle: renderMark.style

    text: root.node.content

    Binding on color {
        value: {
            switch (root.node.colorKind) {
            case "link":          return root.astStyle.linkStyle.color
            case "strong":        return root.astStyle.strongStyle.color
            case "emph":          return root.astStyle.emphasisStyle.color
            case "code":          return root.astStyle.codeStyle.color
            case "strikethrough": return root.astStyle.strikethroughStyle.color
            default:              return root.astStyle.textStyle.color
            }
        }
    }

    Binding on font.pixelSize {
        value: {
            switch (root.node.headingLevel) {
            case 1: return root.astStyle.headingStyle.h1Size
            case 2: return root.astStyle.headingStyle.h2Size
            case 3: return root.astStyle.headingStyle.h3Size
            case 4: return root.astStyle.headingStyle.h4Size
            case 5: return root.astStyle.headingStyle.h5Size
            case 6: return root.astStyle.headingStyle.h6Size
            }
            return root.astStyle.textStyle.fontSize
        }
    }

    font.bold: root.node.bold && root.astStyle.strongStyle.bold

    font.italic: root.node.italic && root.astStyle.emphasisStyle.italic

    font.underline: root.node.underline && root.astStyle.linkStyle.underline

    font.strikeout: root.node.strikeout && root.astStyle.strikethroughStyle.strikeout
}
