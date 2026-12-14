import QtQuick
import RenderMark

/**
 * @brief 按可见区域动态创建渲染块的列表视图
 */
ListView {
    id: root

    required property MarkRenderHost renderMark
    readonly property real maxContentWidth: _maxContentWidth
    property real _maxContentWidth: 0
    property int _generation: 0

    contentWidth: Math.max(root.width, root._maxContentWidth)
    spacing: 8
    clip: true

    onModelChanged: _resetContentWidth()

    delegate: Component {
        MarkNodeComponent {
            property int _delegateGeneration: 0

            renderMark: root.renderMark

            onImplicitWidthChanged: {
                root._recordDelegateWidth(implicitWidth, _delegateGeneration)
            }
            Component.onCompleted: {
                _delegateGeneration = root._generation
                root._recordDelegateWidth(implicitWidth, _delegateGeneration)
            }
        }
    }

    Connections {
        target: root.model

        function onModelAboutToBeReset() {
            root._resetContentWidth()
        }
    }

    function _resetContentWidth() {
        ++_generation
        _maxContentWidth = 0
    }

    function _recordDelegateWidth(width, generation) {
        if (generation === _generation && width > _maxContentWidth)
            _maxContentWidth = width
    }
}
