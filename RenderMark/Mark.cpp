#include "Mark.h"
#include "MarkNodeModel.h"
#include "MarkTree.h"

#include <QFile>
#include <QHash>
#include <QRegularExpression>
#include <QTextStream>
#include <QUrl>
#include <QVector>

#include <cmark-gfm.h>
#include <cmark-gfm-core-extensions.h>

/**
 * @brief 为 cmark 解析器附加指定名称的语法扩展
 */
static void attachSyntaxExtension(cmark_parser *parser, const char *name)
{
    cmark_syntax_extension *ext = cmark_find_syntax_extension(name);
    if (ext) {
        cmark_parser_attach_syntax_extension(parser, ext);
    }
}

/**
 * @brief 为 cmark 解析器附加所有 GFM 核心扩展
 */
static void setupParser(cmark_parser *parser)
{
    attachSyntaxExtension(parser, "table");
    attachSyntaxExtension(parser, "strikethrough");
    attachSyntaxExtension(parser, "autolink");
    attachSyntaxExtension(parser, "tagfilter");
    attachSyntaxExtension(parser, "tasklist");
}

namespace {

bool insideRanges(const QVector<QPair<int, int>> &ranges, int position)
{
    for (const auto &range : ranges) {
        if (position >= range.first && position < range.second)
            return true;
    }
    return false;
}

QVector<QPair<int, int>> fencedCodeRanges(const QString &markdown)
{
    QVector<QPair<int, int>> ranges;
    const QStringList lines = markdown.split(QLatin1Char('\n'), Qt::KeepEmptyParts);
    const QRegularExpression fenceRe(QStringLiteral("^\\s{0,3}(`{3,}|~{3,})"));

    QString openMarker;
    int openStart = 0;
    int offset = 0;

    for (const QString &line : lines) {
        const QRegularExpressionMatch match = fenceRe.match(line);
        if (openMarker.isEmpty()) {
            if (match.hasMatch()) {
                openMarker = match.captured(1);
                openStart = offset;
            }
        } else if (match.hasMatch()) {
            const QString marker = match.captured(1);
            if (!marker.isEmpty() && marker.at(0) == openMarker.at(0)
                && marker.size() >= openMarker.size()
                && line.mid(match.capturedEnd(1)).trimmed().isEmpty()) {
                ranges.append(qMakePair(openStart, offset + line.size()));
                openMarker.clear();
            }
        }
        offset += line.size() + 1;
    }

    if (!openMarker.isEmpty())
        ranges.append(qMakePair(openStart, markdown.size()));
    return ranges;
}

QString protectMath(const QString &markdown, QHash<QString, QString> &replacements)
{
    const QRegularExpression mathRe(QStringLiteral(R"(\$\$([\s\S]*?)\$\$|\\\[([\s\S]*?)\\\])"));
    const QVector<QPair<int, int>> codeRanges = fencedCodeRanges(markdown);

    QString result;
    result.reserve(markdown.size());
    int last = 0;
    int index = 0;

    auto it = mathRe.globalMatch(markdown);
    while (it.hasNext()) {
        const QRegularExpressionMatch match = it.next();
        if (insideRanges(codeRanges, match.capturedStart()))
            continue;

        QString formula = match.captured(1);
        if (formula.isNull())
            formula = match.captured(2);
        if (formula.isNull())
            continue;

        const QString token = QString(QChar(0xE000)) + QStringLiteral("M%1").arg(index++)
            + QString(QChar(0xE001));
        replacements.insert(token, QStringLiteral("$$%1$$").arg(formula));
        result += markdown.mid(last, match.capturedStart() - last);
        result += token;
        last = match.capturedEnd();
    }

    result += markdown.mid(last);
    return result;
}

QString restorePlaceholders(const QString &text, const QHash<QString, QString> &replacements)
{
    int marker = text.indexOf(QChar(0xE000));
    if (marker < 0)
        return text;

    QString restored;
    restored.reserve(text.size());
    int last = 0;

    while (marker >= 0) {
        const int end = text.indexOf(QChar(0xE001), marker + 1);
        if (end < 0)
            break;

        const auto it = replacements.constFind(text.mid(marker, end - marker + 1));
        if (it != replacements.cend()) {
            restored += text.mid(last, marker - last);
            restored += it.value();
            last = end + 1;
        }
        marker = text.indexOf(QChar(0xE000), end + 1);
    }

    if (last == 0)
        return text;

    restored += text.mid(last);
    return restored;
}

/**
 * @brief 从祖先继承下来的行内样式与结构信息
 */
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
    int blockQuoteDepth = 0;
};

InlineStyle childStyle(const InlineStyle &style, const QString &type, int headingLevel,
                       bool ordered, int start)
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
    }
    if (type == QStringLiteral("block_quote"))
        ++next.blockQuoteDepth;
    return next;
}

