#include "MathRenderer.h"

#include <QFont>
#include <QFontMetricsF>
#include <QPainter>
#include <QRegularExpression>
#include <QSizeF>
#include <QStringList>
#include <QVector>
#include <QtMath>

#ifdef RENDERMARK_ENABLE_MATH_TEXT
#include "jkqtmathtext/jkqtmathtext.h"
#endif

namespace MathRenderer {

namespace {

constexpr int kMaxMacroExpansionDepth = 16;
constexpr int kMaxExpandedFormulaChars = 65536;

bool formulaTooComplex(const QString &formula, QString *reason)
{
    int depth = 0;
    int maxDepth = 0;
    int commands = 0;

    for (int i = 0; i < formula.size(); ++i) {
        const QChar character = formula.at(i);
        if (character == QLatin1Char('\\')) {
            ++commands;
            // Escaped braces are literal characters, not grouping.
            if (i + 1 < formula.size())
                ++i;
        } else if (character == QLatin1Char('{')) {
            maxDepth = qMax(maxDepth, ++depth);
        } else if (character == QLatin1Char('}') && depth > 0) {
            --depth;
        }
    }

    if (maxDepth > kMaxFormulaDepth) {
        if (reason)
            *reason = QStringLiteral("Formula nesting exceeds the safe limit");
        return true;
    }
    if (commands > kMaxFormulaCommands) {
        if (reason)
            *reason = QStringLiteral("Formula has too many commands to render safely");
        return true;
    }
    return false;
}

int skipSpaces(const QString &text, int pos)
{
    while (pos < text.size() && text.at(pos).isSpace())
        ++pos;
    return pos;
}

int findMatchingBrace(const QString &text, int openPos)
{
    if (openPos < 0 || openPos >= text.size() || text.at(openPos) != QLatin1Char('{'))
        return -1;
    int depth = 0;
    for (int i = openPos; i < text.size(); ++i) {
        const QChar c = text.at(i);
        if (c == QLatin1Char('\\')) {
            ++i; // skip escaped character (including \\ pairs)
            continue;
        }
        if (c == QLatin1Char('{')) {
            ++depth;
        } else if (c == QLatin1Char('}')) {
            --depth;
            if (depth == 0)
                return i;
        }
    }
    return -1;
}

bool readBracedGroup(const QString &text, int &pos, QString &out)
{
    const int open = skipSpaces(text, pos);
    if (open >= text.size() || text.at(open) != QLatin1Char('{'))
        return false;
    const int close = findMatchingBrace(text, open);
    if (close < 0)
        return false;
    out = text.mid(open + 1, close - open - 1);
    pos = close + 1;
    return true;
}

QString readControlSequence(const QString &text, int &pos)
{
    if (pos >= text.size() || text.at(pos) != QLatin1Char('\\'))
        return QString();
    const int start = pos;
    ++pos;
    if (pos < text.size() && text.at(pos).isLetter()) {
        while (pos < text.size() && text.at(pos).isLetter())
            ++pos;
    } else if (pos < text.size()) {
        ++pos;
    }
    return text.mid(start, pos - start);
}

QString expandMacrosRecursive(const QString &text,
                              const QHash<QString, MacroDefinition> &macros,
                              int depth,
                              int &budget)
{
    if (depth > kMaxMacroExpansionDepth || budget <= 0)
        return text;

    QString out;
    out.reserve(text.size());
    int i = 0;
    while (i < text.size()) {
        if (text.at(i) != QLatin1Char('\\')) {
            out += text.at(i++);
            continue;
        }

        int pos = i;
        const QString command = readControlSequence(text, pos);
        const auto it = macros.constFind(command);
        if (it == macros.cend()) {
            out += command;
            i = pos;
            continue;
        }

        QString body = it->body;
        int cursor = pos;
        QVector<QString> arguments;
        bool argsOk = true;
        for (int argIndex = 0; argIndex < it->argumentCount; ++argIndex) {
            cursor = skipSpaces(text, cursor);
            if (cursor >= text.size()) {
                argsOk = false;
                break;
            }
            if (text.at(cursor) == QLatin1Char('{')) {
                QString value;
                if (!readBracedGroup(text, cursor, value)) {
                    argsOk = false;
                    break;
                }
                arguments.append(value);
            } else if (text.at(cursor) == QLatin1Char('\\')) {
                arguments.append(readControlSequence(text, cursor));
            } else {
                arguments.append(QString(text.at(cursor)));
                ++cursor;
            }
        }

        if (!argsOk) {
            out += command;
            i = pos;
            continue;
        }

        for (int argIndex = arguments.size() - 1; argIndex >= 0; --argIndex) {
            body.replace(QStringLiteral("#%1").arg(argIndex + 1), arguments.at(argIndex));
        }
        const QString expanded = expandMacrosRecursive(body, macros, depth + 1, budget);
        budget -= expanded.size();
        if (budget < 0)
            return text;
        out += expanded;
        i = cursor;
    }
    return out;
}

QString replaceCommand(const QString &text, const QString &command, const QString &replacement)
{
    const QRegularExpression re(QStringLiteral("\\\\%1(?![A-Za-z])").arg(command));
    QString out = text;
    out.replace(re, replacement);
    return out;
}

QString convertExtensibleArrows(const QString &text)
{
    QString out;
    out.reserve(text.size());
    int i = 0;
    while (i < text.size()) {
        if (text.at(i) != QLatin1Char('\\')) {
            out += text.at(i++);
            continue;
        }
        int pos = i;
        const QString command = readControlSequence(text, pos);
        const bool right = command == QStringLiteral("\\xrightarrow");
        const bool left = command == QStringLiteral("\\xleftarrow");
        if (!right && !left) {
            out += command;
            i = pos;
            continue;
        }
        int cursor = pos;
        if (cursor < text.size() && text.at(cursor) == QLatin1Char('*'))
            ++cursor;
        cursor = skipSpaces(text, cursor);
        QString below;
        if (cursor < text.size() && text.at(cursor) == QLatin1Char('[')) {
            const int close = text.indexOf(QLatin1Char(']'), cursor + 1);
            if (close > cursor) {
                below = text.mid(cursor + 1, close - cursor - 1);
                cursor = skipSpaces(text, close + 1);
            }
        }
        QString above;
        if (!readBracedGroup(text, cursor, above)) {
            out += command;
            i = pos;
            continue;
        }
        const QString arrow = right ? QStringLiteral("\\longrightarrow")
                                    : QStringLiteral("\\longleftarrow");
        if (below.isEmpty()) {
            out += QStringLiteral("\\overset{%1}{%2}").arg(above, arrow);
        } else {
            out += QStringLiteral("\\overset{%1}{\\underset{%2}{%3}}")
                       .arg(above, below, arrow);
        }
        i = cursor;
    }
    return out;
}

QString convertBraces(const QString &text)
{
    QString out;
    out.reserve(text.size());
    int i = 0;
    while (i < text.size()) {
        if (text.at(i) != QLatin1Char('\\')) {
            out += text.at(i++);
            continue;
        }
        int pos = i;
        const QString command = readControlSequence(text, pos);
        if (command != QStringLiteral("\\overbrace")
            && command != QStringLiteral("\\underbrace")) {
            out += command;
            i = pos;
            continue;
        }
        int cursor = pos;
        QString first;
        if (!readBracedGroup(text, cursor, first)) {
            out += command;
            i = pos;
            continue;
        }
        cursor = skipSpaces(text, cursor);
        QString second;
        if (cursor < text.size()
            && (text.at(cursor) == QLatin1Char('^') || text.at(cursor) == QLatin1Char('_'))) {
            ++cursor;
            cursor = skipSpaces(text, cursor);
            if (!readBracedGroup(text, cursor, second))
                second.clear();
        } else if (cursor < text.size() && text.at(cursor) == QLatin1Char('{')) {
            if (!readBracedGroup(text, cursor, second))
                second.clear();
        }
        out += command + QLatin1Char('{') + first + QLatin1Char('}')
            + QLatin1Char('{') + second + QLatin1Char('}');
        i = cursor;
    }
    return out;
}

QString convertTagsAndLabels(const QString &text)
{
    QString out;
    out.reserve(text.size());
    int i = 0;
    while (i < text.size()) {
        if (text.at(i) != QLatin1Char('\\')) {
            out += text.at(i++);
            continue;
        }
        int pos = i;
        const QString command = readControlSequence(text, pos);
        if (command == QStringLiteral("\\label")) {
            int cursor = skipSpaces(text, pos);
            QString ignored;
            if (readBracedGroup(text, cursor, ignored)) {
                i = cursor;
                continue;
            }
            out += command;
            i = pos;
            continue;
        }
        if (command == QStringLiteral("\\tag")) {
            int cursor = skipSpaces(text, pos);
            if (cursor < text.size() && text.at(cursor) == QLatin1Char('*'))
                cursor = skipSpaces(text, cursor + 1);
            QString label;
            if (readBracedGroup(text, cursor, label)) {
                if (!label.trimmed().isEmpty())
                    out += QStringLiteral("\\qquad\\text{(%1)}").arg(label);
                i = cursor;
                continue;
            }
            out += command;
            i = pos;
            continue;
        }
        if (command == QStringLiteral("\\notag") || command == QStringLiteral("\\nonumber")) {
            i = pos;
            continue;
        }
        out += command;
        i = pos;
    }
    return out;
}


QImage renderFallback(const QString &latex, int fontSize, const QColor &color,
                      int padding, QSizeF *logicalSize)
{
    QFont font;
    font.setPixelSize(fontSize);
    font.setStyleHint(QFont::Serif);

    const QFontMetricsF metrics(font);
    const qreal availableWidth = qMax(1, kMaxRenderedDimension - padding * 2);

    QString displayText = latex;
    if (metrics.horizontalAdvance(displayText) > availableWidth)
        displayText = metrics.elidedText(displayText, Qt::ElideRight,
                                         qFloor(availableWidth));

    const qreal textWidth = metrics.horizontalAdvance(displayText);
    const qreal textHeight = metrics.height();

    QImage image(qCeil(textWidth) + padding * 2,
                 qCeil(textHeight) + padding * 2,
                 QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);

    QPainter painter(&image);
    painter.setRenderHint(QPainter::TextAntialiasing, true);
    painter.setFont(font);
    painter.setPen(color);
    painter.drawText(QPointF(padding, padding + metrics.ascent()), displayText);
    painter.end();

    if (logicalSize)
        *logicalSize = QSizeF(image.width(), image.height());
    return image;
}

} // namespace

QString expandDocumentMacros(const QString &latex, QHash<QString, MacroDefinition> &macros)
{
    QString cleaned;
    cleaned.reserve(latex.size());
    int i = 0;
    while (i < latex.size()) {
        if (latex.at(i) != QLatin1Char('\\')) {
            cleaned += latex.at(i++);
            continue;
        }
        int pos = i;
        const QString command = readControlSequence(latex, pos);
        const bool isNewCommand = command == QStringLiteral("\\newcommand")
            || command == QStringLiteral("\\renewcommand")
            || command == QStringLiteral("\\providecommand");
        const bool isOperator = command == QStringLiteral("\\DeclareMathOperator")
            || command == QStringLiteral("\\DeclareMathOperator*");
        if (!isNewCommand && !isOperator) {
            cleaned += command;
            i = pos;
            continue;
        }

        int cursor = pos;
        if (isOperator && cursor < latex.size() && latex.at(cursor) == QLatin1Char('*'))
            ++cursor;
        cursor = skipSpaces(latex, cursor);

        QString macroName;
        if (cursor < latex.size() && latex.at(cursor) == QLatin1Char('\\')) {
            macroName = readControlSequence(latex, cursor);
        } else if (!readBracedGroup(latex, cursor, macroName)) {
            cleaned += command;
            i = pos;
            continue;
        }
        macroName = macroName.trimmed();
        if (!macroName.startsWith(QLatin1Char('\\')))
            macroName.prepend(QLatin1Char('\\'));

        int argumentCount = 0;
        cursor = skipSpaces(latex, cursor);
        if (isNewCommand && cursor < latex.size() && latex.at(cursor) == QLatin1Char('[')) {
            const int close = latex.indexOf(QLatin1Char(']'), cursor + 1);
            if (close > cursor) {
                bool ok = false;
                const int parsed = latex.mid(cursor + 1, close - cursor - 1).trimmed().toInt(&ok);
                if (ok && parsed > 0)
                    argumentCount = qMin(parsed, 9);
                cursor = skipSpaces(latex, close + 1);
            }
        }
        if (isNewCommand && cursor < latex.size() && latex.at(cursor) == QLatin1Char('[')) {
            const int close = latex.indexOf(QLatin1Char(']'), cursor + 1);
            if (close > cursor)
                cursor = skipSpaces(latex, close + 1);
        }

        QString body;
        if (!readBracedGroup(latex, cursor, body)) {
            cleaned += command;
            i = pos;
            continue;
        }
        if (isOperator)
            body = QStringLiteral("\\operatorname{%1}").arg(body);

        MacroDefinition definition;
        definition.body = body;
        definition.argumentCount = argumentCount;
        macros.insert(macroName, definition);
        i = cursor;
    }

    int budget = kMaxExpandedFormulaChars;
    return expandMacrosRecursive(cleaned, macros, 0, budget);
}

QString normalizeLatex(const QString &latex)
{
    QString out = latex;

    // MathJax/amsmath compatibility transforms.
    out = convertExtensibleArrows(out);
    out = convertBraces(out);
    out = convertTagsAndLabels(out);

    out.remove(QRegularExpression(QStringLiteral("\\\\begin\\{equation\\*?\\}")));
    out.remove(QRegularExpression(QStringLiteral("\\\\end\\{equation\\*?\\}")));
    out.replace(QRegularExpression(QStringLiteral("\\\\begin\\{align\\*?\\}")),
                QStringLiteral("\\begin{align}"));
    out.replace(QRegularExpression(QStringLiteral("\\\\end\\{align\\*?\\}")),
                QStringLiteral("\\end{align}"));
    out.replace(QRegularExpression(QStringLiteral("\\\\begin\\{split\\}")),
                QStringLiteral("\\begin{aligned}"));
    out.replace(QRegularExpression(QStringLiteral("\\\\end\\{split\\}")),
                QStringLiteral("\\end{aligned}"));
    out.replace(QRegularExpression(
                    QStringLiteral("\\\\begin\\{(?:alignedat|alignat)\\}\\s*\\{[^{}]*\\}")),
                QStringLiteral("\\begin{aligned}"));
    out.replace(QRegularExpression(QStringLiteral("\\\\end\\{(?:alignedat|alignat)\\}")),
                QStringLiteral("\\end{aligned}"));
    out.replace(QStringLiteral("\\begin{smallmatrix}"), QStringLiteral("\\begin{matrix}"));
    out.replace(QStringLiteral("\\end{smallmatrix}"), QStringLiteral("\\end{matrix}"));

    out = replaceCommand(out, QStringLiteral("middle"), QString());
    out = replaceCommand(out, QStringLiteral("lVert"), QStringLiteral("\\|"));
    out = replaceCommand(out, QStringLiteral("rVert"), QStringLiteral("\\|"));
    out = replaceCommand(out, QStringLiteral("Vert"), QStringLiteral("\\|"));
    out = replaceCommand(out, QStringLiteral("lvert"), QStringLiteral("|"));
    out = replaceCommand(out, QStringLiteral("rvert"), QStringLiteral("|"));
    out.replace(QStringLiteral("\\subsetneq"), QString(QChar(0x228A)));
    out.replace(QStringLiteral("\\supsetneq"), QString(QChar(0x228B)));

    // JKQTMathText parses two-argument commands without skipping whitespace
    // between the closing brace of arg #1 and the opening brace of arg #2.
    out.replace(QRegularExpression(QStringLiteral("\\}\\s+\\{")), QStringLiteral("}{"));

    return out.trimmed();
}

QImage renderFormula(const QString &latex, int fontSize, const QColor &color,
                     int padding, qreal dpr, QSizeF *logicalSize, QString *error)
{
    if (logicalSize)
        *logicalSize = QSizeF(0, 0);
    if (error)
        error->clear();

    const int safeFontSize = qBound(6, fontSize, 160);
    const int safePadding = qBound(0, padding, 64);
    [[maybe_unused]] const qreal safeDpr = qBound(0.5, dpr, 4.0);
    const QString original = latex.trimmed();
    if (original.isEmpty())
        return QImage();

    if (original.size() > kMaxFormulaChars) {
        if (error) {
            *error = QStringLiteral("Formula exceeds the %1 character limit")
                         .arg(kMaxFormulaChars);
        }
        return renderFallback(original, safeFontSize, color, safePadding, logicalSize);
    }

    QString reason;
    if (formulaTooComplex(original, &reason)) {
        if (error)
            *error = reason;
        return renderFallback(original, safeFontSize, color, safePadding, logicalSize);
    }

    QHash<QString, MacroDefinition> localMacros;
    const QString expanded = expandDocumentMacros(original, localMacros);
    const QString formula = normalizeLatex(expanded);
    if (formula.isEmpty()) {
        if (logicalSize)
            *logicalSize = QSizeF(0, 0);
        return QImage();
    }
    if (formula.size() > kMaxFormulaChars) {
        if (error) {
            *error = QStringLiteral("Formula exceeds the %1 character limit")
                         .arg(kMaxFormulaChars);
        }
        return renderFallback(original, safeFontSize, color, safePadding, logicalSize);
    }
    if (formulaTooComplex(formula, &reason)) {
        if (error)
            *error = reason;
        return renderFallback(original, safeFontSize, color, safePadding, logicalSize);
    }

#ifdef RENDERMARK_ENABLE_MATH_TEXT
    {
        JKQTMathText math;
        math.setFontSize(safeFontSize);
        math.setFontColor(color);

        if (math.parse(formula)) {
            const QStringList parseErrors = math.getErrorList();
            if (!parseErrors.isEmpty()) {
                if (error)
                    *error = parseErrors.join(QStringLiteral("; "));
                return renderFallback(original, safeFontSize, color, safePadding, logicalSize);
            }

            QImage probe(1, 1, QImage::Format_ARGB32_Premultiplied);
            QPainter probePainter(&probe);
            const QSizeF formulaSize = math.getSize(probePainter);
            probePainter.end();

            if (!(formulaSize.width() > 0) || !(formulaSize.height() > 0)
                || !qIsFinite(formulaSize.width()) || !qIsFinite(formulaSize.height())) {
                if (error)
                    *error = QStringLiteral("Formula produced an empty layout");
                return renderFallback(original, safeFontSize, color, safePadding, logicalSize);
            }

            const qreal widthPx = (formulaSize.width() + safePadding * 2) * safeDpr;
            const qreal heightPx = (formulaSize.height() + safePadding * 2) * safeDpr;
            if (!qIsFinite(widthPx) || !qIsFinite(heightPx) || widthPx <= 0
                || heightPx <= 0 || widthPx > kMaxRenderedDimension
                || heightPx > kMaxRenderedDimension
                || widthPx * heightPx > kMaxRenderedPixels) {
                if (error)
                    *error = QStringLiteral("Formula is too large to render safely");
                return renderFallback(original, safeFontSize, color, safePadding, logicalSize);
            }

            const QImage image = math.drawIntoImage(false, QColor(Qt::transparent),
                                                    safePadding, safeDpr, 96);
            if (!image.isNull()) {
                if (logicalSize) {
                    *logicalSize = QSizeF(image.width() / safeDpr,
                                          image.height() / safeDpr);
                }
                return image;
            }
            if (error)
                *error = QStringLiteral("JKQTMathText returned an empty image");
        } else if (error) {
            *error = math.getErrorList().join(QStringLiteral("; "));
            if (error->isEmpty())
                *error = QStringLiteral("JKQTMathText parse failed");
        }
    }
#endif

    return renderFallback(original, safeFontSize, color, safePadding, logicalSize);
}

} // namespace MathRenderer
