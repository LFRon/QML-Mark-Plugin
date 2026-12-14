pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

/**
 * @brief GFM table renderer.
 *
 * GridLayout keeps column widths aligned across rows. Each cell receives the
 * per-column alignment parsed by cmark-gfm so left/center/right markers behave
 * like the reference renderer.
 */
GridLayout {
    id: root

    property var node: null
    property var renderMark: null

    readonly property var astStyle: renderMark ? renderMark.style : null
    readonly property var alignments: root.node ? root.node.alignments : []
    readonly property var cellModel: {
        if (!root.node || !root.node.childModel)
            return []
        var flat = []
        var rows = root.node.childModel
        for (var r = 0; r < rows.count; ++r) {
            var row = rows.at(r)
            if (!row.childModel)
                continue
            for (var c = 0; c < row.childModel.count; ++c)
                flat.push({ cellNode: row.childModel.at(c), rowNode: row, colIndex: c })
        }
        return flat
    }

    function init(nodeData, rm) {
        node = nodeData
        renderMark = rm
    }

    columns: root.node ? root.node.columns : 1
    rowSpacing: 0
    columnSpacing: 0
    width: parent ? parent.width : implicitWidth

    Repeater {
        model: root.cellModel

        MarkNodeTableCell {
            required property var modelData

            node: modelData.cellNode
            renderMark: root.renderMark
            isHeaderRow: modelData.rowNode.isHeader
            alignment: modelData.cellNode.alignment
        }
    }
}
