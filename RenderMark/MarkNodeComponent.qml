import QtQuick

/**
 * @brief AST 节点分发器
 *
 * 按 node.type 从 renderMark.compCache 选择组件，通过 Loader 动态加载；
 * 加载完成后统一派发节点级回调 `<type>NodeCallback`，叶子组件无需自行处理。
 */
Loader {
    id: root

    /** @brief 模型行快照（role 组装出的只读对象） */
    required property var node

    property var renderMark: null

    /** type 字符串 → RenderMark 上回调属性名的映射（缺省走 unknownNodeCallback） */
    readonly property var _typeToCallback: ({
        "document":            "documentNodeCallback",
        "paragraph":           "paragraphNodeCallback",
        "heading":             "headingNodeCallback",
        "text":                "textNodeCallback",
        "link":                "linkNodeCallback",
        "image":               "imageNodeCallback",
        "list":                "listNodeCallback",
        "item":                "itemNodeCallback",
        "tasklist":            "itemNodeCallback",
        "code_block":          "codeBlockNodeCallback",
        "code":                "codeNodeCallback",
        "block_quote":         "blockQuoteNodeCallback",
        "thematic_break":      "thematicBreakNodeCallback",
        "table":               "tableNodeCallback",
        "table_header":        "tableHeaderNodeCallback",
        "table_row":           "tableRowNodeCallback",
        "table_cell":          "tableCellNodeCallback",
        "strong":              "strongNodeCallback",
        "emph":                "emphasisNodeCallback",
        "strikethrough":       "strikethroughNodeCallback",
        "html_block":          "htmlBlockNodeCallback",
        "html_inline":         "htmlInlineNodeCallback",
        "footnote_definition": "footnoteDefinitionNodeCallback",
        "footnote_reference":  "footnoteReferenceNodeCallback",
        "softbreak":           "softbreakNodeCallback",
        "linebreak":           "linebreakNodeCallback"
    })

    /** type 字符串 → compCache 属性名的映射 */
    readonly property var _typeToComponentKey: ({
        "document":            "document",
        "paragraph":           "paragraph",
        "heading":             "heading",
        "text":                "text",
        "link":                "link",
        "image":               "image",
        "list":                "list",
        "item":                "item",
        "tasklist":            "item",
        "code_block":          "codeBlock",
        "code":                "code",
        "block_quote":         "blockQuote",
        "thematic_break":      "thematicBreak",
        "table":               "table",
        "table_header":        "tableHeader",
        "table_row":           "tableRow",
        "table_cell":          "tableCell",
        "strong":              "strong",
        "emph":                "emphasis",
        "strikethrough":       "strikethrough",
        "html_inline":         "htmlInline",
        "footnote_definition": "footnoteDefinition",
        "footnote_reference":  "footnoteReference",
        "softbreak":           "softbreak",
        "linebreak":           "linebreak"
    })

    /**
     * 统一派发节点渲染完成回调。
     * 由 onLoaded 通过 Qt.callLater 调度，保证 item / node / renderMark 已就绪。
     */
    function _dispatchCallback() {
        if (!root.renderMark || !root.node || !item)
            return
        var key = root._typeToCallback[root.node.type] || "unknownNodeCallback"
        var cb = root.renderMark[key]
        if (typeof cb === "function")
            cb(item)
    }

    sourceComponent: {
        if (!root.node || !root.renderMark)
            return null
        var cache = root.renderMark.compCache
        if (!cache)
            return null
        var key = root._typeToComponentKey[root.node.type]
        return key ? cache[key] : null
    }

    onLoaded: {
        if (item && item.init)
            item.init(root.node, root.renderMark)
        Qt.callLater(_dispatchCallback)
    }

    onNodeChanged: {
        if (item && item.init && root.node !== null)
            item.init(root.node, root.renderMark)
    }
}
