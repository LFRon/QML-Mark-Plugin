#include "MathRenderer.h"

#include <QFont>
#include <QFontMetricsF>
#include <QPainter>
#include <QRegularExpression>
#include <QSizeF>
#include <QStringList>
#include <QVector>
#include <QXmlStreamReader>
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

QString swapScriptArguments(const QString &text, const QString &commandName, int depth = 0)
{
    if (depth > kMaxMacroExpansionDepth)
        return text;
    const QString escapedCommand = QLatin1Char('\\') + commandName;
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
        if (command != escapedCommand) {
            out += command;
            i = pos;
            continue;
        }
        int cursor = skipSpaces(text, pos);
        QString first;
        if (!readBracedGroup(text, cursor, first)) {
            out += command;
            i = pos;
            continue;
        }
        cursor = skipSpaces(text, cursor);
        QString second;
        if (!readBracedGroup(text, cursor, second)) {
            out += command;
            i = pos;
            continue;
        }
        // JKQTMathText stores script arguments in LaTeX-reversed order:
        // \overset{base}{script} draws the second argument above the first.
        out += command + QLatin1Char('{')
            + swapScriptArguments(second, commandName, depth + 1) + QLatin1Char('}')
            + QLatin1Char('{')
            + swapScriptArguments(first, commandName, depth + 1) + QLatin1Char('}');
        i = cursor;
    }
    return out;
}

QString convertColorCommands(const QString &text, int depth = 0)
{
    if (depth > kMaxMacroExpansionDepth)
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
        if (command != QStringLiteral("\\color")) {
            out += command;
            i = pos;
            continue;
        }
        int cursor = skipSpaces(text, pos);
        QString colorName;
        if (!readBracedGroup(text, cursor, colorName)) {
            out += command;
            i = pos;
            continue;
        }
        cursor = skipSpaces(text, cursor);
        if (cursor < text.size() && text.at(cursor) == QLatin1Char('{')) {
            QString body;
            if (readBracedGroup(text, cursor, body)) {
                out += QStringLiteral("\\textcolor{") + colorName + QStringLiteral("}{")
                    + convertColorCommands(body, depth + 1) + QLatin1Char('}');
                i = cursor;
                continue;
            }
        }
        out += command + QLatin1Char('{') + colorName + QLatin1Char('}');
        i = cursor;
    }
    return out;
}