QString nodeType(cmark_node *node)
{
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

/**
 * @brief 为节点的所有子节点建模型
 * @return 子模型；没有子节点时返回 nullptr
 */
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
    row.blockQuoteDepth = style.blockQuoteDepth;

    if (type == QStringLiteral("heading"))
        row.level = cmark_node_get_heading_level(node);

    if (const char *literal = cmark_node_get_literal(node))
        row.content = QString::fromUtf8(literal);

    if (type == QStringLiteral("code_block")) {
        const char *info = cmark_node_get_fence_info(node);
        if (info && info[0] != '\0')
            row.language = QString::fromUtf8(info);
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
    }

    if (type == QStringLiteral("tasklist"))
        row.tasklistChecked = cmark_gfm_extensions_get_tasklist_item_checked(node);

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
                                                    row.ordered, row.start),
                                   alignments, childHeaderRow, owner);
    return row;
}

void restoreMathModel(MarkNodeModel *model, const QHash<QString, QString> &replacements)
{
    for (int i = 0; i < model->count(); ++i) {
        MarkNodeRow *row = model->rowAt(i);
        if (!row)
            continue;

        if (!row->content.isEmpty()) {
            const QString restored = restorePlaceholders(row->content, replacements);
            if (restored != row->content)
                model->setContent(i, restored);
        }
        if (!row->url.isEmpty()) {
            const QString restored = restorePlaceholders(row->url, replacements);
            if (restored != row->url)
                model->setUrl(i, restored);
        }
        if (!row->title.isEmpty()) {
            const QString restored = restorePlaceholders(row->title, replacements);
            if (restored != row->title)
                model->setTitle(i, restored);
        }
        if (row->childModel)
            restoreMathModel(row->childModel, replacements);
    }
}

/**
 * @brief 段落文本，语义与 MarkNodeParagraph.nodeText 一致
 */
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

/**
 * @brief 在占位符恢复后重算派生字段（plainText / 段落公式 / 独立图片）
 */
void finalizeModel(MarkNodeModel *model)
{
    for (int i = 0; i < model->count(); ++i) {
        MarkNodeRow *row = model->rowAt(i);
        if (!row)
            continue;

        if (row->childModel)
            finalizeModel(row->childModel);

        if (row->type == QStringLiteral("text") || row->type == QStringLiteral("code")
            || row->type == QStringLiteral("code_block")) {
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

// ---------------------------------------------------------------------------
// Mark 类实现
// ---------------------------------------------------------------------------

Mark::Mark(QObject *parent)
    : QObject(parent)
    , _options(CMARK_OPT_DEFAULT)
{
    cmark_gfm_core_extensions_ensure_registered();
}

Mark::~Mark() = default;

QString Mark::toHtml(const QString &markdown) const
{
    if (markdown.isEmpty())
        return QString();

    cmark_parser *parser = cmark_parser_new(_options);
    if (!parser)
        return QString();

    setupParser(parser);

    const QByteArray utf8 = markdown.toUtf8();
    cmark_parser_feed(parser, utf8.constData(), utf8.size());
    cmark_node *doc = cmark_parser_finish(parser);

    QString result;
    if (doc) {
        cmark_mem *mem = cmark_get_default_mem_allocator();
        cmark_llist *extensions = cmark_parser_get_syntax_extensions(parser);
        char *html = cmark_render_html(doc, _options, extensions);
        if (html) {
            result = QString::fromUtf8(html);
            mem->free(html);
        }
        cmark_node_free(doc);
    }
    cmark_parser_free(parser);
    return result;
}

MarkTree *Mark::parse(const QString &markdown) const
{
    MarkTree *tree = new MarkTree();
    if (markdown.isEmpty())
        return tree;

    QHash<QString, QString> mathReplacements;
    const QString protectedMarkdown = protectMath(markdown, mathReplacements);

    cmark_parser *parser = cmark_parser_new(_options);
    if (!parser)
        return tree;

    setupParser(parser);

    const QByteArray utf8 = protectedMarkdown.toUtf8();
    cmark_parser_feed(parser, utf8.constData(), utf8.size());
    cmark_node *doc = cmark_parser_finish(parser);

    if (doc) {
        const InlineStyle rootStyle;
        int index = 0;
        for (cmark_node *child = cmark_node_first_child(doc); child;
             child = cmark_node_next(child), ++index) {
            tree->appendRow(buildRow(child, rootStyle, index, QVariantList(), false, tree));
        }
        if (!mathReplacements.isEmpty())
            restoreMathModel(tree, mathReplacements);
        finalizeModel(tree);
        cmark_node_free(doc);
    }

    cmark_parser_free(parser);
    return tree;
}

MarkTree *Mark::parseFile(const QString &filePath) const
{
    // QML 的 FileDialog 交出的是 file: URL；盘符、UNC 与百分号编码
    // 统一交给 QUrl 处理，避免手工截断在 Windows 上留下前导斜杠。
    QString localPath = filePath;
    if (localPath.startsWith(QStringLiteral("file:"), Qt::CaseInsensitive)) {
        const QString urlPath = QUrl(localPath).toLocalFile();
        if (!urlPath.isEmpty())
            localPath = urlPath;
    }

    QFile file(localPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Failed to open file:" << localPath;
        return new MarkTree();
    }

    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    const QString content = in.readAll();
    file.close();

    return parse(content);
}

void Mark::setOptions(int options)
{
    _options = options;
}

int Mark::options() const
{
    return _options;
}
