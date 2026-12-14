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

    /** @brief 本地文件路径或 file:/// URL，设置后自动加载并渲染 */
    property string source: ""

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

    /**
     * @brief Minimum interval between re-parses while markdown is streaming.
     *
     * 0 keeps the historical immediate behaviour. Chat clients can set e.g.
     * 50 to coalesce token updates instead of rebuilding the AST for every
     * character.
     */
    property int parseDelay: 0
    property bool _parsePending: false
    property bool _loadingSource: false
    property real _viewportHeight: 0

    /** @brief 内置 Markdown 解析器，可直接调用 parse / parseFile / toHtml */
    property alias parser: _mark

    /** @brief 当前数据原型的派生渲染模型 */
    property alias renderModel: _renderModel

    /** @brief 投影时可展开的透明容器类型 */
    property alias transparentTypes: _renderModel.transparentTypes

    implicitHeight: fitContent ? contentHeight : 0
    interactive: false

    // 内置 Mark 解析器
    Mark {
        id: _mark
    }

    MarkRenderModel {
        id: _renderModel
        tree: root.tree
    }

    // Coalesce streaming updates when requested; parseDelay 0 stays immediate.
    Timer {
        id: parseTimer
        interval: Math.max(1, root.parseDelay)
        repeat: true
        running: root.parseDelay > 0 && root._parsePending
        onTriggered: {
            if (!root._parsePending)
                return
            root._parsePending = false
            root.tree = _mark.parse(root.markdown)
        }
    }

    // If throttling is turned off while a parse is pending, flush it now so
    // changing the property cannot strand the previous tree indefinitely.
    onParseDelayChanged: {
        if (parseDelay === 0 && _parsePending && markdown !== "") {
            _parsePending = false
            tree = _mark.parse(markdown)
        }
    }

    // 当 markdown 文本变化时自动解析
    onMarkdownChanged: {
        if (markdown === "") {
            // Clearing the document must not leave the previous tree
            // visible. Source loading clears markdown only as a first step;
            // it assigns the parsed file tree immediately afterwards, so do
            // not treat that internal clear as a user document reset.
            _parsePending = false
            if (!_loadingSource) {
                source = ""
                tree = null
            }
            return
        }
        source = ""
        if (parseDelay > 0) {
            _parsePending = true
        } else {
            _parsePending = false
            tree = _mark.parse(markdown)
        }
    }

    // 当 source 路径变化时自动加载
    onSourceChanged: {
        if (source !== "") {
            _loadingSource = true
            markdown = ""
            _loadingSource = false
            _parsePending = false
            tree = _mark.parseFile(source)
        }
    }

    onFitContentChanged: {
        if (fitContent) {
            _viewportHeight = height
            height = contentHeight
        } else {
            height = _viewportHeight
        }
    }

    onContentHeightChanged: {
        if (fitContent)
            height = contentHeight
    }

    // Flickable 内容区域
    contentWidth: fitContent
        ? contentRectangle.width
        : (contentRectangle.activeLoader.item
           ? contentRectangle.activeLoader.item.contentWidth : width)
    contentHeight: fitContent
        ? contentRectangle.height
        : (contentRectangle.activeLoader.item
           ? contentRectangle.activeLoader.item.contentHeight : 0)
    clip: true

    Rectangle {
        id: contentRectangle

        readonly property Loader activeLoader: root.fitContent
            ? fullContentLoader : dynamicContentLoader

        color: root.bgColor
        width: activeLoader.width
        height: activeLoader.height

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
