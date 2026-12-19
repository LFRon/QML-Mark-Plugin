#include "MarkTreeBuilder.h"
#include "MarkNodeModel.h"
#include "MarkTree.h"
#include "MathRenderer.h"

#include <QHash>
#include <QList>
#include <QRegularExpression>
#include <QVariantList>

#include <cmark-gfm-core-extensions.h>
#include <cmark-gfm.h>

namespace RenderMark::detail::MarkTreeBuilder {
namespace {

struct InlineStyle
{
    int headingLevel = 0;
    bool bold = false;
    bool italic = false;
    bool strikeout = false;
    bool underline = false;
    QString colorKind;
    bool inList = false;
    bool listOrdered = false;
    int listStart = 0;
    bool listTight = false;
    bool inTightList = false;
    QString listDelimiter = QStringLiteral(".");
    int listDepth = 0;
    int blockQuoteDepth = 0;
};

InlineStyle childStyle(const InlineStyle &style, const QString &type, int headingLevel,
                       bool ordered, int start, bool tight, const QString &delimiter)
{
    InlineStyle next = style;
    if (type == QStringLiteral("strong")) {
        next.bold = true;
        next.colorKind = QStringLiteral("strong");
    } else if (type == QStringLiteral("emph")) {
        next.italic = true;
        next.colorKind = QStringLiteral("emph");
    } else if (type == QStringLiteral("strikethrough")) {
        next.strikeout = true;
        next.colorKind = QStringLiteral("strikethrough");
    } else if (type == QStringLiteral("link")) {
        next.underline = true;
        next.colorKind = QStringLiteral("link");
    } else if (type == QStringLiteral("code")) {
        next.colorKind = QStringLiteral("code");
    }

    if (type == QStringLiteral("heading"))
        next.headingLevel = headingLevel;
    if (type == QStringLiteral("list")) {
        next.inList = true;
        next.listOrdered = ordered;
        next.listStart = start;
        next.listTight = tight;
        next.inTightList = tight;
        next.listDelimiter = delimiter;
        ++next.listDepth;
    }
    if (type == QStringLiteral("block_quote"))
        ++next.blockQuoteDepth;
    return next;
}

QString nodeType(cmark_node *node)
{
    // 0.29.0.gfm.14 的 cmark_node_get_type_string() 尚未覆盖脚注枚举，
    // 这里按节点枚举显式补回，避免脚注落入 unknown。对不支持脚注的旧
    // cmark-gfm 头文件保持可编译。
#ifdef CMARK_OPT_FOOTNOTES
    switch (cmark_node_get_type(node)) {
    case CMARK_NODE_FOOTNOTE_DEFINITION:
        return QStringLiteral("footnote_definition");
    case CMARK_NODE_FOOTNOTE_REFERENCE:
        return QStringLiteral("footnote_reference");
    default:
        break;
    }
#endif
    return QString::fromUtf8(cmark_node_get_type_string(node));
}

QVariantList readAlignments(cmark_node *node, int columns)
{
    QVariantList alignments;
    uint8_t *aligns = cmark_gfm_extensions_get_table_alignments(node);
    if (!aligns || columns <= 0)
        return alignments;

    for (int i = 0; i < columns; ++i) {
        int alignment = 0;
        switch (aligns[i]) {
        case 'c':
            alignment = 1;
            break;
        case 'r':
            alignment = 2;
            break;
        case 'l':
        default:
            alignment = 0;
            break;
        }
        alignments.append(alignment);
    }
    return alignments;
}

MarkNodeRow buildRow(cmark_node *node, const InlineStyle &style, int index,
                     const QVariantList &inheritedAlignments, bool headerRow,
                     MarkNodeModel *owner);

MarkNodeModel *buildChildren(cmark_node *node, const InlineStyle &style,
                             const QVariantList &alignments, bool headerRow,
                             MarkNodeModel *owner)
{
    cmark_node *first = cmark_node_first_child(node);
    if (!first)
        return nullptr;

    auto *model = new MarkNodeModel(owner);
    int index = 0;
    for (cmark_node *child = first; child; child = cmark_node_next(child), ++index)
        model->appendRow(buildRow(child, style, index, alignments, headerRow, model));
    return model;
}

MarkNodeRow buildRow(cmark_node *node, const InlineStyle &style, int index,
                     const QVariantList &inheritedAlignments, bool headerRow,
                     MarkNodeModel *owner)
{
    MarkNodeRow row;
    const QString type = nodeType(node);
    row.type = type;
    row.indexInParent = index;
    row.bold = style.bold;
    row.italic = style.italic;
    row.strikeout = style.strikeout;
    row.underline = style.underline;
    row.headingLevel = style.headingLevel;
    row.colorKind = style.colorKind;
    row.inList = style.inList;
    row.listOrdered = style.listOrdered;
    row.listStart = style.listStart;
    row.listTight = style.listTight;
    row.listDelimiter = style.listDelimiter;
    row.inTightList = style.inTightList;
    row.listDepth = style.listDepth;
    row.blockQuoteDepth = style.blockQuoteDepth;

    if (type == QStringLiteral("heading"))
        row.level = cmark_node_get_heading_level(node);

    if (const char *literal = cmark_node_get_literal(node))
        row.content = QString::fromUtf8(literal);

    if (type == QStringLiteral("code_block")) {
        const char *info = cmark_node_get_fence_info(node);
        if (info && info[0] != '\0') {
            const QString infoString = QString::fromUtf8(info).trimmed();
            const QString language = infoString.section(
                QRegularExpression(QStringLiteral("\\s+")), 0, 0);
            if (infoString.compare(QStringLiteral("math"), Qt::CaseInsensitive) == 0) {
                row.type = QStringLiteral("math_block");
                row.content = row.content.trimmed();
                row.soleMathFormula = row.content;
            } else if (language.compare(QStringLiteral("mermaid"), Qt::CaseInsensitive) == 0) {
                // Render fenced mermaid diagrams as a native extension when
                // possible; the component falls back to the source text for
                // diagram types it cannot lay out.
                row.type = QStringLiteral("mermaid_block");
                row.language = language;
            } else {
                // GFM: the first word of the info string is the language.
                row.language = language;
            }
        }
    } else if (type == QStringLiteral("html_block")) {
        const QString trimmed = row.content.trimmed();
        static const QRegularExpression mathRoot(
            QStringLiteral("^<math(?:\\s|>|/)"),
            QRegularExpression::CaseInsensitiveOption);
        if (mathRoot.match(trimmed).hasMatch()) {
            const QString latex = MathRenderer::mathMlToLatex(trimmed);
            if (!latex.isEmpty()) {
                row.type = QStringLiteral("math_block");
                row.content = latex;
                row.soleMathFormula = latex;
            }
        }
    }

    if (type == QStringLiteral("link") || type == QStringLiteral("image")) {
        const char *url = cmark_node_get_url(node);
        const char *title = cmark_node_get_title(node);
        if (url)
            row.url = QString::fromUtf8(url);
        if (title && title[0] != '\0')
            row.title = QString::fromUtf8(title);
    }

    if (type == QStringLiteral("list")) {
        row.ordered = cmark_node_get_list_type(node) == CMARK_ORDERED_LIST;
        row.start = cmark_node_get_list_start(node);
        row.listTight = cmark_node_get_list_tight(node) != 0;
        row.listDelimiter = cmark_node_get_list_delim(node) == CMARK_PAREN_DELIM
            ? QStringLiteral(")") : QStringLiteral(".");
    }

    if (type == QStringLiteral("tasklist"))
        row.tasklistChecked = cmark_gfm_extensions_get_tasklist_item_checked(node);

#ifdef CMARK_OPT_FOOTNOTES
    if (type == QStringLiteral("footnote_definition")) {
        row.footnoteLabel = row.content;
    } else if (type == QStringLiteral("footnote_reference")) {
        bool ok = false;
        const int footnoteNumber = row.content.toInt(&ok);
        row.footnoteIndex = ok ? footnoteNumber : 0;
        if (cmark_node *definition = cmark_node_parent_footnote_def(node)) {
            const char *label = cmark_node_get_literal(definition);
            if (label)
                row.footnoteLabel = QString::fromUtf8(label);
        }
    }
#endif

    QVariantList alignments = inheritedAlignments;
    bool childHeaderRow = false;
    if (type == QStringLiteral("table")) {
        row.columns = cmark_gfm_extensions_get_table_columns(node);
        row.alignments = readAlignments(node, row.columns);
        alignments = row.alignments;
    } else if (type == QStringLiteral("table_header")
               || type == QStringLiteral("table_row")) {
        row.isHeader = cmark_gfm_extensions_get_table_row_is_header(node) == 1;
        childHeaderRow = row.isHeader;
    } else if (type == QStringLiteral("table_cell")) {
        row.isHeader = headerRow;
        row.alignment = alignments.value(index).toInt();
    }

    row.childModel = buildChildren(node, childStyle(style, type, row.level,
                                                    row.ordered, row.start, row.listTight,
                                                    row.listDelimiter),
                                   alignments, childHeaderRow, owner);
    return row;
}

QString paragraphText(const MarkNodeRow &row)
{
    if (row.type == QStringLiteral("text"))
        return row.content;
    if (row.type == QStringLiteral("code"))
        return QString(QChar(0x0000));
    if (row.type == QStringLiteral("softbreak") || row.type == QStringLiteral("linebreak"))
        return QStringLiteral("\n");

    QString out;
    if (row.childModel) {
        for (int i = 0; i < row.childModel->count(); ++i) {
            if (const MarkNodeRow *child = row.childModel->rowAt(i))
                out += paragraphText(*child);
        }
    }
    return out;
}

QString stripBlockQuoteMarkers(QString text, int depth)
{
    if (depth <= 0)
        return text;

    QStringList lines = text.split(QLatin1Char('\n'));
    const QRegularExpression marker(QStringLiteral("^\\s*> ?"));
    for (QString &line : lines) {
        for (int level = 0; level < depth; ++level) {
            const QRegularExpressionMatch match = marker.match(line);
            if (!match.hasMatch())
                break;
            line = line.mid(match.capturedEnd());
        }
    }
    return lines.join(QLatin1Char('\n')).trimmed();
}

QString soleMathFormula(const MarkNodeRow &row)
{
    const QString text = paragraphText(row).trimmed();
    if (text.contains(QChar(0x0000)))
        return QString();
    if (text.size() >= 4 && text.startsWith(QStringLiteral("$$"))
        && text.endsWith(QStringLiteral("$$"))) {
        return stripBlockQuoteMarkers(text.mid(2, text.size() - 4).trimmed(),
                                      row.blockQuoteDepth);
    }
    return QString();
}

QString soleImageUrl(const MarkNodeRow &row)
{
    if (!row.childModel)
        return QString();

    QString url;
    for (int i = 0; i < row.childModel->count(); ++i) {
        const MarkNodeRow *child = row.childModel->rowAt(i);
        if (!child)
            continue;
        if (child->type == QStringLiteral("image")) {
            if (!url.isEmpty())
                return QString();
            url = child->url;
        } else if (child->type == QStringLiteral("text")
                   && child->content.trimmed().isEmpty()) {
            continue;
        } else if (child->type == QStringLiteral("softbreak")) {
            continue;
        } else {
            return QString();
        }
    }
    return url;
}

void collectFootnoteDefinitions(MarkNodeModel *model, QList<MarkNodeRow *> &definitions)
{
    for (int i = 0; i < model->count(); ++i) {
        MarkNodeRow *row = model->rowAt(i);
        if (!row)
            continue;
        if (row->type == QStringLiteral("footnote_definition"))
            definitions.append(row);
        if (row->childModel)
            collectFootnoteDefinitions(row->childModel, definitions);
    }
}

void assignFootnoteRefNumbers(MarkNodeModel *model,
                              const QHash<QString, int> &labelToIndex,
                              QHash<int, int> &referenceCounts)
{
    for (int i = 0; i < model->count(); ++i) {
        MarkNodeRow *row = model->rowAt(i);
        if (!row)
            continue;
        if (row->type == QStringLiteral("footnote_reference")) {
            int index = labelToIndex.value(row->footnoteLabel, 0);
            if (index <= 0)
                index = row->footnoteIndex;
            if (index > 0) {
                row->footnoteIndex = index;
                row->footnoteRefIndex = ++referenceCounts[index];
            }
        }
        if (row->childModel)
            assignFootnoteRefNumbers(row->childModel, labelToIndex, referenceCounts);
    }
}

void assignFootnotes(MarkNodeModel *model)
{
    QList<MarkNodeRow *> definitions;
    collectFootnoteDefinitions(model, definitions);
    QHash<QString, int> labelToIndex;
    int index = 0;
    for (MarkNodeRow *definition : definitions) {
        const QString label = definition->footnoteLabel.isEmpty()
            ? definition->content : definition->footnoteLabel;
        definition->footnoteLabel = label;
        definition->footnoteIndex = ++index;
        labelToIndex.insert(label, index);
    }
    QHash<int, int> referenceCounts;
    assignFootnoteRefNumbers(model, labelToIndex, referenceCounts);
}

void finalizeModel(MarkNodeModel *model)
{
    for (int i = 0; i < model->count(); ++i) {
        MarkNodeRow *row = model->rowAt(i);
        if (!row)
            continue;

        if (row->childModel)
            finalizeModel(row->childModel);

        if (row->type == QStringLiteral("text") || row->type == QStringLiteral("code")
            || row->type == QStringLiteral("code_block")
            || row->type == QStringLiteral("math_inline")
            || row->type == QStringLiteral("math_block")) {
            model->setPlainText(i, row->content);
        } else {
            QString text;
            if (row->childModel) {
                for (int j = 0; j < row->childModel->count(); ++j) {
                    if (const MarkNodeRow *child = row->childModel->rowAt(j))
                        text += child->plainText;
                }
            }
            model->setPlainText(i, text);
        }

        if (row->type == QStringLiteral("paragraph")) {
            model->setSoleMathFormula(i, soleMathFormula(*row));
            model->setSoleImageUrl(i, soleImageUrl(*row));
        }
    }
}

} // namespace

void build(cmark_node *document, MarkTree &tree)
{
    if (!document)
        return;

    const InlineStyle rootStyle;
    int index = 0;
    for (cmark_node *child = cmark_node_first_child(document); child;
         child = cmark_node_next(child), ++index) {
        tree.appendRow(buildRow(child, rootStyle, index, QVariantList(), false, &tree));
    }
}

void finalize(MarkTree &tree)
{
    assignFootnotes(&tree);
    finalizeModel(&tree);
}

} // namespace RenderMark::detail::MarkTreeBuilder
