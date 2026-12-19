import QtQuick
import QtTest
import RenderMark

Item {
    id: root
    width: 640
    height: 480

    Component {
        id: parserComponent
        Mark {}
    }

    Component {
        id: modelComponent
        MarkRenderModel {}
    }

    Component {
        id: consumerComponent
        Item {
            id: consumer

            property alias model: repeater.model
            readonly property int delegateCount: repeater.count

            Repeater {
                id: repeater
                delegate: Component {
                    Text {
                        required property markNodeRow node
                        text: node.plainText
                    }
                }
            }

            function textAt(row) {
                let delegate = repeater.itemAt(row)
                return delegate ? delegate.text : ""
            }
        }
    }

    TestCase {
        name: "RenderModelProjection"
        when: windowShown

        function test_default_projection_keeps_complete_block() {
            let parser = createTemporaryObject(parserComponent, root)
            let model = createTemporaryObject(modelComponent, root)
            verify(!!model, "Component exists")

            model.tree = parser.parse("> quoted")

            compare(model.count, 1)
            compare(model.at(0).type, "block_quote")
            verify(model.at(0).childModel !== null)
        }

        function test_transparent_containers_flatten_in_reading_order() {
            let parser = createTemporaryObject(parserComponent, root)
            let model = createTemporaryObject(modelComponent, root)
            model.tree = parser.parse("> > first\n> >\n> > second")
            compare(model.count, 1)

            model.transparentTypes = ["block_quote"]

            compare(model.count, 2)
            compare(model.at(0).type, "paragraph")
            compare(model.at(1).type, "paragraph")
            compare(model.at(0).plainText, qsTr("first"))
            compare(model.at(1).plainText, qsTr("second"))
        }

        function test_opaque_list_keeps_nested_subtree() {
            let parser = createTemporaryObject(parserComponent, root)
            let model = createTemporaryObject(modelComponent, root)
            model.tree = parser.parse("- one\n  - nested\n- two")

            compare(model.count, 1)
            compare(model.at(0).type, "list")
            compare(model.at(0).childModel.count, 2)
            compare(model.at(0).childModel.at(0).type, "item")
            compare(model.tree.findAll("list").length, 2)
        }

        function test_projection_does_not_mutate_source_tree() {
            let parser = createTemporaryObject(parserComponent, root)
            let model = createTemporaryObject(modelComponent, root)
            let tree = parser.parse("> first\n>\n> second")
            let originalDepth = tree.depth()
            let originalCount = tree.flatten().length
            model.tree = tree

            model.transparentTypes = ["block_quote"]

            compare(model.count, 2)
            compare(tree.depth(), originalDepth)
            compare(tree.flatten().length, originalCount)
            compare(tree.findFirst("paragraph").plainText, qsTr("first"))
        }

        function test_tree_switch_and_old_tree_destruction() {
            let parser = createTemporaryObject(parserComponent, root)
            let model = createTemporaryObject(modelComponent, root)
            let oldTree = parser.parse("# old")
            let currentTree = parser.parse("first\n\nsecond")
            model.tree = oldTree
            compare(model.count, 1)

            model.tree = currentTree
            oldTree.destroy()

            compare(model.tree, currentTree)
            compare(model.count, 2)
            compare(model.at(0).plainText, qsTr("first"))
            currentTree.destroy()
        }

        function test_current_tree_destruction_clears_model() {
            let parser = createTemporaryObject(parserComponent, root)
            let model = createTemporaryObject(modelComponent, root)
            let tree = parser.parse("# visible")
            model.tree = tree
            compare(model.count, 1)

            tree.destroy()

            tryCompare(model, "count", 0)
            compare(model.tree, null)
        }

        function test_node_role_populates_existing_value_type() {
            let parser = createTemporaryObject(parserComponent, root)
            let model = createTemporaryObject(modelComponent, root)
            let consumer = createTemporaryObject(consumerComponent, root)
            model.tree = parser.parse("first\n\nsecond")

            consumer.model = model

            tryCompare(consumer, "delegateCount", 2)
            compare(consumer.textAt(0), qsTr("first"))
            compare(consumer.textAt(1), qsTr("second"))
        }

        function test_html_output_includes_gfm_extensions() {
            let parser = createTemporaryObject(parserComponent, root)
            verify(!!parser, "Component exists")

            let html = parser.toHtml("~~removed~~\n\n| left | right |\n|:--|--:|\n| a | b |")

            verify(html.indexOf("<del>removed</del>") >= 0)
            verify(html.indexOf("<table>") >= 0)
        }

        function test_nested_inline_style_is_inherited() {
            let parser = createTemporaryObject(parserComponent, root)
            verify(!!parser, "Component exists")
            let tree = parser.parse("# **bold *both***")
            let texts = tree.findAll("text")
            let both = null
            for (let i = 0; i < texts.length; ++i) {
                if (texts[i].content === "both")
                    both = texts[i]
            }

            verify(both !== null)
            compare(both.bold, true)
            compare(both.italic, true)
            compare(both.headingLevel, 1)
            compare(both.colorKind, "emph")
            tree.destroy()
        }

        function test_table_tree_preserves_header_and_alignment() {
            let parser = createTemporaryObject(parserComponent, root)
            verify(!!parser, "Component exists")
            let tree = parser.parse("| left | center | right |\n|:--|:--:|--:|\n| a | b | c |")
            let table = tree.findFirst("table")
            let cells = tree.findAll("table_cell")

            compare(table.columns, 3)
            compare(table.alignments.length, 3)
            compare(table.alignments[0], 0)
            compare(table.alignments[1], 1)
            compare(table.alignments[2], 2)
            compare(cells.length, 6)
            compare(cells[0].isHeader, true)
            compare(cells[3].isHeader, false)
            compare(cells[1].alignment, 1)
            compare(cells[5].alignment, 2)
            tree.destroy()
        }

        function test_math_paragraph_exposes_formula() {
            let parser = createTemporaryObject(parserComponent, root)
            verify(!!parser, "Component exists")
            let tree = parser.parse("$$\nx+y\n$$")
            let paragraph = tree.findFirst("paragraph")

            compare(paragraph.soleMathFormula, "x+y")
            tree.destroy()
        }

        function test_fenced_code_content_is_not_math_protected() {
            let parser = createTemporaryObject(parserComponent, root)
            verify(!!parser, "Component exists")
            let tree = parser.parse("```\n$$a**b**$$\n```")
            let codeBlock = tree.findFirst("code_block")

            compare(codeBlock.content, "$$a**b**$$\n")
            compare(codeBlock.soleMathFormula, "")
            tree.destroy()
        }

        function test_document_source_file_url_has_resource_base() {
            let parser = createTemporaryObject(parserComponent, root)
            verify(!!parser, "Component exists")
            let fileUrl = Qt.resolvedUrl("fixtures/source.md")
            let document = parser.documentSource(fileUrl)

            compare(document.url.toString(), fileUrl.toString())
            compare(document.baseUrl.toString(), Qt.resolvedUrl("fixtures/").toString())
        }

        function test_document_source_content_uri_preserves_identity() {
            let parser = createTemporaryObject(parserComponent, root)
            verify(!!parser, "Component exists")
            let contentUri = "content://documents.example/document/42"
            let document = parser.documentSource(contentUri)

            compare(document.url.toString(), contentUri)
            compare(document.baseUrl.toString(), "")
        }

        function test_document_source_windows_path_becomes_file_url() {
            let parser = createTemporaryObject(parserComponent, root)
            verify(!!parser, "Component exists")
            let document = parser.documentSource("C:/docs/demo.md")

            verify(document.url.toString().startsWith("file:"))
            verify(document.baseUrl.toString().endsWith("/docs/"))
        }

        function test_parse_document_reads_file_source() {
            let parser = createTemporaryObject(parserComponent, root)
            verify(!!parser, "Component exists")
            let document = parser.documentSource(Qt.resolvedUrl("fixtures/source.md"))
            let tree = parser.parseDocument(document)

            verify(tree.count > 0)
            tree.destroy()
        }

        function test_footnotes_are_parsed_and_numbered() {
            let parser = createTemporaryObject(parserComponent, root)
            let tree = parser.parse("Text[^b] again[^b] and [^a]\n\n"
                                    + "[^a]: second\n\n[^b]: first")
            let refs = tree.findAll("footnote_reference")
            let defs = tree.findAll("footnote_definition")

            compare(refs.length, 3)
            compare(defs.length, 2)
            compare(refs[0].footnoteLabel, "b")
            compare(refs[0].footnoteIndex, 1)
            compare(refs[0].footnoteRefIndex, 1)
            compare(refs[1].footnoteIndex, 1)
            compare(refs[1].footnoteRefIndex, 2)
            compare(refs[2].footnoteLabel, "a")
            compare(refs[2].footnoteIndex, 2)
            compare(refs[2].footnoteRefIndex, 1)
            compare(defs[0].footnoteIndex, 1)
            compare(defs[0].footnoteLabel, "b")
            compare(defs[1].footnoteIndex, 2)
            compare(defs[1].footnoteLabel, "a")
            verify(parser.toHtml("Text[^1]\n\n[^1]: note").indexOf("footnote-ref") >= 0)
            tree.destroy()
        }

        function test_footnotes_can_be_disabled() {
            let parser = createTemporaryObject(parserComponent, root)
            parser.footnotes = false
            let tree = parser.parse("Text[^1]\n\n[^1]: note")

            compare(tree.findAll("footnote_reference").length, 0)
            compare(tree.findAll("footnote_definition").length, 0)
            tree.destroy()
        }

        function test_inline_math_is_split_into_math_inline_rows() {
            let parser = createTemporaryObject(parserComponent, root)
            let tree = parser.parse("inline $x^2$ and \\(y+1\\) done")
            let formulas = tree.findAll("math_inline")

            compare(formulas.length, 2)
            compare(formulas[0].content, "x^2")
            compare(formulas[1].content, "y+1")
            compare(tree.findFirst("paragraph").plainText, "inline x^2 and y+1 done")
            tree.destroy()
        }

        function test_inline_math_ignores_currency_and_code() {
            let parser = createTemporaryObject(parserComponent, root)
            let tree = parser.parse("$5 and $10\n\n`$x^2$`\n\n\\$x\\$")

            compare(tree.findAll("math_inline").length, 0)
            let texts = tree.findAll("text")
            let joined = ""
            for (let i = 0; i < texts.length; ++i)
                joined += texts[i].content
            verify(joined.indexOf("$5 and $10") >= 0)
            verify(joined.indexOf("$x$") >= 0)
            tree.destroy()
        }

        function test_parser_option_flags() {
            let parser = createTemporaryObject(parserComponent, root)
            parser.smartPunctuation = true
            parser.hardBreaks = true
            let tree = parser.parse("\"quoted\" line\nnext")
            let rows = tree.flatten()
            let text = ""
            for (let i = 0; i < rows.length; ++i) {
                if (rows[i].type === "text")
                    text += rows[i].content
            }
            verify(text.indexOf("\u201c") >= 0 || text.indexOf("\u201d") >= 0)
            verify(parser.toHtml("a\nb").indexOf("<br") >= 0)
            tree.destroy()
        }

        function test_list_tightness_and_delimiter_are_exposed() {
            let parser = createTemporaryObject(parserComponent, root)
            let tree = parser.parse("3) a\n4) b\n\n- x\n\n- y")
            let lists = tree.findAll("list")

            compare(lists.length, 2)
            compare(lists[0].ordered, true)
            compare(lists[0].start, 3)
            compare(lists[0].listTight, true)
            compare(lists[0].listDelimiter, ")")
            compare(lists[1].ordered, false)
            compare(lists[1].listTight, false)

            let paragraphs = tree.findAll("paragraph")
            compare(paragraphs[0].inTightList, true)
            compare(paragraphs[2].inTightList, false)
            tree.destroy()
        }
    }
}
