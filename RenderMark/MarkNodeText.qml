pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

/**
 * @brief 文本节点（text）渲染组件
 *
 * 样式依赖模型行上的继承态 role（bold / italic / underline / strikeout /
 * headingLevel / colorKind），无需回溯父节点链。
 */
Label {
    id: root

    property var node: null
    property var renderMark: null
    readonly property var astStyle: renderMark ? renderMark.style : null

    function init(nodeData, rm) {
        node = nodeData;
        renderMark = rm;
    }

    Binding on text {
        value: root.node ? root.node.content : ""
        when: root.node !== null
    }

    Binding on color {
        value: {
            if (!root.node || !root.astStyle)
                return "black"
            switch (root.node.colorKind) {
            case "link":          return root.astStyle.linkStyle.color
            case "strong":        return root.astStyle.strongStyle.color
            case "emph":          return root.astStyle.emphasisStyle.color
            case "code":          return root.astStyle.codeStyle.color
            case "strikethrough": return root.astStyle.strikethroughStyle.color
            default:              return root.astStyle.textStyle.color
            }
        }
        when: root.node !== null && root.astStyle !== null
    }

    Binding on font.pixelSize {
        value: {
            if (!root.node || !root.astStyle)
                return 14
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
        when: root.node !== null && root.astStyle !== null
    }

    Binding on font.bold {
        value: root.node && root.astStyle ? root.node.bold && root.astStyle.strongStyle.bold : false
        when: root.node !== null && root.astStyle !== null
    }

    Binding on font.italic {
        value: root.node && root.astStyle
            ? root.node.italic && root.astStyle.emphasisStyle.italic : false
        when: root.node !== null && root.astStyle !== null
    }

    Binding on font.underline {
        value: root.node && root.astStyle
            ? root.node.underline && root.astStyle.linkStyle.underline : false
        when: root.node !== null && root.astStyle !== null
    }

    Binding on font.strikeout {
        value: root.node && root.astStyle
            ? root.node.strikeout && root.astStyle.strikethroughStyle.strikeout : false
        when: root.node !== null && root.astStyle !== null
    }
}
