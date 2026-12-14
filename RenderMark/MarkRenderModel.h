#pragma once

#include "rendermark_export.h"
#include "MarkNodeModel.h"

#include <QAbstractListModel>
#include <QPointer>
#include <QVector>
#include <QtQmlIntegration/qqmlintegration.h>

class MarkTree;

/**
 * @brief 面向视图的有序渲染块列表
 *
 * 职责：保存渲染行并通过统一 node role 暴露。
 * 不负责：修改数据原型或接管其子模型所有权。
 * 生命周期：由 QObject 父对象或 QML 引擎管理；childModel 仍归数据原型。
 */
class RENDERMARK_EXPORT MarkRenderModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(MarkTree *tree READ tree WRITE setTree NOTIFY treeChanged)
    Q_PROPERTY(QStringList transparentTypes READ transparentTypes WRITE setTransparentTypes
               NOTIFY transparentTypesChanged)

public:
    enum Role : int {
        NodeRole = Qt::UserRole + 1
    };
    Q_ENUM(Role)

    explicit MarkRenderModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const;

    /** @return 行数据副本；越界返回 type 为空的默认值 */
    Q_INVOKABLE MarkNodeRow at(int row) const;

    /** @brief 追加渲染行；childModel 的 QObject 父对象保持不变 */
    void appendRow(const MarkNodeRow &row);

    MarkTree *tree() const;
    void setTree(MarkTree *tree);

    QStringList transparentTypes() const;
    void setTransparentTypes(const QStringList &types);

signals:
    void countChanged();
    void treeChanged();
    void transparentTypesChanged();

private:
    void rebuild();

    QVector<MarkNodeRow> _rows;
    QPointer<MarkTree> _tree;
    QStringList _transparentTypes;
};
