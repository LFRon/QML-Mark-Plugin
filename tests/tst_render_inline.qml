import QtQuick
import QtTest
import RenderMark 1.0

TestCase {
    name: "InlineFeatures"
    width: 600
    height: 800

    Component {
        id: renderComponent
        RenderMark {
            width: 420
            fitContent: true
            animate: false
        }
    }

    readonly property string testImageDataUri: "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAGQAAABkCAIAAAD/gAIDAAAAtUlEQVR4nO3QUQkAIBTAQJO8/lGMZQV/ZAgHCzBu7RldtvKDj4IFC1YeLFiw8mDBgpUHCxasPFiwYOXBggUrDxYsWHmwYMHKgwULVh4sWLDyYMGClQcLFqw8WLBg5cGCBSsPFixYebBgwcqDBQtWHixYsPJgwYKVBwsWrDxYsGDlwYIFKw8WLFh5sGDByoMFC1YeLFiw8mDBgpUHCxasPFiwYOXBggUrDxYsWHmwYMHKgwXrTQeDLa6K6liVDwAAAABJRU5ErkJggg=="

    function create(markdown, baseUrl) {
        var item = renderComponent.createObject(this)
        if (baseUrl !== undefined)
            item.baseUrl = baseUrl
        item.markdown = markdown
        wait(120)
        return item
    }

    function collectText(item, out) {
        if (!item || !item.children)
            return
        for (var i = 0; i < item.children.length; ++i) {
            var child = item.children[i]
            if (child.text !== undefined && child.textFormat !== undefined)
                out.push(String(child.text))
            collectText(child, out)
        }
    }

    function htmlOf(item) {
        var out = []
        collectText(item, out)
        return out.join("")
    }

    function countOccurrences(text, needle) {
        var count = 0
        var pos = 0
        while (true) {
            var found = text.indexOf(needle, pos)
            if (found < 0)
                break
            ++count
            pos = found + needle.length
        }
        return count
    }

    function test_inline_image_uses_document_resource() {
        var item = create("before ![alt](test-image.png) after",
                          Qt.resolvedUrl("fixtures/"))
        var html = htmlOf(item)
        verify(html.indexOf("markdown-image://image/") >= 0)
        verify(html.indexOf("width=\"100\"") >= 0)
        verify(html.indexOf("height=\"100\"") >= 0)
        verify(item.contentHeight >= 100)
        item.destroy()
    }

    function test_linked_and_multiple_images_render_inline() {
        var item = create("[![a](test-image.png)](https://example.com) "
                          + "and ![b](test-image.png)",
                          Qt.resolvedUrl("fixtures/"))
        var html = htmlOf(item)
        compare(countOccurrences(html, "<img "), 2)
        verify(item.contentHeight >= 100)
        item.destroy()
    }

    function test_data_image_renders_inline() {
        var item = create("pic ![x](" + testImageDataUri + ") end")
        var html = htmlOf(item)
        verify(html.indexOf("markdown-image://image/") >= 0)
        verify(item.contentHeight >= 100)
        item.destroy()
    }

    function test_inline_math_renders_as_resource_image() {
        var item = create("value $x^2$ and \\(y+1\\) done")
        var html = htmlOf(item)
        verify(countOccurrences(html, "markdown-math://formula/") >= 2)
        verify(item.contentHeight > 20)
        item.destroy()
    }

    function test_inline_math_ignores_currency_and_inline_code() {
        var item = create("$5 and $10 and `$x^2$`")
        var html = htmlOf(item)
        verify(html.indexOf("markdown-math://formula/") < 0)
        verify(html.indexOf("$5 and $10") >= 0)
        item.destroy()
    }

    function test_footnotes_render_superscript_and_definition() {
        var item = renderComponent.createObject(this)
        var defCount = 0
        item.footnoteDefinitionNodeCallback = function(nodeItem) { defCount++ }
        item.markdown = "Text[^1] and again[^1]\n\n[^1]: note body"
        wait(150)
        var html = htmlOf(item)
        verify(html.indexOf("footnote://1") >= 0)
        compare(countOccurrences(html, "footnote://1"), 2)
        verify(html.indexOf("note body") >= 0)
        compare(defCount, 1)
        item.destroy()
    }

    function test_inline_callbacks_and_hooks_receive_rows() {
        var item = renderComponent.createObject(this)
        var counts = { text: 0, strong: 0, emphasis: 0, strike: 0,
                       code: 0, link: 0, htmlInline: 0 }
        var linkUrl = ""
        var strongText = ""
        item.textNodeCallback = function(node) { counts.text++ }
        item.strongNodeCallback = function(node) {
            counts.strong++
            strongText = node.plainText
        }
        item.emphasisNodeCallback = function(node) { counts.emphasis++ }
        item.strikethroughNodeCallback = function(node) { counts.strike++ }
        item.codeNodeCallback = function(node) { counts.code++ }
        item.linkNodeCallback = function(node) {
            counts.link++
            linkUrl = node.url
        }
        item.htmlInlineNodeCallback = function(node) { counts.htmlInline++ }
        item.inlineHooks = {
            code: function(node, defaultHtml) {
                return "<span style=\"color:#ff0000;\">HOOK:" + node.content + "</span>"
            }
        }
        item.markdown = "**b** *i* ~~s~~ `c` [l](https://example.com) a <b>x</b>"
        wait(150)
        var html = htmlOf(item)
        verify(counts.text >= 1)
        compare(counts.strong, 1)
        compare(counts.emphasis, 1)
        compare(counts.strike, 1)
        compare(counts.code, 1)
        compare(counts.link, 1)
        compare(counts.htmlInline, 2)
        compare(linkUrl, "https://example.com")
        compare(strongText, "b")
        verify(html.indexOf("HOOK:c") >= 0)
        item.destroy()
    }

    function test_relative_links_render_but_active_schemes_do_not() {
        var item = create("[rel](./doc.md) [frag](#section) [bad](javascript:alert(1))")
        var html = htmlOf(item)
        verify(html.indexOf("href=\"./doc.md\"") >= 0)
        verify(html.indexOf("href=\"#section\"") >= 0)
        verify(html.indexOf("javascript:") < 0)
        item.destroy()
    }

    function test_html_policy_escape_and_sanitized_subset() {
        var escaped = renderComponent.createObject(this)
        escaped.htmlPolicy = escaped.htmlPolicyEscape
        escaped.markdown = "a <b onclick=\"evil()\">bold</b> b"
        wait(150)
        var escapedHtml = htmlOf(escaped)
        verify(escapedHtml.indexOf("&lt;b") >= 0)
        verify(escapedHtml.indexOf("onclick") >= 0)
        escaped.destroy()

        var safe = renderComponent.createObject(this)
        safe.htmlPolicy = safe.htmlPolicySafeSubset
        safe.markdown = "a <b onclick=\"evil()\">bold</b> b"
        wait(150)
        var safeHtml = htmlOf(safe)
        verify(safeHtml.indexOf("bold") >= 0)
        verify(safeHtml.indexOf("onclick") < 0)
        safe.destroy()
    }
}
