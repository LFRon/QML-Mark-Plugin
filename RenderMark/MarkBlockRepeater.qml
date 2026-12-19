import QtQuick
import RenderMark

/**
 * @brief 创建全部渲染块并跟随内容尺寸的全量视图
 */
Column {
    id: root

    required property MarkRenderModel model
    required property MarkRenderHost renderMark
    property bool animate: true

    width: root.renderMark && root.renderMark.wrapContent
        ? root.renderMark.width : childrenRect.width
    height: childrenRect.height
    spacing: 0

    Repeater {
        model: root.model

        delegate: Component {
            MarkNodeComponent {
                id: markDelegate

                required property int index

                renderMark: root.renderMark
                opacity: root.animate ? 0 : 1

                Component.onCompleted: {
                    if (root.animate)
                        opacity = 1
                }

                Behavior on opacity {
                    enabled: root.animate
                    SequentialAnimation {
                        PauseAnimation { duration: Math.max(0, Math.min(markDelegate.index * 40, 600)) }
                        NumberAnimation {
                            duration: 250
                            easing.type: Easing.OutQuad
                        }
                    }
                }
            }
        }
    }
}
