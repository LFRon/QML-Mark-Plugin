#include "MarkTree.h"

#include <algorithm>

namespace {

int modelDepth(const MarkNodeModel *model)
{
    int maxDepth = 0;
    for (int i = 0; i < model->count(); ++i) {
        const MarkNodeRow *row = model->rowAt(i);
        int depth = 1;
        if (row->childModel)
            depth += modelDepth(row->childModel);
        maxDepth = std::max(maxDepth, depth);
    }
    return maxDepth;
}

void collectFlatten(const MarkNodeModel *model, QVariantList &out)
{
    for (int i = 0; i < model->count(); ++i) {
        const MarkNodeRow *row = model->rowAt(i);
        out.append(model->at(i));
        if (row->childModel)
            collectFlatten(row->childModel, out);
    }
}

/**
 * @brief 追加一行的文本表示
 * @param indent 当前行的缩进层级（document 为 0）
 */
void appendRowString(const MarkNodeModel *model, int row, QString &out, int indent)
{
    const MarkNodeRow *data = model->rowAt(row);
    if (!data)
        return;

    out += QString(indent * 2, QLatin1Char(' ')) + data->type;

    if (data->type == QStringLiteral("heading")) {
        out += QStringLiteral(" (level=%1)").arg(data->level);
    } else if (data->type == QStringLiteral("code_block") && !data->language.isEmpty()) {
        out += QStringLiteral(" [lang=%1]").arg(data->language);
    } else if (data->type == QStringLiteral("link") || data->type == QStringLiteral("image")) {
        out += QStringLiteral(" (url=%1)").arg(data->url);
    } else if (data->type == QStringLiteral("list")) {
        out += QStringLiteral(" (ordered=%1, start=%2)").arg(data->ordered).arg(data->start);
    } else if (data->type == QStringLiteral("table")) {
        out += QStringLiteral(" (cols=%1)").arg(data->columns);
    } else if (!data->content.isEmpty()) {
        out += QStringLiteral(": \"%1\"").arg(data->content);
    }
    out += QLatin1Char('\n');

    if (!data->childModel)
        return;
    for (int i = 0; i < data->childModel->count(); ++i)
        appendRowString(data->childModel, i, out, indent + 1);
}

} // namespace

MarkTree::MarkTree(QObject *parent)
    : MarkNodeModel(parent)
{
}

int MarkTree::depth() const
{
    if (count() == 0)
        return 0;
    return 1 + modelDepth(this);
}

QVariantList MarkTree::flatten() const
{
    QVariantList result;
    collectFlatten(this, result);
    return result;
}

QVariantList MarkTree::findAll(const QString &type) const
{
    const QVariantList flat = flatten();
    QVariantList result;
    for (const QVariant &entry : flat) {
        const QVariantMap map = entry.toMap();
        if (map.value(QStringLiteral("type")).toString() == type)
            result.append(map);
    }
    return result;
}

QVariantMap MarkTree::findFirst(const QString &type) const
{
    const QVariantList flat = flatten();
    for (const QVariant &entry : flat) {
        const QVariantMap map = entry.toMap();
        if (map.value(QStringLiteral("type")).toString() == type)
            return map;
    }
    return QVariantMap();
}

QString MarkTree::printTree() const
{
    if (count() == 0)
        return QStringLiteral("(empty tree)\n");

    QString result = QStringLiteral("document\n");
    for (int i = 0; i < count(); ++i)
        appendRowString(this, i, result, 1);
    return result;
}
