import QtQuick
import QtQuick.Controls
import RenderMark

/**
 * @brief 按可见区域动态创建渲染块的列表视图
 */
ListView {
    id: root

    required property MarkRenderHost renderMark
    property bool animate: true
    readonly property real maxContentWidth: _maxContentWidth
    property real _maxContentWidth: 0
    property int _generation: 0

    contentWidth: Math.max(root.width, root._maxContentWidth)
    rightMargin: verticalScrollBar.visible ? verticalScrollBar.width : 0
    bottomMargin: horizontalScrollBar.visible ? horizontalScrollBar.height : 0
    spacing: 8
    clip: true

    ScrollBar.vertical: ScrollBar { id: verticalScrollBar }
    ScrollBar.horizontal: ScrollBar { id: horizontalScrollBar }

    onModelChanged: {
        _resetContentWidth()
        Qt.callLater(_refreshDelegateWidths)
    }

    delegate: Component {
        MarkNodeComponent {
            property int _delegateGeneration: 0
            required property int index

            renderMark: root.renderMark
            opacity: root.animate ? 0 : 1

            onWidthChanged: {
                root._recordDelegateWidth(width, _delegateGeneration)
            }
            Component.onCompleted: {
                _delegateGeneration = root._generation
                root._recordDelegateWidth(width, _delegateGeneration)
                if (root.animate)
                    opacity = 1
            }

            Behavior on opacity {
                enabled: root.animate
                SequentialAnimation {
                    PauseAnimation { duration: Math.max(0, Math.min(index * 40, 600)) }
                    NumberAnimation {
                        duration: 250
                        easing.type: Easing.OutQuad
                    }
                }
            }
        }
    }

    Connections {
        target: root.model || null

        function onModelAboutToBeReset() {
            root._resetContentWidth()
        }
        function onModelReset() {
            Qt.callLater(root._refreshDelegateWidths)
        }
    }

    function _resetContentWidth() {
        ++_generation
        _maxContentWidth = 0
    }

    function _refreshDelegateWidths() {
        for (let i = 0; i < contentItem.children.length; ++i) {
            let delegate = contentItem.children[i]
            if (delegate._delegateGeneration === undefined)
                continue
            delegate._delegateGeneration = _generation
            _recordDelegateWidth(delegate.width, _generation)
        }
    }

    function _recordDelegateWidth(width, generation) {
        if (generation === _generation && width > _maxContentWidth)
            _maxContentWidth = width
    }
}
