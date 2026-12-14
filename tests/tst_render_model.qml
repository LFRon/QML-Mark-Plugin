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
    }
}
