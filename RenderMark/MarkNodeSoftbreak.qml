pragma ComponentBehavior: Bound

import QtQuick

/**
 * @brief 软换行（softbreak）渲染组件
 *
 * 渲染为一个空格，保持行内文本连续性。
 */
Text {
    id: root

    required property var node
    required property var renderMark
    readonly property var astStyle: renderMark.style

    text: " "

    color: root.astStyle.textStyle.color

    font.pixelSize: root.astStyle.textStyle.fontSize
}
