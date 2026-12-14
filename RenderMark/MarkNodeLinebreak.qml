pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief 硬换行（linebreak）渲染组件
 *
 * 行内换行占位符，当前在 Row 布局中暂以零尺寸占位。
 */
Item {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark
    readonly property var astStyle: renderMark.style

    width: 0
    height: 0
}
