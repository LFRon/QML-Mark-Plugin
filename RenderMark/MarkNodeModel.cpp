#include "MarkNodeModel.h"

#include <QModelIndex>

MarkNodeModel::MarkNodeModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int MarkNodeModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return _rows.size();
}

QVariant MarkNodeModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= _rows.size())
        return QVariant();

    const MarkNodeRow &row = _rows.at(index.row());
    switch (role) {
    case TypeRole:
        return row.type;
    case ContentRole:
        return row.content;
    case PlainTextRole:
        return row.plainText;
    case LanguageRole:
        return row.language;
    case UrlRole:
        return row.url;
    case TitleRole:
        return row.title;
    case LevelRole:
        return row.level;
    case OrderedRole:
        return row.ordered;
    case StartRole:
        return row.start;
    case IsTasklistRole:
        return row.type == QStringLiteral("tasklist");
    case TasklistCheckedRole:
        return row.tasklistChecked;
    case ColumnsRole:
        return row.columns;
    case AlignmentsRole:
        return row.alignments;
    case IsHeaderRole:
        return row.isHeader;
    case AlignmentRole:
        return row.alignment;
    case BoldRole:
        return row.bold;
    case ItalicRole:
        return row.italic;
    case StrikeoutRole:
        return row.strikeout;
    case UnderlineRole:
        return row.underline;
    case HeadingLevelRole:
        return row.headingLevel;
    case ColorKindRole:
        return row.colorKind;
    case InListRole:
        return row.inList;
    case ListOrderedRole:
        return row.listOrdered;
    case ListStartRole:
        return row.listStart;
    case IndexInParentRole:
        return row.indexInParent;
    case BlockQuoteDepthRole:
        return row.blockQuoteDepth;
    case SoleMathFormulaRole:
        return row.soleMathFormula;
    case SoleImageUrlRole:
        return row.soleImageUrl;
    case FootnoteLabelRole:
        return row.footnoteLabel;
    case FootnoteIndexRole:
        return row.footnoteIndex;
    case FootnoteRefIndexRole:
        return row.footnoteRefIndex;
    case ListTightRole:
        return row.listTight;
    case ListDelimiterRole:
        return row.listDelimiter;
    case InTightListRole:
        return row.inTightList;
    case ListDepthRole:
        return row.listDepth;
    case ChildModelRole:
        return QVariant::fromValue(static_cast<QObject *>(row.childModel));
    case NodeRole:
        return QVariant::fromValue(row);
    }
    return QVariant();
}

QHash<int, QByteArray> MarkNodeModel::roleNames() const
{
    static const QHash<int, QByteArray> names = {
        {TypeRole, "type"},
        {ContentRole, "content"},
        {PlainTextRole, "plainText"},
        {LanguageRole, "language"},
        {UrlRole, "url"},
        {TitleRole, "title"},
        {LevelRole, "level"},
        {OrderedRole, "ordered"},
        {StartRole, "start"},
        {IsTasklistRole, "isTasklist"},
        {TasklistCheckedRole, "tasklistChecked"},
        {ColumnsRole, "columns"},
        {AlignmentsRole, "alignments"},
        {IsHeaderRole, "isHeader"},
        {AlignmentRole, "alignment"},
        {BoldRole, "bold"},
        {ItalicRole, "italic"},
        {StrikeoutRole, "strikeout"},
        {UnderlineRole, "underline"},
        {HeadingLevelRole, "headingLevel"},
        {ColorKindRole, "colorKind"},
        {InListRole, "inList"},
        {ListOrderedRole, "listOrdered"},
        {ListStartRole, "listStart"},
        {IndexInParentRole, "indexInParent"},
        {BlockQuoteDepthRole, "blockQuoteDepth"},
        {SoleMathFormulaRole, "soleMathFormula"},
        {SoleImageUrlRole, "soleImageUrl"},
        {FootnoteLabelRole, "footnoteLabel"},
        {FootnoteIndexRole, "footnoteIndex"},
        {FootnoteRefIndexRole, "footnoteRefIndex"},
        {ListTightRole, "listTight"},
        {ListDelimiterRole, "listDelimiter"},
        {InTightListRole, "inTightList"},
        {ListDepthRole, "listDepth"},
        {ChildModelRole, "childModel"},
        {NodeRole, "node"},
    };
    return names;
}

int MarkNodeModel::count() const
{
    return _rows.size();
}

MarkNodeRow MarkNodeModel::at(int row) const
{
    if (row < 0 || row >= _rows.size())
        return MarkNodeRow();
    return _rows.at(row);
}

void MarkNodeModel::appendRow(const MarkNodeRow &row)
{
    if (row.childModel)
        row.childModel->setParent(this);

    beginInsertRows(QModelIndex(), _rows.size(), _rows.size());
    _rows.append(row);
    endInsertRows();
    emit countChanged();
}

void MarkNodeModel::replaceRowWithRows(int row, const QVector<MarkNodeRow> &rows)
{
    if (row < 0 || row >= _rows.size())
        return;

    for (const MarkNodeRow &entry : rows) {
        if (entry.childModel)
            entry.childModel->setParent(this);
    }

    beginResetModel();
    _rows.removeAt(row);
    for (int i = 0; i < rows.size(); ++i)
        _rows.insert(row + i, rows[i]);
    endResetModel();
    emit countChanged();
}

MarkNodeRow *MarkNodeModel::rowAt(int row)
{
    if (row < 0 || row >= _rows.size())
        return nullptr;
    return &_rows[row];
}

const MarkNodeRow *MarkNodeModel::rowAt(int row) const
{
    if (row < 0 || row >= _rows.size())
        return nullptr;
    return &_rows.at(row);
}

void MarkNodeModel::setContent(int row, const QString &content)
{
    if (MarkNodeRow *data = rowAt(row)) {
        if (data->content == content)
            return;
        data->content = content;
        emit dataChanged(index(row, 0), index(row, 0), {ContentRole});
    }
}

void MarkNodeModel::setUrl(int row, const QString &url)
{
    if (MarkNodeRow *data = rowAt(row)) {
        if (data->url == url)
            return;
        data->url = url;
        emit dataChanged(index(row, 0), index(row, 0), {UrlRole});
    }
}

void MarkNodeModel::setTitle(int row, const QString &title)
{
    if (MarkNodeRow *data = rowAt(row)) {
        if (data->title == title)
            return;
        data->title = title;
        emit dataChanged(index(row, 0), index(row, 0), {TitleRole});
    }
}

void MarkNodeModel::setPlainText(int row, const QString &plainText)
{
    if (MarkNodeRow *data = rowAt(row)) {
        if (data->plainText == plainText)
            return;
        data->plainText = plainText;
        emit dataChanged(index(row, 0), index(row, 0), {PlainTextRole});
    }
}

void MarkNodeModel::setSoleMathFormula(int row, const QString &formula)
{
    if (MarkNodeRow *data = rowAt(row)) {
        if (data->soleMathFormula == formula)
            return;
        data->soleMathFormula = formula;
        emit dataChanged(index(row, 0), index(row, 0), {SoleMathFormulaRole});
    }
}

void MarkNodeModel::setSoleImageUrl(int row, const QString &url)
{
    if (MarkNodeRow *data = rowAt(row)) {
        if (data->soleImageUrl == url)
            return;
        data->soleImageUrl = url;
        emit dataChanged(index(row, 0), index(row, 0), {SoleImageUrlRole});
    }
}
