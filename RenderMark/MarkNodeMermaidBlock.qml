pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief Native renderer for simple Mermaid flowcharts.
 *
 * Markdown itself only specifies fenced code blocks; a fenced block with the
 * `mermaid` info string is a common renderer extension. This component lays
 * out flowchart/graph declarations (LR/RL/TD/TB/BT) with native Qt Quick
 * items and a Canvas for edges, without WebEngine or external binaries.
 * Unsupported diagrams fall back to showing their source as a code block.
 */
Item {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark
    property real availableWidth: -1

    readonly property var astStyle: renderMark.style
    readonly property real topMargin: astStyle.codeBlockStyle.topMargin
    readonly property real bottomMargin: astStyle.codeBlockStyle.bottomMargin
    readonly property real padding: astStyle.codeBlockStyle.padding
    readonly property string monoFamily: astStyle.codeBlockStyle.fontFamily
        ? astStyle.codeBlockStyle.fontFamily : "monospace"
    readonly property real layoutWidth: root.availableWidth > 0
        ? root.availableWidth
        : (root.renderMark && root.renderMark.wrapContent
           ? root.renderMark.width : 0)
    readonly property bool wraps: root.renderMark && root.renderMark.wrapContent
        && root.layoutWidth > 0
    readonly property int fontPx: Math.max(11,
        Math.round((astStyle.codeBlockStyle.fontSize || 14) * 0.92))
    readonly property color edgeColor: astStyle.tableStyle.borderColor
    readonly property color boxBorderColor: astStyle.tableStyle.borderColor
    readonly property color boxBackground: astStyle.codeBlockStyle.background
    readonly property color textColor: astStyle.codeBlockStyle.color
    readonly property string source: root.node.content

    FontMetrics {
        id: labelMetrics
        font.pixelSize: root.fontPx
    }

    onEdgeColorChanged: edgeCanvas.requestPaint()
    onBoxBorderColorChanged: edgeCanvas.requestPaint()
    onDiagramChanged: Qt.callLater(edgeCanvas.requestPaint)

    /**
     * Parse the supported subset of Mermaid flowchart syntax.
     * Returns { ok, direction, order, nodes, edges }.
     */
    function parseDiagram(text) {
        var result = {
            ok: false,
            direction: "LR",
            order: [],
            nodes: {},
            edges: []
        }
        var lines = String(text || "").replace(/\r/g, "").split("\n")

        function ensureNode(id, label) {
            if (!id)
                return null
            if (!result.nodes[id]) {
                result.nodes[id] = { id: id, label: label !== undefined && label !== "" ? label : id }
                result.order.push(id)
            } else if (label !== undefined && label !== "") {
                result.nodes[id].label = label
            }
            return result.nodes[id]
        }

        function readQuotedOrRaw(raw) {
            var value = String(raw || "").trim()
            if (value.length >= 2) {
                var first = value.charAt(0)
                var last = value.charAt(value.length - 1)
                if ((first === "\"" && last === "\"")
                        || (first === "'" && last === "'")) {
                    value = value.substring(1, value.length - 1)
                    value = value.replace(/\\"/g, "\"")
                                 .replace(/\\'/g, "'")
                                 .replace(/\\\\/g, "\\")
                }
            }
            return value
        }

        function parseNodeAt(line, start) {
            var n = line.length
            var p = start
            while (p < n && /\s/.test(line.charAt(p)))
                ++p
            if (p >= n)
                return null
            var idMatch = /^[A-Za-z0-9_][A-Za-z0-9_]*/.exec(line.substring(p))
            if (!idMatch)
                return null
            var id = idMatch[0]
            p += id.length
            var q = p
            while (q < n && /\s/.test(line.charAt(q)))
                ++q
            var label = undefined
            var open = ""
            var close = ""
            var ch = q < n ? line.charAt(q) : ""
            if (ch === "[") {
                if (line.substr(q, 2) === "[[") { open = "[["; close = "]]"; }
                else if (line.substr(q, 2) === "[(") { open = "[("; close = ")]"; }
                else { open = "["; close = "]"; }
            } else if (ch === "(") {
                if (line.substr(q, 2) === "((") { open = "(("; close = "))"; }
                else if (line.substr(q, 2) === "([") { open = "(["; close = "])"; }
                else { open = "("; close = ")"; }
            } else if (ch === "{") {
                if (line.substr(q, 2) === "{{") { open = "{{"; close = "}}"; }
                else { open = "{"; close = "}"; }
            } else if (ch === ">") {
                open = ">"; close = "]";
            }
            if (open !== "") {
                var labelStart = q + open.length
                var labelEnd = line.indexOf(close, labelStart)
                if (labelEnd < 0) {
                    p = q + open.length
                } else {
                    var raw = line.substring(labelStart, labelEnd)
                    // Mermaid allows a quoted label inside [...] / (...).
                    label = readQuotedOrRaw(raw)
                    p = labelEnd + close.length
                }
            }
            return { id: id, label: label, next: p }
        }

        function parseArrow(line, start) {
            var n = line.length
            var p = start
            while (p < n && /\s/.test(line.charAt(p)))
                ++p
            if (p >= n)
                return null
            var rest = line.substring(p)
            var label = ""
            var consumed = 0
            // Arrow with a |label| segment: -->|text|, ---|text|, ==>, -.->, ~~~
            var m = /^([<]?(?:-{2,}|={2,}|-\.+-?|~{3,}))\s*\|([^|]*)\|/.exec(rest)
            if (m) {
                consumed = m[0].length
                label = m[2].trim()
            } else {
                // Arrow with inline text: -- text --> or == text ==>
                m = /^(-{2,}|={2,})\s+([^|<>=-][^<>]*?)\s+(-{2,}>|={2,}>|-{2,})/.exec(rest)
                if (m) {
                    consumed = m[0].length
                    label = m[2].trim()
                } else {
                    m = /^([<]?(?:-{2,}>?|={2,}>?|-\.+-?>?|~{3,}))/.exec(rest)
                    if (!m)
                        return null
                    consumed = m[0].length
                }
            }
            return { label: label, next: p + consumed }
        }

        for (var li = 0; li < lines.length; ++li) {
            var line = lines[li].trim()
            if (line === "" || line.indexOf("%%") === 0)
                continue
            var directionMatch = /^(flowchart|graph)\s+(LR|RL|TD|TB|BT)\b/i.exec(line)
            if (directionMatch) {
                result.direction = directionMatch[2].toUpperCase()
                continue
            }
            if (/^(flowchart|graph)\s*$/i.test(line))
                continue
            if (/^(subgraph|end|classDef|class|style|linkStyle|click)\b/i.test(line))
                continue

            var statements = line.split(";")
            for (var si = 0; si < statements.length; ++si) {
                var stmt = statements[si].trim()
                if (stmt === "")
                    continue
                var pos = 0
                var firstNode = parseNodeAt(stmt, pos)
                if (!firstNode) {
                    // A statement with no node (for example Mermaid metadata)
                    // is ignored; the whole block only falls back when nothing
                    // usable was parsed.
                    continue
                }
                ensureNode(firstNode.id, firstNode.label)
                var current = firstNode
                pos = firstNode.next
                var guard = 0
                while (pos < stmt.length && guard++ < 256) {
                    var arrow = parseArrow(stmt, pos)
                    if (!arrow)
                        break
                    var nextNode = parseNodeAt(stmt, arrow.next)
                    if (!nextNode)
                        break
                    ensureNode(nextNode.id, nextNode.label)
                    result.edges.push({
                        from: current.id,
                        to: nextNode.id,
                        label: arrow.label
                    })
                    current = nextNode
                    pos = nextNode.next
                }
            }
        }

        result.ok = result.order.length > 0
        return result
    }

    /**
     * Lay out parsed nodes into absolute positions within the diagram box.
     */
    function buildLayout(diagram, wrapWidth) {
        var empty = {
            ok: false,
            direction: diagram ? diagram.direction : "LR",
            boxes: [],
            edges: [],
            width: 0,
            height: 0,
            lookup: {}
        }
        if (!diagram || !diagram.ok)
            return empty

        var order = diagram.order
        var edges = diagram.edges
        var rank = {}
        var i = 0
        for (i = 0; i < order.length; ++i)
            rank[order[i]] = 0
        var iterations = Math.min(order.length + 1, 64)
        for (i = 0; i < iterations; ++i) {
            var changed = false
            for (var e = 0; e < edges.length; ++e) {
                var a = edges[e].from
                var b = edges[e].to
                if (rank[a] === undefined || rank[b] === undefined)
                    continue
                var candidate = rank[a] + 1
                if (candidate > rank[b] && candidate < 64) {
                    rank[b] = candidate
                    changed = true
                }
            }
            if (!changed)
                break
        }

        var maxRank = 0
        for (i = 0; i < order.length; ++i)
            maxRank = Math.max(maxRank, rank[order[i]] || 0)
        var rankCount = maxRank + 1
        var byRank = []
        for (i = 0; i < rankCount; ++i)
            byRank.push([])
        for (i = 0; i < order.length; ++i) {
            var id = order[i]
            byRank[rank[id] || 0].push(id)
        }

        var gap = 44
        var maxBoxWidth = 240
        if (wrapWidth > 0) {
            maxBoxWidth = Math.max(84, Math.min(240,
                Math.floor((wrapWidth - 32) / Math.max(1, rankCount)) - gap))
        }
        var boxes = []
        var lookup = {}
        for (i = 0; i < order.length; ++i) {
            var nodeId = order[i]
            var label = String(diagram.nodes[nodeId].label || nodeId)
            var textWidth = labelMetrics.advanceWidth(label)
            var boxWidth = Math.max(96, Math.min(maxBoxWidth,
                Math.ceil(textWidth + 44)))
            var maxTextWidth = Math.max(32, boxWidth - 28)
            var lines = 1
            var parts = label.split("\n")
            for (var pi = 0; pi < parts.length; ++pi) {
                lines = Math.max(lines, Math.max(1,
                    Math.ceil(labelMetrics.advanceWidth(parts[pi]) / maxTextWidth)))
            }
            var boxHeight = Math.max(44, Math.round(lines * root.fontPx * 1.4) + 22)
            var box = {
                id: nodeId,
                label: label,
                rank: rank[nodeId] || 0,
                x: 0,
                y: 0,
                width: boxWidth,
                height: boxHeight
            }
            boxes.push(box)
            lookup[nodeId] = box
        }

        var direction = diagram.direction
        var horizontal = direction === "LR" || direction === "RL"
        var totalWidth = 0
        var totalHeight = 0
        if (horizontal) {
            var colWidths = []
            var colHeights = []
            for (var c = 0; c < rankCount; ++c) {
                var maxW = 84
                var stackH = 0
                for (var j = 0; j < byRank[c].length; ++j) {
                    var b = lookup[byRank[c][j]]
                    maxW = Math.max(maxW, b.width)
                    stackH += b.height + (j > 0 ? 18 : 0)
                }
                colWidths.push(maxW)
                colHeights.push(stackH)
            }
            totalWidth = 0
            for (c = 0; c < rankCount; ++c)
                totalWidth += colWidths[c]
            totalWidth += gap * Math.max(0, rankCount - 1)
            totalHeight = 0
            for (c = 0; c < rankCount; ++c)
                totalHeight = Math.max(totalHeight, colHeights[c])
            if (wrapWidth > 0 && totalWidth > wrapWidth && rankCount > 1) {
                var widthSum = 0
                for (c = 0; c < rankCount; ++c)
                    widthSum += colWidths[c]
                gap = Math.max(18, Math.floor((wrapWidth - widthSum)
                                              / Math.max(1, rankCount - 1)))
                totalWidth = widthSum + gap * Math.max(0, rankCount - 1)
            }
            var canvasW = wrapWidth > 0 ? wrapWidth : totalWidth
            var offsetX = Math.max(0, Math.floor((canvasW - totalWidth) / 2))
            var colX = offsetX
            for (var colStep = 0; colStep < rankCount; ++colStep) {
                var colRank = (direction === "RL")
                    ? (rankCount - 1 - colStep) : colStep
                var usedColWidth = colWidths[colRank]
                var stackY = Math.max(0,
                    Math.floor((totalHeight - colHeights[colRank]) / 2))
                var rankBoxes = byRank[colRank]
                for (j = 0; j < rankBoxes.length; ++j) {
                    var itemBox = lookup[rankBoxes[j]]
                    itemBox.x = colX + Math.floor((usedColWidth - itemBox.width) / 2)
                    itemBox.y = stackY
                    stackY += itemBox.height + 18
                }
                colX += usedColWidth + gap
            }
        } else {
            var rowHeights = []
            var rowWidths = []
            for (var r = 0; r < rankCount; ++r) {
                var maxH = 40
                var rowW = 0
                for (var k = 0; k < byRank[r].length; ++k) {
                    var rkBox = lookup[byRank[r][k]]
                    maxH = Math.max(maxH, rkBox.height)
                    rowW += rkBox.width + (k > 0 ? 24 : 0)
                }
                rowHeights.push(maxH)
                rowWidths.push(rowW)
            }
            totalWidth = 0
            totalHeight = 0
            for (r = 0; r < rankCount; ++r) {
                totalWidth = Math.max(totalWidth, rowWidths[r])
                totalHeight += rowHeights[r]
            }
            totalHeight += 30 * Math.max(0, rankCount - 1)
            var canvasWd = wrapWidth > 0 ? wrapWidth : totalWidth
            var yOffset = 0
            for (var step = 0; step < rankCount; ++step) {
                var rowRank = (direction === "BT") ? (rankCount - 1 - step) : step
                var rowBoxes = byRank[rowRank]
                var rowW = rowWidths[rowRank]
                var startX = Math.floor((canvasWd - rowW) / 2)
                var xCursor = startX
                for (k = 0; k < rowBoxes.length; ++k) {
                    var cell = lookup[rowBoxes[k]]
                    cell.x = xCursor
                    var rh = rowHeights[rowRank]
                    cell.y = yOffset + Math.floor((rh - cell.height) / 2)
                    xCursor += cell.width + 24
                }
                yOffset += rowHeights[rowRank] + 30
            }
            var layoutCanvasW = canvasWd
            var layoutHeight = totalHeight
            var layoutEdges = buildEdges(diagram, lookup, direction)
            return {
                ok: true,
                direction: direction,
                boxes: boxes,
                edges: layoutEdges,
                width: layoutCanvasW,
                height: layoutHeight,
                lookup: lookup
            }
        }

        var canvasFinalW = wrapWidth > 0 ? wrapWidth : totalWidth
        var layoutEdges2 = buildEdges(diagram, lookup, direction)
        return {
            ok: true,
            direction: direction,
            boxes: boxes,
            edges: layoutEdges2,
            width: canvasFinalW,
            height: totalHeight,
            lookup: lookup
        }
    }

    function buildEdges(diagram, lookup, direction) {
        var out = []
        for (var i = 0; i < diagram.edges.length; ++i) {
            var edge = diagram.edges[i]
            var from = lookup[edge.from]
            var to = lookup[edge.to]
            if (!from || !to)
                continue
            var x1 = 0, y1 = 0, x2 = 0, y2 = 0
            if (direction === "RL") {
                x1 = from.x
                y1 = from.y + from.height / 2
                x2 = to.x + to.width
                y2 = to.y + to.height / 2
            } else if (direction === "TD" || direction === "TB") {
                x1 = from.x + from.width / 2
                y1 = from.y + from.height
                x2 = to.x + to.width / 2
                y2 = to.y
            } else if (direction === "BT") {
                x1 = from.x + from.width / 2
                y1 = from.y
                x2 = to.x + to.width / 2
                y2 = to.y + to.height
            } else {
                x1 = from.x + from.width
                y1 = from.y + from.height / 2
                x2 = to.x
                y2 = to.y + to.height / 2
            }
            out.push({ x1: x1, y1: y1, x2: x2, y2: y2 })
        }
        return out
    }

    readonly property var parsed: parseDiagram(root.source)
    readonly property var diagram: buildLayout(root.parsed, root.wraps ? root.layoutWidth : 0)

    width: root.wraps ? root.layoutWidth : Math.max(1, root.diagram.width)
    implicitHeight: root.topMargin
        + (root.diagram.ok ? root.diagram.height
                           : fallbackText.implicitHeight + root.padding * 2)
        + root.bottomMargin
    height: implicitHeight

    Item {
        id: diagramArea
        visible: root.diagram.ok
        y: root.topMargin
        width: root.width
        height: root.diagram.ok ? root.diagram.height : 0

        Canvas {
            id: edgeCanvas
            anchors.fill: parent
            visible: root.diagram.ok && root.diagram.edges.length > 0
            onPaint: {
                var ctx = getContext("2d")
                ctx.clearRect(0, 0, width, height)
                if (!root.diagram || !root.diagram.ok)
                    return
                var edges = root.diagram.edges
                ctx.strokeStyle = String(root.edgeColor)
                ctx.fillStyle = String(root.edgeColor)
                ctx.lineWidth = 1.4
                ctx.lineCap = "round"
                for (var i = 0; i < edges.length; ++i) {
                    var edge = edges[i]
                    var angle = Math.atan2(edge.y2 - edge.y1, edge.x2 - edge.x1)
                    var tipX = edge.x2 - Math.cos(angle) * 2
                    var tipY = edge.y2 - Math.sin(angle) * 2
                    ctx.beginPath()
                    ctx.moveTo(edge.x1, edge.y1)
                    ctx.lineTo(tipX, tipY)
                    ctx.stroke()
                    var head = 7
                    ctx.beginPath()
                    ctx.moveTo(tipX, tipY)
                    ctx.lineTo(tipX - head * Math.cos(angle - 0.45),
                               tipY - head * Math.sin(angle - 0.45))
                    ctx.lineTo(tipX - head * Math.cos(angle + 0.45),
                               tipY - head * Math.sin(angle + 0.45))
                    ctx.closePath()
                    ctx.fill()
                }
            }
            onWidthChanged: requestPaint()
            onHeightChanged: requestPaint()
        }

        Repeater {
            model: root.diagram.boxes

            Rectangle {
                required property var modelData
                x: modelData.x
                y: modelData.y
                width: modelData.width
                height: modelData.height
                color: root.boxBackground
                border.color: root.boxBorderColor
                border.width: 1
                radius: 2

                Text {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    anchors.topMargin: 4
                    anchors.bottomMargin: 4
                    text: modelData.label
                    color: root.textColor
                    font.pixelSize: root.fontPx
                    wrapMode: Text.Wrap
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
    }

    Rectangle {
        id: fallbackRect
        visible: !root.diagram.ok
        y: root.topMargin
        width: root.wraps ? root.layoutWidth
                          : fallbackText.implicitWidth + root.padding * 2
        height: fallbackText.implicitHeight + root.padding * 2
        color: root.astStyle.codeBlockStyle.background
        radius: root.astStyle.codeBlockStyle.radius

        Text {
            id: fallbackText
            x: root.padding
            y: root.padding
            text: root.source
            color: root.textColor
            font.family: root.monoFamily
            font.pixelSize: root.astStyle.codeBlockStyle.fontSize
            textFormat: Text.PlainText
            wrapMode: root.wraps ? Text.Wrap : Text.NoWrap
            width: root.wraps ? Math.max(0, root.layoutWidth - root.padding * 2)
                              : implicitWidth
        }
    }
}
