import QtQuick
import RenderMark

/**
 * @brief 按可见区域动态创建渲染块的列表视图
 */
ListView {
    id: root

    required property MarkRenderHost renderMark

    spacing: 8
    clip: true

    delegate: MarkNodeComponent {
        renderMark: root.renderMark
    }
}
