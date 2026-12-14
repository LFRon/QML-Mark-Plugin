import QtQuick
import QtTest
import RenderMark

Item {
    id: root
    width: 800
    height: 600

    Component {
        id: hostComponent
        MarkRenderHost {}
    }

    Component {
        id: parserComponent
        Mark {}
    }

    Component {
        id: modelComponent
        MarkRenderModel {}
    }

    Component {
        id: viewComponent
        MarkBlockView {
            width: 160
            height: 120
        }
    }

    TestCase {
        name: "RenderBlockView"
        when: windowShown

        function createModel(parser) {
            return createTemporaryObject(modelComponent, root)
        }

        function createView(host, renderModel) {
            let view = createTemporaryObject(viewComponent, root, { renderMark: host })
            verify(!!view, "Component exists")
            compare(view.renderMark, host)
            view.model = renderModel
            return view
        }

        function longDocument() {
            let paragraphs = []
            for (let i = 0; i < 100; ++i)
                paragraphs.push("paragraph " + i)
            return paragraphs.join("\n\n")
        }

        function test_long_document_instantiates_only_visible_delegates() {
            let parser = createTemporaryObject(parserComponent, root)
            let host = createTemporaryObject(hostComponent, root)
            let renderModel = createModel(parser)
            renderModel.tree = parser.parse(longDocument())
            let view = createView(host, renderModel)

            tryCompare(view, "count", 100)
            tryVerify(function() { return view.contentItem.children.length > 0 })
            verify(view.contentItem.children.length < 100)
            verify(view.contentHeight > view.height)
            tryVerify(function() { return view.rightMargin > 0 })
            view.destroy()
        }

        function test_scrolling_creates_requested_block() {
            let parser = createTemporaryObject(parserComponent, root)
            let host = createTemporaryObject(hostComponent, root)
            let renderModel = createModel(parser)
            renderModel.tree = parser.parse(longDocument())
            let view = createView(host, renderModel)
            tryCompare(view, "count", 100)

            view.positionViewAtIndex(80, ListView.Beginning)

            tryVerify(function() { return view.itemAtIndex(80) !== null })
            compare(view.itemAtIndex(80).node.plainText, qsTr("paragraph 80"))
            tryVerify(function() { return view.contentItem.children.length < 100 })
            view.destroy()
        }

        function test_long_code_expands_content_width() {
            let parser = createTemporaryObject(parserComponent, root)
            let host = createTemporaryObject(hostComponent, root)
            let renderModel = createModel(parser)
            renderModel.tree = parser.parse("```cpp\n" + "x".repeat(100) + "\n```")
            let view = createView(host, renderModel)

            tryVerify(function() { return view.maxContentWidth > view.width })
            compare(view.contentWidth, view.maxContentWidth)
            tryVerify(function() { return view.bottomMargin > 0 })
            view.destroy()
        }

        function test_model_reset_discards_previous_document_width() {
            let parser = createTemporaryObject(parserComponent, root)
            let host = createTemporaryObject(hostComponent, root)
            let renderModel = createModel(parser)
            renderModel.tree = parser.parse("```cpp\n" + "x".repeat(100) + "\n```")
            let view = createView(host, renderModel)
            tryVerify(function() { return view.maxContentWidth > view.width })
            let previousWidth = view.maxContentWidth

            renderModel.tree = parser.parse("short")

            tryVerify(function() { return view.maxContentWidth < previousWidth })
            compare(view.contentWidth, view.width)
            view.destroy()
        }

        function test_delegate_width_changes_after_creation() {
            let parser = createTemporaryObject(parserComponent, root)
            let host = createTemporaryObject(hostComponent, root)
            let renderModel = createModel(parser)
            renderModel.tree = parser.parse("A paragraph whose width follows the host font size")
            let view = createView(host, renderModel)
            tryVerify(function() { return view.maxContentWidth > 0 })
            let previousWidth = view.maxContentWidth

            host.baseFontSize = 32

            tryVerify(function() { return view.maxContentWidth > previousWidth })
            view.destroy()
        }
    }
}
