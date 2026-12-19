import QtQuick
import QtTest
import RenderMark 1.0

TestCase {
    name: "RenderMarkRegression"
    width: 400
    height: 400

    Component {
        id: renderComponent
        RenderMark {
            width: 240
            fitContent: true
        }
    }

    Component {
        id: dynamicComponent
        RenderMark {
            id: dynamicRenderItem
            width: 160
            fitContent: false
            animate: false

            Binding on height {
                when: !dynamicRenderItem.fitContent
                value: 120
                restoreMode: Binding.RestoreNone
            }
        }
    }

    function create(markdown) {
        var item = renderComponent.createObject(this)
        item.markdown = markdown
        wait(80)
        return item
    }

    function collectText(item, out) {
        if (!item || !item.children)
            return
        for (var i = 0; i < item.children.length; ++i) {
            var child = item.children[i]
            if (child.text !== undefined && child.textFormat !== undefined)
                out.push(child.text)
            collectText(child, out)
        }
    }

    function collectAlignment(item, out) {
        if (!item || !item.children)
            return
        for (var i = 0; i < item.children.length; ++i) {
            var child = item.children[i]
            if (child.horizontalAlignment !== undefined)
                out.push(child.horizontalAlignment)
            collectAlignment(child, out)
        }
    }

    function collectFonts(item, out) {
        if (!item || !item.children)
            return
        for (var i = 0; i < item.children.length; ++i) {
            var child = item.children[i]
            if (child.font !== undefined && child.horizontalAlignment !== undefined)
                out.push({ bold: child.font.bold, alignment: child.horizontalAlignment })
            collectFonts(child, out)
        }
    }

    function test_source_file_loads() {
        var item = renderComponent.createObject(this)
        item.source = Qt.resolvedUrl("fixtures/source.md")
        wait(40)
        verify(item.contentHeight > 0)
        verify(item.source !== "")
        item.destroy()
    }

    function test_clearing_markdown_clears_document() {
        var item = create("# visible")
        verify(item.contentHeight > 0)
        item.markdown = ""
        wait(30)
        compare(item.contentHeight, 0)
        verify(item.tree === null)
        item.destroy()
    }

    function test_long_paragraph_expands() {
        var item = create("这是一个很长的中文段落，用来验证宽度是否随内容增长，而不是被父宽截断。"
                          + "这是第二段很长的内容。")
        verify(item.contentWidth > item.width)
        verify(item.contentHeight < 60)
        item.destroy()
    }

    function test_table_alignment() {
        var item = create("| left | center | right |\n"
                          + "|:--|:--:|--:|\n"
                          + "| a | b | c |")
        var out = []
        collectAlignment(item, out)
        verify(out.indexOf(Text.AlignHCenter) >= 0)
        verify(out.indexOf(Text.AlignRight) >= 0)
        item.destroy()
    }

    function test_table_header_is_bold() {
        var item = create("| left | right |\n"
                          + "|:--|--:|\n"
                          + "| a | b |")
        var out = []
        collectFonts(item, out)
        verify(out.filter(function(entry) { return entry.bold }).length >= 2)
        item.destroy()
    }

    function test_task_list_rows() {
        var item = create("- [x] done\n- [ ] todo\n- normal")
        verify(item.contentHeight > 30)
        item.destroy()
    }

    function test_ordered_task_list_rows() {
        var item = create("5. [x] done\n6. [ ] todo\n7. normal")
        verify(item.contentHeight > 30)
        item.destroy()
    }

    function test_nested_list_rows() {
        var item = create("- one\n  - nested one\n  - nested two\n- two")
        verify(item.contentHeight > 30)
        item.destroy()
    }

    function test_code_block_content_width() {
        var shortBlock = create("```cpp\nshort\n```")
        var shortWidth = shortBlock.contentWidth
        shortBlock.destroy()

        var longBlock = create("```cpp\n" + "x".repeat(60) + "\n```")
        verify(longBlock.contentWidth > shortWidth)
        verify(longBlock.contentHeight > 20)
        longBlock.destroy()
    }

    function test_raw_html_escaped_when_configured() {
        var item = renderComponent.createObject(this)
        item.htmlPolicy = item.htmlPolicyEscape
        item.markdown = "<b>raw</b>"
        wait(80)
        var out = []
        collectText(item, out)
        verify(out.join("").indexOf("&lt;b&gt;raw&lt;/b&gt;") >= 0)
        item.destroy()
    }

    function test_raw_html_safe_subset_is_default() {
        var item = create("a <b>bold</b> b")
        var out = []
        collectText(item, out)
        var html = out.join("")
        verify(html.indexOf("bold") >= 0)
        verify(html.indexOf("&lt;b") < 0)
        verify(html.indexOf("font-weight:700") >= 0)
        item.destroy()
    }

    function test_ordered_list_preserves_zero_start() {
        var item = create("0. zero\n1. one")
        var out = []
        collectText(item, out)
        var text = out.join("\n")
        verify(text.indexOf("0.") >= 0)
        verify(text.indexOf("1.") >= 0)
        item.destroy()
    }

    function test_fenced_code_language_is_first_info_word() {
        var item = create("``` cpp extra\nint x;\n```")
        var blocks = item.tree.findAll("code_block")
        compare(blocks.length, 1)
        compare(blocks[0].language, "cpp")
        item.destroy()
    }

    function test_gfm_autolink() {
        var item = create("https://example.com and www.example.com")
        var out = []
        collectText(item, out)
        var html = out.join("")
        verify(html.indexOf("<a href=\"https://example.com\">") >= 0)
        verify(html.indexOf("<a href=\"http://www.example.com\">") >= 0)
        item.destroy()
    }

    function collectImages(item, out) {
        if (!item || !item.children)
            return
        for (var i = 0; i < item.children.length; ++i) {
            var child = item.children[i]
            if (child.source !== undefined && child.fillMode !== undefined)
                out.push(child)
            collectImages(child, out)
        }
    }

    function test_image_url_schemes() {
        var item = create("")
        verify(item.isSafeImageUrl("https://example.com/a.png"))
        verify(item.isSafeImageUrl("file:///tmp/a.png"))
        verify(item.isSafeImageUrl("qrc:/a.png"))
        verify(item.isSafeImageUrl("data:image/png;base64,AAAA"))
        verify(item.isSafeImageUrl("images/a.png"))
        verify(!item.isSafeImageUrl("javascript:alert(1)"))
        verify(!item.isSafeImageUrl("ftp://example.com/a.png"))
        verify(!item.isSafeImageUrl("data:text/html,<script>"))
        verify(!item.isSafeImageUrl(""))
        item.destroy()
    }

    function test_unsafe_image_source_is_not_loaded() {
        var item = create("![x](javascript:alert(1))")
        var images = []
        collectImages(item, images)
        compare(images.length, 1)
        compare(String(images[0].source), "")
        item.destroy()
    }

    function test_malformed_file_url_does_not_throw() {
        var item = renderComponent.createObject(this)
        item.source = "file:///tmp/%ZZ-missing.md"
        wait(30)
        verify(item.tree !== null)
        verify(item.tree.count === 0)
        item.destroy()
    }

    function test_javascript_link_is_text() {
        var item = create("[bad](javascript:alert(1))")
        var out = []
        collectText(item, out)
        verify(out.join("").indexOf("javascript:") < 0)
        item.destroy()
    }

    function test_dynamic_long_document_content_height() {
        let item = dynamicComponent.createObject(this)
        let paragraphs = []
        for (let i = 0; i < 100; ++i)
            paragraphs.push("paragraph " + i)

        item.markdown = paragraphs.join("\n\n")

        tryCompare(item.renderModel, "count", 100)
        compare(item.height, 120)
        tryVerify(function() { return item.contentHeight > item.height })
        compare(item.interactive, false)
        item.destroy()
    }

    function test_dynamic_long_code_content_width() {
        let item = dynamicComponent.createObject(this)
        item.markdown = "```cpp\n" + "x".repeat(100) + "\n```"

        tryVerify(function() { return item.contentWidth > item.width })
        item.destroy()
    }

    function test_dynamic_long_cjk_paragraph_content_width() {
        let item = dynamicComponent.createObject(this)
        item.markdown = "这是一段很长的中文段落，用来验证整段作为一个文本流自动换行。这里继续补充足够多的文字，让它在常见窗口宽度下至少占据三到四行，观察右边界是否稳定、不会被某个行内组件撑出容器。结尾再补一句：换行应当发生在字符之间，而不是把整段截断。"

        tryVerify(function() { return item.contentWidth > item.width })
        item.destroy()
    }

    function test_fit_content_switch_and_clear() {
        let item = dynamicComponent.createObject(this)
        let paragraphs = []
        for (let i = 0; i < 20; ++i)
            paragraphs.push("paragraph " + i)
        item.markdown = paragraphs.join("\n\n")
        tryVerify(function() { return item.contentHeight > item.height })

        item.fitContent = true

        tryVerify(function() {
            return item.height === item.contentHeight && item.contentHeight > 120
        })

        item.fitContent = false
        compare(item.height, 120)
        item.markdown = "# reopened"
        tryCompare(item.renderModel, "count", 1)
        tryVerify(function() { return item.contentHeight > 0 })

        item.fitContent = true
        tryVerify(function() {
            return item.height === item.contentHeight && item.contentHeight > 0
        })
        item.fitContent = false
        compare(item.height, 120)

        item.markdown = ""
        tryCompare(item, "contentHeight", 0)
        compare(item.tree, null)
        item.destroy()
    }
}
