pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief Markdown AST 递归渲染组件（根容器）
 *
 * 接收 MarkTree（或 Markdown 文本），通过 Loader + source 分发到各个 MarkNodexxx.qml
 * 子组件。样式、链接策略与节点文件映射由基类 MarkRenderHost 提供。
 */
MarkRenderHost {
    id: root

    // -----------------------------------------------------------------------
    // 公共属性
    // -----------------------------------------------------------------------

    /** @brief MarkTree 实例，通常由内部自动设置 */
    property var tree: null

    /** @brief 直接传入 Markdown 文本，设置后自动解析并渲染 */
    property string markdown: ""

    /** @brief 本地路径、file: URI 或 Android content: URI，设置后自动加载并渲染 */
    property string source: ""

    /** @brief 是否解析 GFM 脚注（默认开启） */
    property bool footnotes: true

    /** @brief 是否启用 cmark 智能标点 */
    property bool smartPunctuation: false

    /** @brief 是否把软换行解析为硬换行 */
    property bool hardBreaks: false

    /** @brief 是否校验 UTF-8 输入 */
    property bool validateUtf8: false

    /**
     * @brief 让根容器的高度跟随内容高度。
     *
     * Chat lists must own the vertical scrolling; a nested Flickable with a
     * fixed viewport would otherwise swallow wheel/touch gestures. Setting
     * fitContent to true (together with interactive: false) turns this
     * component into a content-sized view suitable for a ListView delegate.
     */
    property bool fitContent: false

    /**
     * @brief Fade blocks in as they are created.
     *
     * Disable for live-token streaming where the opacity animation would make
     * newly arrived text look delayed.
     */
    property bool animate: true

    property bool _loadingSource: false

    /** @brief 内置解析器，可构造 DocumentSource 并调用 parse / parseDocument / parseFile / toHtml */
    property alias parser: _mark

    /** @brief 当前数据原型的派生渲染模型 */
    property alias renderModel: _renderModel

    /** @brief 投影时可展开的透明容器类型 */
    property alias transparentTypes: _renderModel.transparentTypes

    implicitHeight: fitContent ? fullContentLoader.height : 0
    interactive: false

    Binding on height {
        when: root.fitContent
        value: fullContentLoader.height
        // 退出时保留当前值，避免覆盖动态视口 Binding 刚恢复的高度。
        restoreMode: Binding.RestoreNone
    }

    // 内置 Mark 解析器
    Mark {
        id: _mark
        footnotes: root.footnotes
        smartPunctuation: root.smartPunctuation
        hardBreaks: root.hardBreaks
        validateUtf8: root.validateUtf8
    }

    MarkRenderModel {
        id: _renderModel
        tree: root.tree
    }

    // 当 markdown 文本变化时自动解析
    onMarkdownChanged: {
        if (markdown === "") {
            // 文件加载会先清空 markdown，再立即给出文件树，此时不属于用户清空文档。
            if (!_loadingSource) {
                source = ""
                tree = null
            }
            return
        }
        source = ""
        tree = _mark.parse(markdown)
    }

    // 当 source 路径变化时自动加载
    onSourceChanged: {
        if (source === "") {
            baseUrl = ""
            return
        }
        _loadingSource = true
        markdown = ""
        _loadingSource = false
        const document = _mark.documentSource(source)
        baseUrl = document.baseUrl
        tree = _mark.parseDocument(document)
    }

    // Flickable 内容区域
    contentWidth: fitContent
        ? contentRectangle.width
        : (dynamicContentLoader.item ? dynamicContentLoader.item.contentWidth : width)
    contentHeight: fitContent
        ? contentRectangle.height
        : (dynamicContentLoader.item ? dynamicContentLoader.item.contentHeight : 0)
    clip: true

    Rectangle {
        id: contentRectangle

        color: root.bgColor
        width: root.fitContent ? fullContentLoader.width : root.width
        height: root.fitContent ? fullContentLoader.height : root.height

        Loader {
            id: dynamicContentLoader

            active: !root.fitContent
            width: root.width
            height: root.height
            sourceComponent: dynamicContent
        }

        Loader {
            id: fullContentLoader

            active: root.fitContent
            sourceComponent: fullContent
        }
    }

    Component {
        id: dynamicContent

        MarkBlockView {
            model: root.renderModel
            renderMark: root
            animate: root.animate
        }
    }

    Component {
        id: fullContent

        MarkBlockRepeater {
            model: root.renderModel
            renderMark: root
            animate: root.animate
        }
    }
}
