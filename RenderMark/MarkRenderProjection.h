#pragma once

#include "MarkNodeModel.h"

#include <QSet>
#include <QVector>

/**
 * @brief 将层级数据原型投影为有序的渲染块序列
 *
 * 透明容器只展开子节点，其余节点连同原始子树作为一个渲染块输出。
 * 返回行持有 childModel 的非拥有指针，调用方必须保证原型模型存活。
 */
class RENDERMARK_EXPORT MarkRenderProjection
{
public:
    static QVector<MarkNodeRow> project(const MarkNodeModel &model,
                                        const QSet<QString> &transparentTypes);
};
