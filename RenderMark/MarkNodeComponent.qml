import QtQuick

/**
 * @brief AST 节点分发器
 *
 * 按 node.type 从 renderMark.nodeSources 取渲染文件，通过 setSource 在创建时
 * 直接传入 node / renderMark。
 */
Loader {
    id: root

    /** @brief 模型行快照（role 组装出的只读对象） */
    required property var node

    required property var renderMark

    /** 按当前 node.type 取渲染文件，并在创建时注入属性 */
    function _load() {
        var url = root.renderMark.nodeSources[root.node.type] || ""
        if (url)
            root.setSource(url, { node: root.node, renderMark: root.renderMark })
        else
            root.setSource("")
    }

    Component.onCompleted: _load()
    onNodeChanged: _load()
    onRenderMarkChanged: _load()
}