QString unicodeToLatexSymbol(QChar ch)
{
    const ushort u = ch.unicode();
    switch (u) {
    case 0x00AC: return QStringLiteral("\\neg ");
    case 0x00B1: return QStringLiteral("\\pm ");
    case 0x00B7: return QStringLiteral("\\cdot ");
    case 0x00D7: return QStringLiteral("\\times ");
    case 0x00F7: return QStringLiteral("\\div ");
    case 0x2190: return QStringLiteral("\\leftarrow ");
    case 0x2192: return QStringLiteral("\\to ");
    case 0x21D2: return QStringLiteral("\\Rightarrow ");
    case 0x21D4: return QStringLiteral("\\Leftrightarrow ");
    case 0x2202: return QStringLiteral("\\partial ");
    case 0x2205: return QStringLiteral("\\emptyset ");
    case 0x2207: return QStringLiteral("\\nabla ");
    case 0x2208: return QStringLiteral("\\in ");
    case 0x2209: return QStringLiteral("\\notin ");
    case 0x220F: return QStringLiteral("\\prod ");
    case 0x2211: return QStringLiteral("\\sum ");
    case 0x2212: return QStringLiteral("-");
    case 0x221E: return QStringLiteral("\\infty ");
    case 0x2227: return QStringLiteral("\\wedge ");
    case 0x2228: return QStringLiteral("\\vee ");
    case 0x2229: return QStringLiteral("\\cap ");
    case 0x222A: return QStringLiteral("\\cup ");
    case 0x222B: return QStringLiteral("\\int ");
    case 0x222C: return QStringLiteral("\\iint ");
    case 0x222D: return QStringLiteral("\\iiint ");
    case 0x222E: return QStringLiteral("\\oint ");
    case 0x223C: return QStringLiteral("\\sim ");
    case 0x2248: return QStringLiteral("\\approx ");
    case 0x2260: return QStringLiteral("\\neq ");
    case 0x2261: return QStringLiteral("\\equiv ");
    case 0x2264: return QStringLiteral("\\le ");
    case 0x2265: return QStringLiteral("\\ge ");
    case 0x2329:
    case 0x27E8: return QStringLiteral("\\langle ");
    case 0x232A:
    case 0x27E9: return QStringLiteral("\\rangle ");
    case 0x2016: return QStringLiteral("\\| ");
    case 0x2026:
    case 0x22EF: return QStringLiteral("\\cdots ");
    case 0x03B1: return QStringLiteral("\\alpha ");
    case 0x03B2: return QStringLiteral("\\beta ");
    case 0x03B3: return QStringLiteral("\\gamma ");
    case 0x03B4: return QStringLiteral("\\delta ");
    case 0x03B5: return QStringLiteral("\\varepsilon ");
    case 0x03B6: return QStringLiteral("\\zeta ");
    case 0x03B7: return QStringLiteral("\\eta ");
    case 0x03B8: return QStringLiteral("\\theta ");
    case 0x03BB: return QStringLiteral("\\lambda ");
    case 0x03BC: return QStringLiteral("\\mu ");
    case 0x03BD: return QStringLiteral("\\nu ");
    case 0x03BE: return QStringLiteral("\\xi ");
    case 0x03C0: return QStringLiteral("\\pi ");
    case 0x03C1: return QStringLiteral("\\rho ");
    case 0x03C3: return QStringLiteral("\\sigma ");
    case 0x03C4: return QStringLiteral("\\tau ");
    case 0x03C6: return QStringLiteral("\\varphi ");
    case 0x03C7: return QStringLiteral("\\chi ");
    case 0x03C8: return QStringLiteral("\\psi ");
    case 0x03C9: return QStringLiteral("\\omega ");
    case 0x0393: return QStringLiteral("\\Gamma ");
    case 0x0394: return QStringLiteral("\\Delta ");
    case 0x0398: return QStringLiteral("\\Theta ");
    case 0x039B: return QStringLiteral("\\Lambda ");
    case 0x03A3: return QStringLiteral("\\Sigma ");
    case 0x03A6: return QStringLiteral("\\Phi ");
    case 0x03A9: return QStringLiteral("\\Omega ");
    default:
        return QString();
    }
}

QString escapeMathText(const QString &text)
{
    QString out;
    out.reserve(text.size());
    for (const QChar ch : text) {
        if (ch == QLatin1Char('\\') || ch == QLatin1Char('{') || ch == QLatin1Char('}')
            || ch == QLatin1Char('%') || ch == QLatin1Char('#') || ch == QLatin1Char('$')
            || ch == QLatin1Char('&') || ch == QLatin1Char('_')) {
            out += QLatin1Char('\\');
        }
        out += ch;
    }
    return out;
}

QString mathMlToken(const QString &raw, bool operatorToken)
{
    const QString trimmed = raw.trimmed();
    if (trimmed.isEmpty())
        return QString();
    if (trimmed.size() == 1) {
        const QChar ch = trimmed.at(0);
        const QString mapped = unicodeToLatexSymbol(ch);
        if (!mapped.isEmpty())
            return mapped;
        if (operatorToken) {
            if (ch == QLatin1Char('{') || ch == QLatin1Char('}'))
                return QLatin1Char('\\') + QString(ch);
            return QString(ch);
        }
        return QString(ch);
    }
    if (trimmed == QStringLiteral(">="))
        return QStringLiteral("\\ge ");
    if (trimmed == QStringLiteral("<="))
        return QStringLiteral("\\le ");
    if (trimmed == QStringLiteral("!="))
        return QStringLiteral("\\neq ");
    if (operatorToken) {
        static const QRegularExpression wordRe(QStringLiteral("^[A-Za-z]+$"));
        if (wordRe.match(trimmed).hasMatch())
            return QStringLiteral("\\operatorname{%1}").arg(trimmed);
        return QStringLiteral("\\text{%1}").arg(escapeMathText(trimmed));
    }
    if (trimmed.size() > 1) {
        static const QRegularExpression wordRe(QStringLiteral("^[A-Za-z]+$"));
        if (wordRe.match(trimmed).hasMatch())
            return QStringLiteral("\\mathrm{%1}").arg(trimmed);
    }
    return QStringLiteral("\\mathrm{%1}").arg(escapeMathText(trimmed));
}

