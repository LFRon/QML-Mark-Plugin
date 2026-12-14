#pragma once

#include "rendermark_export.h"
#include "MarkNodeModel.h"

#include <QObject>
#include <QQmlEngine>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

/**
 * @brief AST 树容器（顶层模型）
 *
 * Mark::parse() / Mark::parseFile() 的返回结果。模型的行是 document 的直接
 * 子块，查询接口按前序在整棵模型树上执行。
 */
class RENDERMARK_EXPORT MarkTree : public MarkNodeModel
{
    Q_OBJECT
    QML_ELEMENT

public:
    explicit MarkTree(QObject *parent = nullptr);

    /**
     * @brief 整棵树的最大深度
     * @return document 记为 1；空树返回 0
     */
    Q_INVOKABLE int depth() const;

    /**
     * @brief 前序遍历展平整棵树
     * @return 每个元素的 role 快照（QVariantMap），可直接在 QML 中遍历
     */
    Q_INVOKABLE QVariantList flatten() const;

    /**
     * @brief 按类型收集所有节点
     * @param type 类型字符串，如 "heading"
     */
    Q_INVOKABLE QVariantList findAll(const QString &type) const;

    /**
     * @brief 查找第一个匹配类型的节点
     * @return role 快照；找不到返回空 map
     */
    Q_INVOKABLE QVariantMap findFirst(const QString &type) const;

    /**
     * @brief 打印整棵树的结构到字符串
     * @return 带缩进的文本表示，便于控制台或日志查看
     */
    Q_INVOKABLE QString printTree() const;
};
