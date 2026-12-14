#include "MarkRenderModel.h"

#include "MarkRenderProjection.h"
#include "MarkTree.h"

MarkRenderModel::MarkRenderModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int MarkRenderModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return _rows.size();
}

QVariant MarkRenderModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= _rows.size()
        || role != NodeRole) {
        return QVariant();
    }
    return QVariant::fromValue(_rows.at(index.row()));
}

QHash<int, QByteArray> MarkRenderModel::roleNames() const
{
    static const QHash<int, QByteArray> names = {{NodeRole, "node"}};
    return names;
}

int MarkRenderModel::count() const
{
    return _rows.size();
}

MarkNodeRow MarkRenderModel::at(int row) const
{
    if (row < 0 || row >= _rows.size())
        return MarkNodeRow();
    return _rows.at(row);
}

void MarkRenderModel::appendRow(const MarkNodeRow &row)
{
    beginInsertRows(QModelIndex(), _rows.size(), _rows.size());
    _rows.append(row);
    endInsertRows();
    emit countChanged();
}

MarkTree *MarkRenderModel::tree() const
{
    return _tree.data();
}

void MarkRenderModel::setTree(MarkTree *tree)
{
    if (_tree == tree)
        return;

    if (_tree)
        disconnect(_tree.data(), nullptr, this, nullptr);

    _tree = tree;
    if (_tree) {
        connect(_tree.data(), &QObject::destroyed, this, [this]() {
            _tree = nullptr;
            rebuild();
            emit treeChanged();
        });
    }

    rebuild();
    emit treeChanged();
}

QStringList MarkRenderModel::transparentTypes() const
{
    return _transparentTypes;
}

void MarkRenderModel::setTransparentTypes(const QStringList &types)
{
    if (_transparentTypes == types)
        return;

    _transparentTypes = types;
    rebuild();
    emit transparentTypesChanged();
}

void MarkRenderModel::rebuild()
{
    QSet<QString> transparentTypes;
    for (const QString &type : _transparentTypes)
        transparentTypes.insert(type);

    beginResetModel();
    _rows.clear();
    if (_tree)
        _rows = MarkRenderProjection::project(*_tree, transparentTypes);
    endResetModel();
    emit countChanged();
}
