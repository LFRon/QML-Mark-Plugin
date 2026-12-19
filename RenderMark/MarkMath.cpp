#include "MarkMath.h"
#include "MarkNodeModel.h"
#include "MathRenderer.h"

#include <QRegularExpression>
#include <QVector>

#include <utility>

namespace RenderMark::detail::MarkMath {
namespace {

using Range = std::pair<int, int>;

bool insideRanges(const QVector<Range> &ranges, int position)
{
    for (const auto &range : ranges) {
        if (position >= range.first && position < range.second)
            return true;
        if (range.first > position)
            break;
    }
    return false;
}

int rangeEndAt(const QVector<Range> &ranges, int position)
{
    for (const auto &range : ranges) {
        if (position >= range.first && position < range.second)
            return range.second;
        if (range.first > position)
            break;
    }
    return position + 1;
}

QVector<Range> codeBlockRanges(const QString &markdown)
{
    QVector<Range> ranges;
    const QStringList lines = markdown.split(QLatin1Char('\n'), Qt::KeepEmptyParts);
    const QRegularExpression fenceRe(QStringLiteral("^ {0,3}(`{3,}|~{3,})"));
    const QRegularExpression closeRe(QStringLiteral("^ {0,3}(`{3,}|~{3,})\\s*$"));

    QString openChar;
    int openLength = 0;
    int openStart = 0;
    bool inIndented = false;
    int indentStart = 0;
    int offset = 0;

    for (const QString &line : lines) {
        const int lineStart = offset;
        const int lineEnd = qMin(markdown.size(), offset + line.size());
        offset += line.size() + 1;

        if (!openChar.isEmpty()) {
            const QRegularExpressionMatch close = closeRe.match(line);
            if (close.hasMatch()) {
                const QString marker = close.captured(1);
                if (!marker.isEmpty() && marker.at(0) == openChar.at(0)
                    && marker.size() >= openLength) {
                    ranges.append(std::make_pair(openStart, lineEnd));
                    openChar.clear();
                    openLength = 0;
                }
            }
            continue;
        }

        const QRegularExpressionMatch match = fenceRe.match(line);
        if (match.hasMatch()) {
            if (inIndented) {
                ranges.append(std::make_pair(indentStart, lineStart));
                inIndented = false;
            }
            const QString marker = match.captured(1);
            openChar = marker.left(1);
            openLength = marker.size();
            openStart = lineStart;
            continue;
        }

        const bool indentedLine = line.startsWith(QStringLiteral("    "))
                                  || line.startsWith(QLatin1Char('\t'));
        if (indentedLine && !line.trimmed().isEmpty()) {
            if (!inIndented) {
                inIndented = true;
                indentStart = lineStart;
            }
        } else if (!line.trimmed().isEmpty()) {
            if (inIndented) {
                ranges.append(std::make_pair(indentStart, lineStart));
                inIndented = false;
            }
        }
    }

    if (!openChar.isEmpty())
        ranges.append(std::make_pair(openStart, markdown.size()));
    else if (inIndented)
        ranges.append(std::make_pair(indentStart, markdown.size()));
    return ranges;
}

QString restoreWithOriginal(const QString &text, const QHash<QString, MathToken> &replacements)
{
    if (!text.contains(QChar(0xE000)))
        return text;

    QString restored;
    restored.reserve(text.size());
    int last = 0;
    int marker = text.indexOf(QChar(0xE000));
    while (marker >= 0) {
        const int end = text.indexOf(QChar(0xE001), marker + 1);
        if (end < 0)
            break;
        const QString token = text.mid(marker, end - marker + 1);
        const auto it = replacements.constFind(token);
        if (it != replacements.cend()) {
            restored += text.mid(last, marker - last);
            restored += it->original;
            last = end + 1;
        }
        marker = text.indexOf(QChar(0xE000), end + 1);
    }
    if (last == 0)
        return text;
    restored += text.mid(last);
    return restored;
}

QString restoreCanonicalDisplay(const QString &text,
                                const QHash<QString, MathToken> &replacements)
{
    if (!text.contains(QChar(0xE000)))
        return text;

    QString restored;
    restored.reserve(text.size());
    int last = 0;
    int marker = text.indexOf(QChar(0xE000));
    while (marker >= 0) {
        const int end = text.indexOf(QChar(0xE001), marker + 1);
        if (end < 0)
            break;
        const QString token = text.mid(marker, end - marker + 1);
        const auto it = replacements.constFind(token);
        if (it != replacements.cend()) {
            restored += text.mid(last, marker - last);
            restored += it->display
                ? QStringLiteral("$$%1$$").arg(it->formula)
                : it->original;
            last = end + 1;
        }
        marker = text.indexOf(QChar(0xE000), end + 1);
    }
    if (last == 0)
        return text;
    restored += text.mid(last);
    return restored;
}

bool paragraphHasSoleDisplayToken(const MarkNodeRow &row,
                                  const QHash<QString, MathToken> &replacements)
{
    if (!row.childModel)
        return false;
    QString combined;
    for (int i = 0; i < row.childModel->count(); ++i) {
        const MarkNodeRow *child = row.childModel->rowAt(i);
        if (!child)
            continue;
        if (child->type == QStringLiteral("text")) {
            combined += child->content;
        } else if (child->type == QStringLiteral("softbreak")
                   || child->type == QStringLiteral("linebreak")) {
            combined += QLatin1Char('\n');
        } else {
            return false;
        }
    }
    const QString trimmed = combined.trimmed();
    const auto it = replacements.constFind(trimmed);
    return it != replacements.cend() && it->display;
}

MarkNodeRow makeSegment(const MarkNodeRow &base, const QString &type, const QString &content)
{
    MarkNodeRow segment = base;
    segment.type = type;
    segment.content = content;
    segment.plainText = content;
    segment.url.clear();
    segment.title.clear();
    segment.soleMathFormula.clear();
    segment.soleImageUrl.clear();
    segment.footnoteLabel.clear();
    segment.footnoteIndex = 0;
    segment.footnoteRefIndex = 0;
    segment.childModel = nullptr;
    return segment;
}

QVector<MarkNodeRow> splitTextRow(const MarkNodeRow &row,
                                  const QHash<QString, MathToken> &replacements)
{
    QVector<MarkNodeRow> result;
    const QString content = row.content;
    int pos = 0;
    while (pos < content.size()) {
        const int marker = content.indexOf(QChar(0xE000), pos);
        if (marker < 0) {
            if (pos < content.size())
                result.append(makeSegment(row, QStringLiteral("text"), content.mid(pos)));
            break;
        }
        if (marker > pos)
            result.append(makeSegment(row, QStringLiteral("text"),
                                      content.mid(pos, marker - pos)));
        const int end = content.indexOf(QChar(0xE001), marker + 1);
        if (end < 0) {
            result.append(makeSegment(row, QStringLiteral("text"), content.mid(marker)));
            break;
        }
        const QString token = content.mid(marker, end - marker + 1);
        const auto it = replacements.constFind(token);
        if (it != replacements.cend()) {
            if (it->formula.trimmed().isEmpty())
                result.append(makeSegment(row, QStringLiteral("text"), it->original));
            else
                result.append(makeSegment(row, QStringLiteral("math_inline"), it->formula));
        } else {
            result.append(makeSegment(row, QStringLiteral("text"), token));
        }
        pos = end + 1;
    }
    if (result.isEmpty())
        result.append(makeSegment(row, QStringLiteral("text"), QString()));
    return result;
}

void restoreSoleTextModel(MarkNodeModel *model,
                          const QHash<QString, MathToken> &replacements)
{
    for (int i = 0; i < model->count(); ++i) {
        MarkNodeRow *row = model->rowAt(i);
        if (!row)
            continue;
        if (row->type == QStringLiteral("text") && row->content.contains(QChar(0xE000))) {
            const QString restored = restoreCanonicalDisplay(row->content, replacements);
            row->content = restored;
            row->plainText = restored;
        }
        if (row->childModel)
            restoreSoleTextModel(row->childModel, replacements);
    }
}

void restoreModelRecursive(MarkNodeModel *model,
                           const QHash<QString, MathToken> &replacements)
{
    int i = 0;
    while (i < model->count()) {
        MarkNodeRow *row = model->rowAt(i);
        if (!row) {
            ++i;
            continue;
        }

        if (!row->url.isEmpty() && row->url.contains(QChar(0xE000)))
            model->setUrl(i, restoreWithOriginal(row->url, replacements));
        if (!row->title.isEmpty() && row->title.contains(QChar(0xE000)))
            model->setTitle(i, restoreWithOriginal(row->title, replacements));

        if (row->type == QStringLiteral("text") && row->content.contains(QChar(0xE000))) {
            const QVector<MarkNodeRow> segments = splitTextRow(*row, replacements);
            model->replaceRowWithRows(i, segments);
            i += segments.size();
            continue;
        }

        if (row->type != QStringLiteral("text") && row->content.contains(QChar(0xE000))) {
            const QString restored = restoreWithOriginal(row->content, replacements);
            if (restored != row->content)
                model->setContent(i, restored);
        }

        if (row->childModel) {
            const bool soleDisplay = row->type == QStringLiteral("paragraph")
                && paragraphHasSoleDisplayToken(*row, replacements);
            if (soleDisplay)
                restoreSoleTextModel(row->childModel, replacements);
            else
                restoreModelRecursive(row->childModel, replacements);
        }
        ++i;
    }
}

} // namespace

QString protect(const QString &markdown, QHash<QString, MathToken> &replacements)
{
    const QVector<Range> blockRanges = codeBlockRanges(markdown);

    QString result;
    result.reserve(markdown.size());
    int last = 0;
    int index = 0;
    int i = 0;
    const int n = markdown.size();
    QHash<QString, MathRenderer::MacroDefinition> macros;

    auto appendMatch = [&](int matchStart, int matchEnd, const QString &formula, bool display) {
        result += markdown.mid(last, matchStart - last);
        const QString token = QString(QChar(0xE000)) + QStringLiteral("M%1").arg(index++)
            + QString(QChar(0xE001));
        MathToken entry;
        entry.formula = MathRenderer::expandDocumentMacros(formula.trimmed(), macros).trimmed();
        entry.original = markdown.mid(matchStart, matchEnd - matchStart);
        entry.display = display;
        replacements.insert(token, entry);
        result += token;
        last = matchEnd;
    };

    while (i < n) {
        if (insideRanges(blockRanges, i)) {
            i = rangeEndAt(blockRanges, i);
            continue;
        }

        const QChar c = markdown.at(i);
        if (c == QLatin1Char('\\')) {
            if (i + 1 < n) {
                const QChar next = markdown.at(i + 1);
                if (next == QLatin1Char('(') || next == QLatin1Char('[')) {
                    const QChar closeChar = next == QLatin1Char('(')
                        ? QLatin1Char(')') : QLatin1Char(']');
                    const bool display = next == QLatin1Char('[');
                    int search = i + 2;
                    int closePos = -1;
                    while (search < n) {
                        if (insideRanges(blockRanges, search)) {
                            search = rangeEndAt(blockRanges, search);
                            continue;
                        }
                        if (markdown.at(search) == QLatin1Char('\\')) {
                            if (search + 1 < n && markdown.at(search + 1) == closeChar) {
                                closePos = search;
                                break;
                            }
                            search += 2;
                            continue;
                        }
                        ++search;
                    }
                    if (closePos >= 0) {
                        const QString formula = markdown.mid(i + 2, closePos - (i + 2));
                        if (!formula.trimmed().isEmpty()) {
                            appendMatch(i, closePos + 2, formula, display);
                            i = closePos + 2;
                            continue;
                        }
                    }
                }
                if (next == QLatin1Char('\\') || next == QLatin1Char('$')) {
                    i += 2;
                    continue;
                }
            }
            ++i;
            continue;
        }

        if (c == QLatin1Char('`')) {
            int runLength = 0;
            while (i + runLength < n && markdown.at(i + runLength) == QLatin1Char('`'))
                ++runLength;
            int search = i + runLength;
            int closeEnd = -1;
            while (search < n) {
                if (insideRanges(blockRanges, search)) {
                    search = qMax(rangeEndAt(blockRanges, search), search + 1);
                    continue;
                }
                if (markdown.at(search) == QLatin1Char('`')) {
                    int length = 0;
                    while (search + length < n
                           && markdown.at(search + length) == QLatin1Char('`')) {
                        ++length;
                    }
                    if (length == runLength) {
                        closeEnd = search + length;
                        break;
                    }
                    search += length;
                    continue;
                }
                if (markdown.at(search) == QLatin1Char('\\'))
                    search += 2;
                else
                    ++search;
            }
            i = closeEnd >= 0 ? closeEnd : i + runLength;
            continue;
        }

        if (c == QLatin1Char('$')) {
            if (i + 1 < n && markdown.at(i + 1) == QLatin1Char('$')) {
                int search = i + 2;
                int closePos = -1;
                while (search + 1 < n) {
                    if (insideRanges(blockRanges, search)) {
                        search = rangeEndAt(blockRanges, search);
                        continue;
                    }
                    if (markdown.at(search) == QLatin1Char('\\')) {
                        search += 2;
                        continue;
                    }
                    if (markdown.at(search) == QLatin1Char('$')
                        && markdown.at(search + 1) == QLatin1Char('$')) {
                        closePos = search;
                        break;
                    }
                    ++search;
                }
                if (closePos >= 0) {
                    const QString formula = markdown.mid(i + 2, closePos - (i + 2));
                    if (!formula.trimmed().isEmpty()) {
                        appendMatch(i, closePos + 2, formula, true);
                        i = closePos + 2;
                        continue;
                    }
                }
                i += 2;
                continue;
            }

            if (i + 1 < n && !markdown.at(i + 1).isSpace()
                && markdown.at(i + 1) != QLatin1Char('$')) {
                int search = i + 1;
                int closePos = -1;
                while (search < n) {
                    if (insideRanges(blockRanges, search)) {
                        search = qMax(rangeEndAt(blockRanges, search), search + 1);
                        continue;
                    }
                    const QChar ch = markdown.at(search);
                    if (ch == QLatin1Char('\n') || ch == QLatin1Char('\r')
                        || ch == QLatin1Char('`')) {
                        break;
                    }
                    if (ch == QLatin1Char('\\')) {
                        search += 2;
                        continue;
                    }
                    if (ch == QLatin1Char('$') && search > i + 1
                        && !markdown.at(search - 1).isSpace()) {
                        const bool followedByDigit = search + 1 < n
                            && markdown.at(search + 1).isDigit();
                        const bool followedByDollar = search + 1 < n
                            && markdown.at(search + 1) == QLatin1Char('$');
                        if (!followedByDigit && !followedByDollar) {
                            closePos = search;
                            break;
                        }
                    }
                    ++search;
                }
                if (closePos >= 0) {
                    const QString formula = markdown.mid(i + 1, closePos - (i + 1));
                    if (!formula.trimmed().isEmpty()) {
                        appendMatch(i, closePos + 1, formula, false);
                        i = closePos + 1;
                        continue;
                    }
                }
            }
            ++i;
            continue;
        }

        ++i;
    }

    result += markdown.mid(last);
    return result;
}

void restoreModel(MarkNodeModel *model, const QHash<QString, MathToken> &replacements)
{
    if (!model)
        return;
    restoreModelRecursive(model, replacements);
}

} // namespace RenderMark::detail::MarkMath