struct MathMlNode
{
    QString name;
    QString text;
    QHash<QString, QString> attributes;
    QVector<MathMlNode> children;
};

constexpr int kMaxMathMlInputChars = 32 * 1024;
constexpr int kMaxMathMlNodes = 4096;
constexpr int kMaxMathMlDepth = 64;
constexpr int kMaxMathMlOutputChars = 65536;

bool readMathMlElement(QXmlStreamReader &reader, MathMlNode &node,
                       int depth, int &nodeCount)
{
    if (depth > kMaxMathMlDepth || ++nodeCount > kMaxMathMlNodes)
        return false;
    node.name = reader.name().toString().toLower();
    const QXmlStreamAttributes attributes = reader.attributes();
    for (const QXmlStreamAttribute &attribute : attributes) {
        node.attributes.insert(attribute.name().toString().toLower(),
                               attribute.value().toString());
    }
    while (!reader.atEnd()) {
        const QXmlStreamReader::TokenType token = reader.readNext();
        if (token == QXmlStreamReader::StartElement) {
            MathMlNode child;
            if (!readMathMlElement(reader, child, depth + 1, nodeCount))
                return false;
            node.children.append(child);
        } else if (token == QXmlStreamReader::Characters) {
            if (!reader.isWhitespace())
                node.text += reader.text().toString();
        } else if (token == QXmlStreamReader::EndElement) {
            return true;
        } else if (token == QXmlStreamReader::Invalid) {
            return false;
        }
    }
    return false;
}

bool takesSimpleScriptBase(const QString &base)
{
    const QString trimmed = base.trimmed();
    if (trimmed.size() == 1)
        return true;
    if (trimmed.startsWith(QLatin1Char('\\'))) {
        if (!trimmed.contains(QLatin1Char(' ')) && !trimmed.contains(QLatin1Char('{')))
            return true;
    }
    return trimmed.startsWith(QLatin1Char('{')) && trimmed.endsWith(QLatin1Char('}'));
}

QString convertMathMlNode(const MathMlNode &node, int depth, int &budget);

QString convertMathMlChildren(const MathMlNode &node, int depth, int &budget)
{
    QString out;
    for (const MathMlNode &child : node.children) {
        if (budget <= 0)
            break;
        out += convertMathMlNode(child, depth + 1, budget);
    }
    return out;
}

