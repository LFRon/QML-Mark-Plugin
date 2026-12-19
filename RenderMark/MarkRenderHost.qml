import QtQuick
import RenderMark

/**
 * @brief 渲染宿主契约：样式、链接策略与节点组件文件映射
 *
 * 节点组件只依赖这里的成员。单独成类型是为了让它们能把 renderMark 声明为
 * 具体类型：节点组件若直接引用 RenderMark，会与 RenderMark 内部实例化的分发器
 * 形成 QML 文件类型环，加载时整个模块会报 Type unavailable。
 */
Flickable {
    id: root

    /** @brief 源文件所在目录的 URL，用于解析图片等相对路径 */
    property url baseUrl: ""

    /** @brief 是否把软换行解析为硬换行 */
    property bool hardBreaks: false

    /**
     * @brief Wrap block and inline content to the host width.
     *
     * The default document-viewer behaviour lets long lines expand and pan
     * horizontally. Chat surfaces set this to true so paragraphs, headings,
     * quotes and lists wrap inside the transcript column.
     */
    property bool wrapContent: false

    /** @brief Allow http(s) images. Disable on surfaces that must stay offline. */
    property bool allowRemoteImages: true

    /** @brief 段落内软换行是否显示为可见换行（默认 false，按空格处理） */
    property bool preserveSoftBreaks: false

    /** @brief 链接点击后是否默认交给桌面浏览器打开（http/https/mailto） */
    property bool openLinksExternally: true

    /**
     * @brief HTML policy.
     *
     * 0 = escape all markup, 1 = sanitized rich-text subset (default, matching
     * CommonMark raw HTML while stripping active content), 2 = raw rich text.
     */
    property int htmlPolicy: 1
    readonly property int htmlPolicyEscape: 0
    readonly property int htmlPolicySafeSubset: 1
    readonly property int htmlPolicyRaw: 2

    /**
     * @brief 行内节点钩子：{ type: function(node, defaultHtml) => html }
     *
     * 可用键：text / strong / emphasis / strikethrough / code / link / image /
     * htmlInline / footnoteReference / mathInline / mathBlock / softbreak /
     * linebreak。返回字符串会替换默认片段，返回 undefined 则保留默认。
     */
    property var inlineHooks: ({})

    /** @brief 当前脚注定义 item 映射（index -> QML item） */
    property var _footnoteMap: ({})

    MarkdownResourceResolver {
        id: _resourceResolver
    }

    /** @brief 渲染区域背景色 */
    property color bgColor: "#f4f9ff"

    /** @brief 基础字体大小 */
    property int baseFontSize: 14

    /** @brief 暴露样式对象 */
    property alias style: markStyle

    /** @brief 样式对象，统一传递给所有子组件（QtObject 支持属性变更通知） */
    QtObject {
        id: markStyle

        // -------------------------------------------------------------------
        // 全局回退
        // -------------------------------------------------------------------
        property color textColor: "#1a1a2e"
        property int   baseFontSize: root.baseFontSize

        // -------------------------------------------------------------------
        // 行内节点样式
        // -------------------------------------------------------------------
        property QtObject textStyle: QtObject {
            property color color: markStyle.textColor
            property int   fontSize: markStyle.baseFontSize
            property real  lineHeight: 1.0
        }

        property QtObject linkStyle: QtObject {
            property color color: "#2563eb"
            property int   fontSize: markStyle.baseFontSize
            property bool  underline: true
        }

        property QtObject codeStyle: QtObject {
            property color color: markStyle.textColor
            property int   fontSize: markStyle.baseFontSize
            property color background: "#f1f5f9"
            property real  radius: 3
            property int   hPadding: 4
            property int   vPadding: 1
            property string fontFamily: "monospace"
        }

        property QtObject strongStyle: QtObject {
            property color color: markStyle.textColor
            property int   fontSize: markStyle.baseFontSize
            property bool  bold: true
        }

        property QtObject emphasisStyle: QtObject {
            property color color: markStyle.textColor
            property int   fontSize: markStyle.baseFontSize
            property bool  italic: true
        }

        property QtObject strikethroughStyle: QtObject {
            property color color: markStyle.textColor
            property int   fontSize: markStyle.baseFontSize
            property bool  strikeout: true
        }

        property QtObject imageStyle: QtObject {
            property real  maxWidth: -1
            property real  maxHeight: -1
            property real  radius: 0
            property color placeholderBg: "#f1f5f9"
            property color placeholderBorderColor: "#e2e8f0"
            property color placeholderTextColor: markStyle.textColor
            property int   placeholderFontSize: markStyle.baseFontSize
        }

        property QtObject footnoteReferenceStyle: QtObject {
            property color color: markStyle.textColor
            property int   fontSize: markStyle.baseFontSize
        }

        // -------------------------------------------------------------------
        // 块级节点样式
        // -------------------------------------------------------------------
        property QtObject paragraphStyle: QtObject {
            property color color: markStyle.textColor
            property int   fontSize: markStyle.baseFontSize
            property real  lineHeight: 1.0
            property color background: "transparent"
            property int   topMargin: 0
            property int   bottomMargin: 8
        }

        property QtObject headingStyle: QtObject {
            property color color: markStyle.textColor
            property real  lineHeight: 1.0
            property color background: "transparent"
            property int   h1Size: markStyle.baseFontSize * 2.0
            property int   h2Size: markStyle.baseFontSize * 1.75
            property int   h3Size: markStyle.baseFontSize * 1.5
            property int   h4Size: markStyle.baseFontSize * 1.25
            property int   h5Size: markStyle.baseFontSize * 1.125
            property int   h6Size: markStyle.baseFontSize * 1.0
            property int   topMargin: 16
            property int   bottomMargin: 8
        }

        property QtObject codeBlockStyle: QtObject {
            property color color: markStyle.textColor
            property int   fontSize: markStyle.baseFontSize
            property real  lineHeight: 1.0
            property color background: "#f8fafc"
            property color langLabelColor: markStyle.textColor
            property color langLabelBackground: Qt.rgba(0, 0, 0, 0.05)
            property real  radius: 4
            property int   padding: 12
            property int   topMargin: 8
            property int   bottomMargin: 8
            property string fontFamily: "monospace"
        }

        property QtObject blockQuoteStyle: QtObject {
            property color color: markStyle.textColor
            property int   fontSize: markStyle.baseFontSize
            property color background: "#f8fafc"
            property color borderColor: "#3b82f6"
            property int   borderWidth: 4
            property real  radius: 4
            property int   leftPadding: 12
            property int   topMargin: 8
            property int   bottomMargin: 8
        }

        property QtObject listStyle: QtObject {
            property color color: markStyle.textColor
            property int   fontSize: markStyle.baseFontSize
            property color background: "transparent"
            property int   topMargin: 8
            property int   bottomMargin: 8
            property int   spacing: 4
        }

        property QtObject itemStyle: QtObject {
            property color color: markStyle.textColor
            property int   fontSize: markStyle.baseFontSize
            property color background: "transparent"
            property int   spacing: 2
            property int   bulletRightMargin: 8
        }

        property QtObject tableStyle: QtObject {
            property color borderColor: "#e2e8f0"
            property int   borderWidth: 1
            property real  lineHeight: 1.0
            property int   fontSize: markStyle.baseFontSize
            property color headerBg: "#f8fafc"
            property color cellBg: "transparent"
            property int   cellPadding: 8
            property int   topMargin: 8
            property int   bottomMargin: 8
            property real  maxColumnWidth: 360
        }

        property QtObject thematicBreakStyle: QtObject {
            property color color: "#e2e8f0"
            property int   height: 2
            property int   topMargin: 16
            property int   bottomMargin: 16
        }

        // -------------------------------------------------------------------
        // 其他节点样式
        // -------------------------------------------------------------------
        property QtObject documentStyle: QtObject {
            property color background: "transparent"
            property int   padding: 0
        }

        property QtObject htmlBlockStyle: QtObject {
            property color color: markStyle.textColor
            property int   fontSize: markStyle.baseFontSize
            property int   topMargin: 0
            property int   bottomMargin: 8
        }

        property QtObject htmlInlineStyle: QtObject {
            property color color: markStyle.textColor
            property int   fontSize: markStyle.baseFontSize
        }

        property QtObject footnoteDefinitionStyle: QtObject {
            property color color: markStyle.textColor
            property int   fontSize: markStyle.baseFontSize
            property int   topMargin: 8
            property int   bottomMargin: 4
        }

        property QtObject mathBlockStyle: QtObject {
            property int topMargin: 4
            property int bottomMargin: 8
        }

        property QtObject softbreakStyle: QtObject { }
        property QtObject linebreakStyle: QtObject { }
        property QtObject unknownStyle: QtObject {
            property color color: markStyle.textColor
            property int   fontSize: markStyle.baseFontSize
        }
    }

    /**
     * @brief 节点类型 → 渲染组件文件
     *
     * Loader 在创建节点时按 type 取这里的文件并用 setSource 传入属性。
     * 外部可整体替换或改写某一项来定制渲染：
     *   renderMark.nodeSources.code_block = "MyCodeBlock.qml"
     * 相对路径以 MarkNodeComponent.qml 所在目录为基准，外部文件建议用绝对 URL。
     */
    property var nodeSources: ({
        "document":            "MarkNodeDocument.qml",
        "paragraph":           "MarkNodeParagraph.qml",
        "heading":             "MarkNodeHeading.qml",
        "text":                "MarkNodeText.qml",
        "link":                "MarkNodeLink.qml",
        "image":               "MarkNodeImage.qml",
        "list":                "MarkNodeList.qml",
        "item":                "MarkNodeItem.qml",
        "tasklist":            "MarkNodeItem.qml",
        "code_block":          "MarkNodeCodeBlock.qml",
        "code":                "MarkNodeCode.qml",
        "block_quote":         "MarkNodeBlockQuote.qml",
        "thematic_break":      "MarkNodeThematicBreak.qml",
        "table":               "MarkNodeTable.qml",
        "table_header":        "MarkRowNodeComponent.qml",
        "table_row":           "MarkRowNodeComponent.qml",
        "table_cell":          "MarkNodeTableCell.qml",
        "strong":              "MarkNodeStrong.qml",
        "emph":                "MarkNodeEmphasis.qml",
        "strikethrough":       "MarkNodeStrikethrough.qml",
        "html_block":          "MarkNodeHtmlBlock.qml",
        "mermaid_block":       "MarkNodeMermaidBlock.qml",
        "html_inline":         "MarkNodeHtmlInline.qml",
        "footnote_definition": "MarkNodeFootnoteDefinition.qml",
        "footnote_reference":  "MarkNodeFootnoteReference.qml",
        "softbreak":           "MarkNodeSoftbreak.qml",
        "linebreak":           "MarkNodeLinebreak.qml",
        "math_inline":         "MarkNodeMathInline.qml",
        "math_block":          "MarkNodeMathBlock.qml",
        "unknown":             "MarkNodeUnknown.qml"
    })

    // -----------------------------------------------------------------------
    // 节点渲染回调与交互信号
    // -----------------------------------------------------------------------

    signal linkActivated(var node, string url)
    signal imageClicked(var node, string url)
    signal footnoteActivated(int index, var node)
    signal tasklistToggled(var node, bool checked)

    property var documentNodeCallback: null
    property var paragraphNodeCallback: null
    property var headingNodeCallback: null
    property var textNodeCallback: null
    property var linkNodeCallback: null
    property var imageNodeCallback: null
    property var listNodeCallback: null
    property var itemNodeCallback: null
    property var codeBlockNodeCallback: null
    property var codeNodeCallback: null
    property var blockQuoteNodeCallback: null
    property var thematicBreakNodeCallback: null
    property var tableNodeCallback: null
    property var tableHeaderNodeCallback: null
    property var tableRowNodeCallback: null
    property var tableCellNodeCallback: null
    property var strongNodeCallback: null
    property var emphasisNodeCallback: null
    property var strikethroughNodeCallback: null
    property var htmlBlockNodeCallback: null
    property var mermaidBlockNodeCallback: null
    property var htmlInlineNodeCallback: null
    property var footnoteDefinitionNodeCallback: null
    property var footnoteReferenceNodeCallback: null
    property var softbreakNodeCallback: null
    property var linebreakNodeCallback: null
    property var mathInlineNodeCallback: null
    property var mathBlockNodeCallback: null
    property var unknownNodeCallback: null

    /** @brief 供 C++ MarkdownInlineRenderer 使用的行内样式快照 */
    function inlineStyleConfig() {
        var s = markStyle
        return {
            textColor: String(s.textStyle.color),
            baseFontSize: s.baseFontSize,
            paragraphFontSize: s.paragraphStyle.fontSize,
            linkColor: String(s.linkStyle.color),
            linkUnderline: s.linkStyle.underline,
            codeColor: String(s.codeStyle.color),
            codeBackground: String(s.codeStyle.background),
            codeFontFamily: s.codeStyle.fontFamily,
            strongColor: String(s.strongStyle.color),
            strongBold: s.strongStyle.bold,
            emphasisColor: String(s.emphasisStyle.color),
            emphasisItalic: s.emphasisStyle.italic,
            strikethroughColor: String(s.strikethroughStyle.color),
            strikethroughStrikeout: s.strikethroughStyle.strikeout,
            imageMaxWidth: s.imageStyle.maxWidth,
            imageMaxHeight: s.imageStyle.maxHeight,
            h1Size: s.headingStyle.h1Size,
            h2Size: s.headingStyle.h2Size,
            h3Size: s.headingStyle.h3Size,
            h4Size: s.headingStyle.h4Size,
            h5Size: s.headingStyle.h5Size,
            h6Size: s.headingStyle.h6Size,
            htmlInlineColor: String(s.htmlInlineStyle.color),
            footnoteReferenceColor: String(s.footnoteReferenceStyle.color)
        }
    }

    /** @brief Resolve a possibly relative resource URL with platform-aware QUrl rules. */
    function resolveResourceUrl(url, base) {
        var raw = url === undefined || url === null ? "" : String(url).trim()
        if (!raw)
            return ""
        var baseText = base !== undefined && base !== null
            ? String(base) : (baseUrl ? baseUrl.toString() : "")
        var resolved = _resourceResolver.resolveResourceUrl(raw, baseText)
        return resolved ? String(resolved) : ""
    }

    /** @brief Resolve a safe image path/URL to a cross-platform QUrl string. */
    function resolveImageUrl(url) {
        if (!isSafeImageUrl(url))
            return ""
        return resolveResourceUrl(url, baseUrl ? baseUrl.toString() : "")
    }

    /** @brief Sanitize raw HTML using the rich-text whitelist. */
    function sanitizeHtml(html, allowRemote) {
        var text = html === undefined || html === null ? "" : String(html)
        var remote = allowRemote === undefined ? root.allowRemoteImages : !!allowRemote
        return _resourceResolver.sanitizeHtml(text, baseUrl ? baseUrl.toString() : "",
                                              remote)
    }

    function _callbackNameForType(type) {
        switch (type) {
        case "document": return "documentNodeCallback"
        case "paragraph": return "paragraphNodeCallback"
        case "heading": return "headingNodeCallback"
        case "text": return "textNodeCallback"
        case "link": return "linkNodeCallback"
        case "image": return "imageNodeCallback"
        case "list": return "listNodeCallback"
        case "item":
        case "tasklist": return "itemNodeCallback"
        case "code_block": return "codeBlockNodeCallback"
        case "code": return "codeNodeCallback"
        case "block_quote": return "blockQuoteNodeCallback"
        case "thematic_break": return "thematicBreakNodeCallback"
        case "table": return "tableNodeCallback"
        case "table_header": return "tableHeaderNodeCallback"
        case "table_row": return "tableRowNodeCallback"
        case "table_cell": return "tableCellNodeCallback"
        case "strong": return "strongNodeCallback"
        case "emph": return "emphasisNodeCallback"
        case "strikethrough": return "strikethroughNodeCallback"
        case "html_block": return "htmlBlockNodeCallback"
        case "mermaid_block": return "mermaidBlockNodeCallback"
        case "html_inline": return "htmlInlineNodeCallback"
        case "footnote_definition": return "footnoteDefinitionNodeCallback"
        case "footnote_reference": return "footnoteReferenceNodeCallback"
        case "math_inline": return "mathInlineNodeCallback"
        case "math_block": return "mathBlockNodeCallback"
        case "softbreak": return "softbreakNodeCallback"
        case "linebreak": return "linebreakNodeCallback"
        default: return "unknownNodeCallback"
        }
    }

    /** @brief Central block-node callback dispatcher used by MarkNodeComponent. */
    function notifyNodeRendered(node, item) {
        if (!node || !item)
            return
        var key = _callbackNameForType(node.type)
        var cb = root[key]
        if (typeof cb === "function")
            cb(item)
    }

    function registerFootnote(index, item) {
        if (index > 0)
            _footnoteMap[index] = item
    }

    function unregisterFootnote(index, item) {
        if (index > 0 && _footnoteMap[index] === item)
            delete _footnoteMap[index]
    }

    function scrollToFootnote(index) {
        var item = _footnoteMap[index]
        if (!item)
            return
        var pos = item.mapToItem(contentItem, 0, 0)
        var target = Math.max(0, pos.y - 16)
        if (contentHeight > height)
            contentY = Math.min(target, Math.max(0, contentHeight - height))
        else
            contentY = target
    }

    function activateFootnote(index, node) {
        footnoteActivated(index, node)
        scrollToFootnote(index)
    }

    function activateLink(url, node) {
        if (url === undefined || url === null)
            return
        var value = String(url).trim()
        linkActivated(node, value)
        if (openLinksExternally && isSafeUrl(value))
            Qt.openUrlExternally(value)
    }

    function activateImage(url, node) {
        imageClicked(node, String(url === undefined || url === null ? "" : url))
    }

    function activateTasklist(node, checked) {
        tasklistToggled(node, checked)
    }

    // -----------------------------------------------------------------------
    // 主题切换函数
    // -----------------------------------------------------------------------

    function setDaylightTheme() {
        markStyle.textColor = "#1a1a2e"
        markStyle.baseFontSize = 14

        markStyle.textStyle.color = "#1a1a2e"
        markStyle.linkStyle.color = "#2563eb"
        markStyle.codeStyle.background = "#f1f5f9"
        markStyle.strongStyle.color = "#1a1a2e"
        markStyle.emphasisStyle.color = "#1a1a2e"
        markStyle.strikethroughStyle.color = "#1a1a2e"
        markStyle.imageStyle.placeholderBg = "#f1f5f9"
        markStyle.imageStyle.placeholderBorderColor = "#e2e8f0"
        markStyle.imageStyle.placeholderTextColor = "#1a1a2e"

        markStyle.paragraphStyle.color = "#1a1a2e"
        markStyle.headingStyle.color = "#111827"
        markStyle.codeBlockStyle.background = "#f8fafc"
        markStyle.codeBlockStyle.color = "#1a1a2e"
        markStyle.blockQuoteStyle.background = "#f8fafc"
        markStyle.blockQuoteStyle.borderColor = "#3b82f6"
        markStyle.tableStyle.borderColor = "#e2e8f0"
        markStyle.tableStyle.headerBg = "#f8fafc"
        markStyle.thematicBreakStyle.color = "#e2e8f0"

        bgColor = "#ffffff"
    }

    function setMidnightTheme() {
        markStyle.textColor = "#c9d1d9"
        markStyle.baseFontSize = 14

        markStyle.textStyle.color = "#c9d1d9"
        markStyle.linkStyle.color = "#58a6ff"
        markStyle.codeStyle.background = "#161b22"
        markStyle.strongStyle.color = "#e6edf3"
        markStyle.emphasisStyle.color = "#c9d1d9"
        markStyle.strikethroughStyle.color = "#8b949e"
        markStyle.imageStyle.placeholderBg = "#161b22"
        markStyle.imageStyle.placeholderBorderColor = "#30363d"
        markStyle.imageStyle.placeholderTextColor = "#c9d1d9"

        markStyle.paragraphStyle.color = "#c9d1d9"
        markStyle.headingStyle.color = "#e6edf3"
        markStyle.codeBlockStyle.background = "#161b22"
        markStyle.codeBlockStyle.color = "#c9d1d9"
        markStyle.blockQuoteStyle.background = "#161b22"
        markStyle.blockQuoteStyle.borderColor = "#8b949e"
        markStyle.tableStyle.borderColor = "#30363d"
        markStyle.tableStyle.headerBg = "#161b22"
        markStyle.thematicBreakStyle.color = "#30363d"

        bgColor = "#0d1117"
    }

    function setGlacierTheme() {
        markStyle.textColor = "#0c4a6e"
        markStyle.baseFontSize = 14

        markStyle.textStyle.color = "#0c4a6e"
        markStyle.linkStyle.color = "#0284c7"
        markStyle.codeStyle.background = "#e0f2fe"
        markStyle.strongStyle.color = "#075985"
        markStyle.emphasisStyle.color = "#0c4a6e"
        markStyle.strikethroughStyle.color = "#64748b"
        markStyle.imageStyle.placeholderBg = "#e0f2fe"
        markStyle.imageStyle.placeholderBorderColor = "#bae6fd"
        markStyle.imageStyle.placeholderTextColor = "#0c4a6e"

        markStyle.paragraphStyle.color = "#0c4a6e"
        markStyle.headingStyle.color = "#075985"
        markStyle.codeBlockStyle.background = "#e0f2fe"
        markStyle.codeBlockStyle.color = "#0c4a6e"
        markStyle.blockQuoteStyle.background = "#e0f2fe"
        markStyle.blockQuoteStyle.borderColor = "#38bdf8"
        markStyle.tableStyle.borderColor = "#bae6fd"
        markStyle.tableStyle.headerBg = "#e0f2fe"
        markStyle.thematicBreakStyle.color = "#bae6fd"

        bgColor = "#f0f9ff"
    }

    function setCaramelTheme() {
        markStyle.textColor = "#431407"
        markStyle.baseFontSize = 14

        markStyle.textStyle.color = "#431407"
        markStyle.linkStyle.color = "#c2410c"
        markStyle.codeStyle.background = "#ffedd5"
        markStyle.strongStyle.color = "#7c2d12"
        markStyle.emphasisStyle.color = "#431407"
        markStyle.strikethroughStyle.color = "#a16207"
        markStyle.imageStyle.placeholderBg = "#ffedd5"
        markStyle.imageStyle.placeholderBorderColor = "#fed7aa"
        markStyle.imageStyle.placeholderTextColor = "#431407"

        markStyle.paragraphStyle.color = "#431407"
        markStyle.headingStyle.color = "#7c2d12"
        markStyle.codeBlockStyle.background = "#ffedd5"
        markStyle.codeBlockStyle.color = "#431407"
        markStyle.blockQuoteStyle.background = "#ffedd5"
        markStyle.blockQuoteStyle.borderColor = "#f97316"
        markStyle.tableStyle.borderColor = "#fed7aa"
        markStyle.tableStyle.headerBg = "#ffedd5"
        markStyle.thematicBreakStyle.color = "#fed7aa"

        bgColor = "#fff7ed"
    }

    function setForestTheme() {
        markStyle.textColor = "#14532d"
        markStyle.baseFontSize = 14

        markStyle.textStyle.color = "#14532d"
        markStyle.linkStyle.color = "#16a34a"
        markStyle.codeStyle.background = "#dcfce7"
        markStyle.strongStyle.color = "#166534"
        markStyle.emphasisStyle.color = "#14532d"
        markStyle.strikethroughStyle.color = "#3f6212"
        markStyle.imageStyle.placeholderBg = "#dcfce7"
        markStyle.imageStyle.placeholderBorderColor = "#bbf7d0"
        markStyle.imageStyle.placeholderTextColor = "#14532d"

        markStyle.paragraphStyle.color = "#14532d"
        markStyle.headingStyle.color = "#166534"
        markStyle.codeBlockStyle.background = "#dcfce7"
        markStyle.codeBlockStyle.color = "#14532d"
        markStyle.blockQuoteStyle.background = "#dcfce7"
        markStyle.blockQuoteStyle.borderColor = "#4ade80"
        markStyle.tableStyle.borderColor = "#bbf7d0"
        markStyle.tableStyle.headerBg = "#dcfce7"
        markStyle.thematicBreakStyle.color = "#bbf7d0"

        bgColor = "#f0fdf4"
    }

    function setNeonTheme() {
        markStyle.textColor = "#e2e8f0"
        markStyle.baseFontSize = 14

        markStyle.textStyle.color = "#e2e8f0"
        markStyle.linkStyle.color = "#c084fc"
        markStyle.codeStyle.background = "#2e1065"
        markStyle.strongStyle.color = "#f0abfc"
        markStyle.emphasisStyle.color = "#e2e8f0"
        markStyle.strikethroughStyle.color = "#a78bfa"
        markStyle.imageStyle.placeholderBg = "#2e1065"
        markStyle.imageStyle.placeholderBorderColor = "#581c87"
        markStyle.imageStyle.placeholderTextColor = "#e2e8f0"

        markStyle.paragraphStyle.color = "#e2e8f0"
        markStyle.headingStyle.color = "#f0abfc"
        markStyle.codeBlockStyle.background = "#2e1065"
        markStyle.codeBlockStyle.color = "#e2e8f0"
        markStyle.blockQuoteStyle.background = "#2e1065"
        markStyle.blockQuoteStyle.borderColor = "#a855f7"
        markStyle.tableStyle.borderColor = "#581c87"
        markStyle.tableStyle.headerBg = "#2e1065"
        markStyle.thematicBreakStyle.color = "#581c87"

        bgColor = "#1a0b2e"
    }

    // -----------------------------------------------------------------------
    // 公共方法
    // -----------------------------------------------------------------------

    /**
     * @brief Only allow schemes that are safe to hand to the desktop opener.
     *
     * The reference renderer (markdown-it) rejects javascript:, vbscript:,
     * file: and most data: links. The chat surface is stricter and only opens
     * web/mail links; Markdown that fails this test stays as plain text.
     */
    function isSafeUrl(url) {
        if (url === undefined || url === null)
            return false
        var value = String(url).trim()
        if (!value || /[\u0000-\u001f]/.test(value))
            return false
        return /^(https?:\/\/|mailto:)/i.test(value)
    }

    function openLink(url) {
        if (isSafeUrl(url))
            Qt.openUrlExternally(String(url).trim())
    }

    /**
     * @brief Only allow image schemes that cannot execute code.
     *
     * Remote and local images are intentional, but arbitrary URL schemes must
     * not be handed to the QML image loader. Relative paths remain valid and
     * are resolved against baseUrl by the image components.
     */
    function isSafeImageUrl(url) {
        if (url === undefined || url === null)
            return false
        var value = String(url).trim()
        if (!value || /[\u0000-\u001f]/.test(value))
            return false
        var match = value.match(/^([a-z][a-z0-9+.-]*):/i)
        if (!match)
            return true
        var scheme = match[1].toLowerCase()
        if (scheme === "http" || scheme === "https"
                || scheme === "file" || scheme === "qrc")
            return true
        return scheme === "data" && /^data:image\//i.test(value)
    }
}
