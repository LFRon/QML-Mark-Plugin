pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import RenderMark

/**
 * @brief GFM table renderer with measured columns and wrapping cells.
 *
 * Column widths are measured from cell plain text and bounded by
 * tableStyle.maxColumnWidth; long cells wrap inside their column. Cells are
 * loaded through MarkNodeComponent so nodeSources.table_cell and
 * tableCellNodeCallback keep working. Header/body alignment comes from the
 * model row's per-cell alignment role.
 */
Item {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark

    readonly property var astStyle: renderMark.style
    property real availableWidth: -1
    readonly property bool wraps: renderMark && renderMark.wrapContent
        && root.availableWidth > 0
    readonly property real topMargin: astStyle.tableStyle.topMargin
    readonly property real bottomMargin: astStyle.tableStyle.bottomMargin
    readonly property real cellPadding: astStyle.tableStyle.cellPadding
    readonly property real maxColumnWidth: astStyle.tableStyle.maxColumnWidth > 0
        ? astStyle.tableStyle.maxColumnWidth : 360

    readonly property var cellModel: {
        var flat = []
        if (!root.node.childModel)
            return flat
        var rows = root.node.childModel
        for (var r = 0; r < rows.count; ++r) {
            var row = rows.at(r)
            if (!row.childModel)
                continue
            for (var c = 0; c < row.childModel.count; ++c) {
                flat.push({
                    cellNode: row.childModel.at(c),
                    rowNode: row,
                    colIndex: c
                })
            }
        }
        return flat
    }

    FontMetrics {
        id: measureFont
        font.pixelSize: root.astStyle.baseFontSize
    }

    function computeColumnWidths() {
        let columns = Math.max(1, root.node.columns)
        let widths = []
        for (let c = 0; c < columns; ++c)
            widths.push(48)
        if (!root.node.childModel)
            return widths
        let rows = root.node.childModel
        for (let r = 0; r < rows.count; ++r) {
            let row = rows.at(r)
            if (!row.childModel)
                continue
            for (let c = 0; c < row.childModel.count && c < columns; ++c) {
                let cell = row.childModel.at(c)
                let natural = measureFont.advanceWidth(cell.plainText)
                    + cellPadding * 2 + 4
                widths[c] = Math.max(widths[c],
                                     Math.min(maxColumnWidth, Math.ceil(natural)))
            }
        }
        return widths
    }

    readonly property var colWidths: computeColumnWidths()

    readonly property real tableWidth: {
        let total = 0
        for (let i = 0; i < colWidths.length; ++i)
            total += colWidths[i]
        return total
    }

    width: root.wraps ? root.availableWidth : tableGrid.width
    implicitHeight: topMargin + tableFlick.height + bottomMargin
    height: implicitHeight

    Flickable {
        id: tableFlick
        y: root.topMargin
        width: root.wraps ? root.width : root.tableWidth
        height: tableGrid.height
        contentWidth: tableGrid.width
        contentHeight: tableGrid.height
        interactive: root.wraps && tableGrid.width > root.width
        flickableDirection: Flickable.HorizontalFlick
        boundsBehavior: Flickable.StopAtBounds
        clip: root.wraps

        GridLayout {
            id: tableGrid
            x: 0
            y: 0
            columns: Math.max(1, root.node.columns)
            rowSpacing: 0
            columnSpacing: 0
            width: root.tableWidth
            height: implicitHeight

            Repeater {
                model: root.cellModel

                MarkNodeComponent {
                    id: cellLoader
                    required property var modelData
                    required property int index

                    node: modelData.cellNode
                    renderMark: root.renderMark

                    Layout.preferredWidth: root.colWidths.length > modelData.colIndex
                        ? root.colWidths[modelData.colIndex] : 48
                    Layout.minimumWidth: Layout.preferredWidth
                    Layout.maximumWidth: Layout.preferredWidth
                    Layout.fillWidth: false
                    Layout.fillHeight: true
                    Layout.preferredHeight: item && item.implicitHeight !== undefined
                        ? item.implicitHeight : 0

                    onLoaded: {
                        if (!item)
                            return
                        item.width = Qt.binding(function() { return cellLoader.width })
                        item.height = Qt.binding(function() { return cellLoader.height })
                    }
                }
            }
        }
    }
}