QString convertMathMlNode(const MathMlNode &node, int depth, int &budget)
{
    if (depth > kMaxMathMlDepth || budget <= 0)
        return QString();
    const QString &name = node.name;
    if (name == QStringLiteral("annotation") || name == QStringLiteral("annotation-xml")
        || name == QStringLiteral("none") || name == QStringLiteral("mprescripts")) {
        return QString();
    }
    auto finish = [&budget](QString value) {
        if (budget <= 0)
            return QString();
        if (value.size() > budget)
            value.truncate(budget);
        budget -= value.size();
        return value;
    };
    auto childAt = [&](int index) -> QString {
        if (index < 0 || index >= node.children.size() || budget <= 0)
            return QString();
        return convertMathMlNode(node.children.at(index), depth + 1, budget);
    };

    if (name == QStringLiteral("math") || name == QStringLiteral("mrow")
        || name == QStringLiteral("mpadded") || name == QStringLiteral("mstyle")
        || name == QStringLiteral("merror") || name == QStringLiteral("menclose")
        || name == QStringLiteral("maction") || name == QStringLiteral("mtd")
        || name == QStringLiteral("mtr")) {
        return finish(convertMathMlChildren(node, depth, budget));
    }
    if (name == QStringLiteral("semantics")) {
        for (const MathMlNode &child : node.children) {
            if (child.name != QStringLiteral("annotation")
                && child.name != QStringLiteral("annotation-xml")) {
                return finish(convertMathMlNode(child, depth + 1, budget));
            }
        }
        return QString();
    }
    if (name == QStringLiteral("mphantom"))
        return finish(QStringLiteral("\\phantom{") + convertMathMlChildren(node, depth, budget)
                      + QLatin1Char('}'));
    if (name == QStringLiteral("mi"))
        return finish(mathMlToken(node.text, false));
    if (name == QStringLiteral("mn"))
        return finish(node.text.trimmed());
    if (name == QStringLiteral("mo"))
        return finish(mathMlToken(node.text, true));
    if (name == QStringLiteral("mtext") || name == QStringLiteral("ms"))
        return finish(QStringLiteral("\\text{%1}").arg(escapeMathText(node.text.trimmed())));
    if (name == QStringLiteral("mspace"))
        return finish(QStringLiteral("\\,"));
    if (name == QStringLiteral("mfrac"))
        return finish(QStringLiteral("\\frac{%1}{%2}").arg(childAt(0), childAt(1)));
    if (name == QStringLiteral("msqrt"))
        return finish(QStringLiteral("\\sqrt{%1}").arg(convertMathMlChildren(node, depth, budget)));
    if (name == QStringLiteral("mroot"))
        return finish(QStringLiteral("\\sqrt[%1]{%2}").arg(childAt(1), childAt(0)));
    if (name == QStringLiteral("msup") || name == QStringLiteral("msub")
        || name == QStringLiteral("msubsup")) {
        QString base = childAt(0);
        const QString trimmedBase = base.trimmed();
        if (takesSimpleScriptBase(trimmedBase))
            base = trimmedBase;
        else
            base = QLatin1Char('{') + base + QLatin1Char('}');
        QString scripts;
        if (name == QStringLiteral("msub")) {
            scripts = QStringLiteral("_{%1}").arg(childAt(1));
        } else if (name == QStringLiteral("msup")) {
            scripts = QStringLiteral("^{%1}").arg(childAt(1));
        } else {
            scripts = QStringLiteral("_{%1}^{%2}").arg(childAt(1), childAt(2));
        }
        return finish(base + scripts);
    }
    if (name == QStringLiteral("mover"))
        return finish(QStringLiteral("\\overset{%1}{%2}").arg(childAt(1), childAt(0)));
    if (name == QStringLiteral("munder"))
        return finish(QStringLiteral("\\underset{%1}{%2}").arg(childAt(1), childAt(0)));
    if (name == QStringLiteral("munderover"))
        return finish(QStringLiteral("\\overset{%1}{\\underset{%2}{%3}}")
                          .arg(childAt(2), childAt(1), childAt(0)));
    if (name == QStringLiteral("mtable")) {
        QString rows;
        for (int r = 0; r < node.children.size() && budget > 0; ++r) {
            const MathMlNode &row = node.children.at(r);
            if (row.name != QStringLiteral("mtr") && row.name != QStringLiteral("mlabeledtr"))
                continue;
            if (!rows.isEmpty())
                rows += QStringLiteral(" \\\\ ");
            QString cells;
            for (const MathMlNode &cell : row.children) {
                if (cell.name != QStringLiteral("mtd"))
                    continue;
                if (!cells.isEmpty())
                    cells += QStringLiteral(" & ");
                cells += convertMathMlNode(cell, depth + 1, budget);
            }
            rows += cells;
        }
        return finish(QStringLiteral("\\begin{matrix}%1\\end{matrix}").arg(rows));
    }
    if (name == QStringLiteral("mfenced")) {
        QString open = node.attributes.value(QStringLiteral("open"), QStringLiteral("("));
        QString close = node.attributes.value(QStringLiteral("close"), QStringLiteral(")"));
        const QString separators = node.attributes.value(QStringLiteral("separators"),
                                                         QStringLiteral(","));
        const QChar separator = separators.isEmpty() ? QChar() : separators.at(0);
        QString body;
        for (int i = 0; i < node.children.size() && budget > 0; ++i) {
            if (i > 0 && !separator.isNull())
                body += separator;
            body += convertMathMlNode(node.children.at(i), depth + 1, budget);
        }
        return finish(open + body + close);
    }
    if (node.children.isEmpty()) {
        if (node.text.trimmed().isEmpty())
            return QString();
        return finish(mathMlToken(node.text, false));
    }
    return finish(convertMathMlChildren(node, depth, budget));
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

QString mathMlToLatex(const QString &xml)
{
    const QString input = xml.trimmed();
    if (input.isEmpty() || input.size() > kMaxMathMlInputChars)
        return QString();
    if (input.contains(QStringLiteral("<!DOCTYPE"), Qt::CaseInsensitive)
        || input.contains(QStringLiteral("<!ENTITY"), Qt::CaseInsensitive)) {
        return QString();
    }
    QString prepared = input;
    static const struct {
        const char *entity;
        ushort code;
    } entityMap[] = {
        {"&minus;", 0x2212}, {"&Integral;", 0x222B}, {"&int;", 0x222B},
        {"&infin;", 0x221E}, {"&sum;", 0x2211}, {"&prod;", 0x220F},
        {"&le;", 0x2264}, {"&ge;", 0x2265}, {"&ne;", 0x2260},
        {"&times;", 0x00D7}, {"&divide;", 0x00F7}, {"&plusmn;", 0x00B1},
        {"&part;", 0x2202}, {"&nabla;", 0x2207}, {"&isin;", 0x2208},
        {"&rarr;", 0x2192}, {"&larr;", 0x2190}, {"&alpha;", 0x03B1},
        {"&beta;", 0x03B2}, {"&gamma;", 0x03B3}, {"&delta;", 0x03B4},
        {"&pi;", 0x03C0}, {"&sigma;", 0x03C3}, {"&mu;", 0x03BC},
        {"&lambda;", 0x03BB}, {"&theta;", 0x03B8}, {"&omega;", 0x03C9},
    };
    for (const auto &item : entityMap) {
        prepared.replace(QLatin1String(item.entity), QString(QChar(item.code)));
    }

    QXmlStreamReader reader(prepared);
    MathMlNode root;
    int nodeCount = 0;
    bool foundRoot = false;
    while (!reader.atEnd()) {
        const QXmlStreamReader::TokenType token = reader.readNext();
        if (token == QXmlStreamReader::StartElement) {
            if (reader.name().toString().compare(QStringLiteral("math"), Qt::CaseInsensitive) != 0)
                return QString();
            if (!readMathMlElement(reader, root, 0, nodeCount))
                return QString();
            foundRoot = true;
            break;
        }
        if (token == QXmlStreamReader::Invalid || token == QXmlStreamReader::EntityReference)
            return QString();
    }
    if (!foundRoot || reader.hasError() || root.name != QStringLiteral("math"))
        return QString();
    int budget = kMaxMathMlOutputChars;
    return convertMathMlNode(root, 0, budget).trimmed();
}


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
    // JKQTMathText aliases land/lor to cap/cup; use the logical operators.
    out = replaceCommand(out, QStringLiteral("land"), QStringLiteral("\\wedge"));
    out = replaceCommand(out, QStringLiteral("lor"), QStringLiteral("\\vee"));
    out.replace(QStringLiteral("\\subsetneq"), QString(QChar(0x228A)));
    out.replace(QStringLiteral("\\supsetneq"), QString(QChar(0x228B)));

    // JKQTMathText implements \color as an unscoped switch while MathJax
    // treats \color{name}{body} as a scoped command; use \textcolor.
    out = convertColorCommands(out);
    // JKQTMathText draws the second argument of overset/underset as the
    // script and the first as the base, unlike LaTeX/MathJax.
    out = swapScriptArguments(out, QStringLiteral("overset"));
    out = swapScriptArguments(out, QStringLiteral("underset"));

    // JKQTMathText parses two-argument commands without skipping whitespace
    // between the closing brace of arg #1 and the opening brace of arg #2.
    out.replace(QRegularExpression(QStringLiteral("\\}\\s+\\{")), QStringLiteral("}{"));

    return out.trimmed();
}

QImage renderFormula(const QString &latex, int fontSize, const QColor &color,
                     int padding, qreal dpr, QSizeF *logicalSize, QString *error,
                     bool displayStyle)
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
    QString formula = normalizeLatex(expanded);
    if (!displayStyle && !formula.isEmpty())
        formula.prepend(QStringLiteral("\\textstyle "));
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
        JKQTMathText::ParseOptions parseOptions = JKQTMathText::DefaultParseOptions;
        parseOptions.setFlag(JKQTMathText::StartWithMathMode);

        if (math.parse(formula, JKQTMathText::LatexParser, parseOptions)) {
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
