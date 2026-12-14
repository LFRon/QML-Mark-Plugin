#include "MarkRenderProjection.h"

namespace {

void appendProjectedRows(const MarkNodeModel &model,
                         const QSet<QString> &transparentTypes,
                         QVector<MarkNodeRow> &rows)
{
    for (int i = 0; i < model.rowCount(); ++i) {
        const MarkNodeRow *row = model.rowAt(i);
        if (!row)
            continue;

        if (row->childModel && transparentTypes.contains(row->type)) {
            appendProjectedRows(*row->childModel, transparentTypes, rows);
        } else {
            rows.append(*row);
        }
    }
}

} // namespace

QVector<MarkNodeRow> MarkRenderProjection::project(
    const MarkNodeModel &model, const QSet<QString> &transparentTypes)
{
    QVector<MarkNodeRow> rows;
    appendProjectedRows(model, transparentTypes, rows);
    return rows;
}
