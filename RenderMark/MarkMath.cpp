#include "MarkMath.h"
#include "MarkNodeModel.h"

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
    }
    return false;
}

QVector<Range> fencedCodeRanges(const QString &markdown)
{
    QVector<Range> ranges;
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
                ranges.append(std::make_pair(openStart, offset + line.size()));
                openMarker.clear();
            }
        }
        offset += line.size() + 1;
    }

    if (!openMarker.isEmpty())
        ranges.append(std::make_pair(openStart, markdown.size()));
    return ranges;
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

} // namespace

QString protect(const QString &markdown, QHash<QString, QString> &replacements)
{
    const QRegularExpression mathRe(QStringLiteral(R"(\$\$([\s\S]*?)\$\$|\\\[([\s\S]*?)\\\])"));
    const QVector<Range> codeRanges = fencedCodeRanges(markdown);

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

void restoreModel(MarkNodeModel *model, const QHash<QString, QString> &replacements)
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
            restoreModel(row->childModel, replacements);
    }
}

} // namespace RenderMark::detail::MarkMath
