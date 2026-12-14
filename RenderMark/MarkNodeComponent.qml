import QtQuick

/**
 * @brief AST 节点分发器
 *
 * 按 node.type 从 renderMark.nodeSources 取渲染文件，通过 setSource 在创建时
 * 直接传入 node / renderMark；加载完成后派发节点级回调。
 */
Loader {
    id: root

    /** @brief 模型行快照（role 组装出的只读对象） */
    required property var node

    required property var renderMark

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

    /**
     * 统一派发节点渲染完成回调。
     * 由 onLoaded 通过 Qt.callLater 调度，保证 item / node / renderMark 已就绪。
     */
    function _dispatchCallback() {
        if (!item)
            return
        var key = root._typeToCallback[root.node.type] || "unknownNodeCallback"
        var cb = root.renderMark[key]
        if (typeof cb === "function")
            cb(item)
    }

    /** 按当前 node.type 取渲染文件，并在创建时注入属性 */
    function _load() {
        var url = root.renderMark.nodeSources[root.node.type] || ""
        if (url)
            root.setSource(url, { node: root.node, renderMark: root.renderMark })
        else
            root.setSource("")
    }

    Component.onCompleted: _load()
    onNodeChanged: _load()
    onRenderMarkChanged: _load()

    onLoaded: Qt.callLater(_dispatchCallback)
}
