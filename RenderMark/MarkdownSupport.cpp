#include "MarkdownSupport.h"

#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QRegularExpression>
#include <QSet>
#include <QStringList>

namespace MarkdownSupport {

QString escapeHtml(const QString &text)
{
    QString out;
    out.reserve(text.size());
    for (const QChar c : text) {
        switch (c.unicode()) {
        case '&':
            out += QStringLiteral("&amp;");
            break;
        case '<':
            out += QStringLiteral("&lt;");
            break;
        case '>':
            out += QStringLiteral("&gt;");
            break;
        case '"':
            out += QStringLiteral("&quot;");
            break;
        case '\'':
            out += QStringLiteral("&#39;");
            break;
        default:
            out += c;
            break;
        }
    }
    return out;
}

QString escapeAttr(const QString &text)
{
    QString out = escapeHtml(text);
    out.replace(QLatin1Char('\n'), QStringLiteral("&#10;"));
    out.replace(QLatin1Char('\r'), QStringLiteral("&#13;"));
    out.replace(QLatin1Char('\t'), QStringLiteral("&#9;"));
    return out;
}

bool isSafeLinkUrl(const QString &url)
{
    const QString value = url.trimmed();
    if (value.isEmpty())
        return false;
    for (const QChar c : value) {
        if (c.unicode() < 0x20)
            return false;
    }
    static const QRegularExpression safeRe(
        QStringLiteral("^(https?://|mailto:)"),
        QRegularExpression::CaseInsensitiveOption);
    return safeRe.match(value).hasMatch();
}

bool isRenderableLinkUrl(const QString &url)
{
    const QString value = url.trimmed();
    if (value.isEmpty())
        return false;
    for (const QChar c : value) {
        if (c.unicode() < 0x20)
            return false;
    }
    static const QRegularExpression schemeRe(
        QStringLiteral("^([a-zA-Z][a-zA-Z0-9+.-]*):"));
    const QRegularExpressionMatch match = schemeRe.match(value);
    if (!match.hasMatch())
        return true;
    const QString scheme = match.captured(1).toLower();
    return scheme != QStringLiteral("javascript")
        && scheme != QStringLiteral("vbscript")
        && scheme != QStringLiteral("file")
        && scheme != QStringLiteral("data");
}

bool isSafeImageUrl(const QString &url)
{
    const QString value = url.trimmed();
    if (value.isEmpty())
        return false;
    for (const QChar c : value) {
        if (c.unicode() < 0x20)
            return false;
    }
    const QRegularExpression schemeRe(
        QStringLiteral("^([a-zA-Z][a-zA-Z0-9+.-]*):"));
    const QRegularExpressionMatch match = schemeRe.match(value);
    if (!match.hasMatch())
        return true; // relative path
    const QString scheme = match.captured(1).toLower();
    if (scheme == QStringLiteral("http") || scheme == QStringLiteral("https")
        || scheme == QStringLiteral("file") || scheme == QStringLiteral("qrc")) {
        return true;
    }
    return scheme == QStringLiteral("data")
           && value.mid(match.capturedEnd()).startsWith(QStringLiteral("image/"),
                                                        Qt::CaseInsensitive);
}

QUrl resolveResourceUrl(const QString &rawUrl, const QUrl &baseUrl)
{
    QString value = rawUrl.trimmed();
    if (value.isEmpty())
        return QUrl();
    for (const QChar c : value) {
        if (c.unicode() < 0x20)
            return QUrl();
    }

    // Windows drive path or UNC-looking local path: let Qt build a local URL.
    static const QRegularExpression windowsDriveRe(QStringLiteral("^[A-Za-z]:[/\\\\]"));
    if (windowsDriveRe.match(value).hasMatch()) {
        QString local = value;
        local.replace(QLatin1Char('\\'), QLatin1Char('/'));
        return QUrl::fromLocalFile(local);
    }

    const QRegularExpression schemeRe(
        QStringLiteral("^([a-zA-Z][a-zA-Z0-9+.-]*):"));
    const QRegularExpressionMatch match = schemeRe.match(value);
    if (match.hasMatch()) {
        const QString scheme = match.captured(1).toLower();
        if (scheme == QStringLiteral("http") || scheme == QStringLiteral("https")
            || scheme == QStringLiteral("file") || scheme == QStringLiteral("qrc")
            || scheme == QStringLiteral("data")) {
            return QUrl(value);
        }
        return QUrl();
    }

    value.replace(QLatin1Char('\\'), QLatin1Char('/'));

    QUrl base = baseUrl;
    if (!base.isEmpty()) {
        // baseUrl is documented as the directory containing the Markdown. If
        // it does not end with a slash, treat it as a directory anyway so
        // QUrl::resolved() does not replace the last path segment.
        if (!base.path().endsWith(QLatin1Char('/')))
            base.setPath(base.path() + QLatin1Char('/'));
        return base.resolved(QUrl(value));
    }

    return QUrl::fromLocalFile(QFileInfo(value).absoluteFilePath());
}

namespace {

QString unescapeAttrValue(const QString &value)
{
    QString out = value;
    out.replace(QStringLiteral("&amp;"), QStringLiteral("&"));
    out.replace(QStringLiteral("&lt;"), QStringLiteral("<"));
    out.replace(QStringLiteral("&gt;"), QStringLiteral(">"));
    out.replace(QStringLiteral("&quot;"), QStringLiteral("\""));
    out.replace(QStringLiteral("&#39;"), QStringLiteral("'"));
    out.replace(QStringLiteral("&#x27;"), QStringLiteral("'"));
    return out;
}

QString escapeTextKeepEntities(const QString &text)
{
    static const QRegularExpression entityRe(
        QStringLiteral("^&(?:#\\d+|#x[0-9a-fA-F]+|[a-zA-Z][a-zA-Z0-9]+);"));
    QString out;
    out.reserve(text.size());
    int i = 0;
    while (i < text.size()) {
        const QChar c = text.at(i);
        if (c == QLatin1Char('&')) {
            const QRegularExpressionMatch match = entityRe.match(text.mid(i));
            if (match.hasMatch()) {
                out += match.captured(0);
                i += match.capturedLength();
                continue;
            }
            out += QStringLiteral("&amp;");
        } else if (c == QLatin1Char('<')) {
            out += QStringLiteral("&lt;");
        } else if (c == QLatin1Char('>')) {
            out += QStringLiteral("&gt;");
        } else {
            out += c;
        }
        ++i;
    }
    return out;
}

bool isAllowedTag(const QString &name)
{
    static const QSet<QString> allowed = {
        QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("strong"),
        QStringLiteral("i"), QStringLiteral("em"), QStringLiteral("u"),
        QStringLiteral("s"), QStringLiteral("strike"), QStringLiteral("del"),
        QStringLiteral("code"), QStringLiteral("pre"), QStringLiteral("br"),
        QStringLiteral("hr"), QStringLiteral("p"), QStringLiteral("div"),
        QStringLiteral("span"), QStringLiteral("blockquote"), QStringLiteral("ul"),
        QStringLiteral("ol"), QStringLiteral("li"), QStringLiteral("h1"),
        QStringLiteral("h2"), QStringLiteral("h3"), QStringLiteral("h4"),
        QStringLiteral("h5"), QStringLiteral("h6"), QStringLiteral("table"),
        QStringLiteral("caption"), QStringLiteral("col"), QStringLiteral("colgroup"),
        QStringLiteral("thead"), QStringLiteral("tbody"), QStringLiteral("tfoot"),
        QStringLiteral("tr"), QStringLiteral("th"), QStringLiteral("td"),
        QStringLiteral("img"), QStringLiteral("sub"), QStringLiteral("sup"),
        QStringLiteral("section"), QStringLiteral("address"), QStringLiteral("big"),
        QStringLiteral("center"), QStringLiteral("cite"), QStringLiteral("dfn"),
        QStringLiteral("dl"), QStringLiteral("dt"), QStringLiteral("dd"),
        QStringLiteral("q"), QStringLiteral("samp"), QStringLiteral("small"),
        QStringLiteral("tt"), QStringLiteral("var")
    };
    return allowed.contains(name);
}

bool isVoidTag(const QString &name)
{
    return name == QStringLiteral("br") || name == QStringLiteral("hr")
           || name == QStringLiteral("img");
}

// GFM tagfilter: these tags change how nested HTML is parsed, so their
// leading '<' is escaped instead of being emitted as markup.
bool isFilteredHtmlTag(const QString &name)
{
    static const QSet<QString> filtered = {
        QStringLiteral("title"), QStringLiteral("textarea"),
        QStringLiteral("style"), QStringLiteral("xmp"),
        QStringLiteral("iframe"), QStringLiteral("noembed"),
        QStringLiteral("noframes"), QStringLiteral("script"),
        QStringLiteral("plaintext")
    };
    return filtered.contains(name);
}

QString sanitizeStyle(const QString &style)
{
    static const QSet<QString> allowedProps = {
        QStringLiteral("color"), QStringLiteral("background-color"),
        QStringLiteral("font-weight"), QStringLiteral("font-style"),
        QStringLiteral("text-decoration"), QStringLiteral("text-align"),
        QStringLiteral("font-family"), QStringLiteral("font-size")
    };
    static const QRegularExpression unsafeRe(
        QStringLiteral("url\\s*\\(|expression\\s*\\(|javascript:|@import|behavior\\s*:|-moz-binding"),
        QRegularExpression::CaseInsensitiveOption);
    QStringList kept;
    const QStringList declarations = style.split(QLatin1Char(';'), Qt::SkipEmptyParts);
    for (const QString &declaration : declarations) {
        const int colon = declaration.indexOf(QLatin1Char(':'));
        if (colon <= 0)
            continue;
        const QString prop = declaration.left(colon).trimmed().toLower();
        const QString value = declaration.mid(colon + 1).trimmed();
        if (!allowedProps.contains(prop) || value.isEmpty())
            continue;
        if (unsafeRe.match(value).hasMatch())
            continue;
        // Conservative value character set: colours, numbers, keywords and
        // comma-separated font fallbacks only.
        static const QRegularExpression valueRe(
            QStringLiteral("^[#a-zA-Z0-9(),.%\\s'\"_-]+$"));
        if (!valueRe.match(value).hasMatch())
            continue;
        kept << (prop + QLatin1Char(':') + value);
    }
    return kept.join(QLatin1Char(';'));
}

QString sanitizeTagAttributes(const QString &tagName,
                              const QHash<QString, QString> &attrs,
                              bool *selfClosing,
                              const QUrl &baseUrl,
                              bool allowRemoteImages)
{
    QString out = QStringLiteral("<") + tagName;

    if (tagName == QStringLiteral("a")) {
        const QString href = unescapeAttrValue(attrs.value(QStringLiteral("href")));
        if (attrs.contains(QStringLiteral("href"))
            && (href.trimmed().isEmpty() || isRenderableLinkUrl(href)))
            out += QStringLiteral(" href=\"") + escapeAttr(href.trimmed()) + QLatin1Char('"');
        if (attrs.contains(QStringLiteral("title")))
            out += QStringLiteral(" title=\"")
                   + escapeAttr(unescapeAttrValue(attrs.value(QStringLiteral("title"))))
                   + QLatin1Char('"');
    } else if (tagName == QStringLiteral("img")) {
        const QString rawSrc = unescapeAttrValue(attrs.value(QStringLiteral("src")));
        if (isSafeImageUrl(rawSrc)) {
            const QUrl resolved = resolveResourceUrl(rawSrc, baseUrl);
            const QString scheme = resolved.scheme().toLower();
            const bool remote = scheme == QStringLiteral("http")
                || scheme == QStringLiteral("https");
            if (!resolved.isEmpty() && (allowRemoteImages || !remote))
                out += QStringLiteral(" src=\"") + escapeAttr(resolved.toString())
                       + QLatin1Char('"');
        }
        if (attrs.contains(QStringLiteral("alt")))
            out += QStringLiteral(" alt=\"")
                   + escapeAttr(unescapeAttrValue(attrs.value(QStringLiteral("alt"))))
                   + QLatin1Char('"');
        if (attrs.contains(QStringLiteral("title")))
            out += QStringLiteral(" title=\"")
                   + escapeAttr(unescapeAttrValue(attrs.value(QStringLiteral("title"))))
                   + QLatin1Char('"');
    }

    static const QStringList numericAttrs = {
        QStringLiteral("width"), QStringLiteral("height"),
        QStringLiteral("colspan"), QStringLiteral("rowspan")
    };
    for (const QString &attr : numericAttrs) {
        if (!attrs.contains(attr))
            continue;
        bool ok = false;
        const int num = unescapeAttrValue(attrs.value(attr)).trimmed().toInt(&ok);
        if (ok && num > 0 && num <= 8192)
            out += QLatin1Char(' ') + attr + QStringLiteral("=\"") + QString::number(num)
                   + QLatin1Char('"');
    }

    if (attrs.contains(QStringLiteral("align"))) {
        const QString align = unescapeAttrValue(attrs.value(QStringLiteral("align"))).toLower();
        if (align == QStringLiteral("left") || align == QStringLiteral("center")
            || align == QStringLiteral("right")) {
            out += QStringLiteral(" align=\"") + align + QLatin1Char('"');
        }
    }

    if (attrs.contains(QStringLiteral("style"))) {
        const QString style = sanitizeStyle(unescapeAttrValue(attrs.value(QStringLiteral("style"))));
        if (!style.isEmpty())
            out += QStringLiteral(" style=\"") + escapeAttr(style) + QLatin1Char('"');
    }

    if (selfClosing && *selfClosing && !isVoidTag(tagName))
        *selfClosing = false;

    out += (isVoidTag(tagName) ? QStringLiteral(" />") : QStringLiteral(">"));
    return out;
}

} // namespace

QString sanitizeHtml(const QString &html, const QUrl &baseUrl,
                     bool allowRemoteImages)
{
    QString out;
    out.reserve(html.size());

    int i = 0;
    const int n = html.size();
    while (i < n) {
        if (html.at(i) != QLatin1Char('<')) {
            int next = html.indexOf(QLatin1Char('<'), i);
            if (next < 0)
                next = n;
            out += escapeTextKeepEntities(html.mid(i, next - i));
            i = next;
            continue;
        }

        // Comments / doctype / processing instructions are dropped.
        if (html.mid(i, 4) == QStringLiteral("<!--")) {
            const int end = html.indexOf(QStringLiteral("-->"), i + 4);
            i = end < 0 ? n : end + 3;
            continue;
        }
        if (i + 1 < n && (html.at(i + 1) == QLatin1Char('!') || html.at(i + 1) == QLatin1Char('?'))) {
            const int end = html.indexOf(QLatin1Char('>'), i + 2);
            i = end < 0 ? n : end + 1;
            continue;
        }

        const bool closing = (i + 1 < n && html.at(i + 1) == QLatin1Char('/'));
        const int nameStart = i + (closing ? 2 : 1);
        int nameEnd = nameStart;
        while (nameEnd < n
               && (html.at(nameEnd).isLetterOrNumber() || html.at(nameEnd) == QLatin1Char('-'))) {
            ++nameEnd;
        }
        if (nameEnd == nameStart) {
            out += QStringLiteral("&lt;");
            ++i;
            continue;
        }
        const QString tagName = html.mid(nameStart, nameEnd - nameStart).toLower();

        // GFM tagfilter: escape the leading '<' and leave the tag text visible.
        if (isFilteredHtmlTag(tagName)) {
            out += QStringLiteral("&lt;");
            ++i;
            continue;
        }

        // Find the end of the tag while respecting quoted attributes.
        int tagEnd = nameEnd;
        QChar quote;
        while (tagEnd < n) {
            const QChar c = html.at(tagEnd);
            if (!quote.isNull()) {
                if (c == quote)
                    quote = QChar();
            } else if (c == QLatin1Char('"') || c == QLatin1Char('\'')) {
                quote = c;
            } else if (c == QLatin1Char('>')) {
                break;
            }
            ++tagEnd;
        }
        if (tagEnd >= n) {
            out += escapeTextKeepEntities(html.mid(i));
            break;
        }

        if (closing) {
            if (isAllowedTag(tagName) && !isVoidTag(tagName))
                out += QStringLiteral("</") + tagName + QLatin1Char('>');
            i = tagEnd + 1;
            continue;
        }

        const QString attrText = html.mid(nameEnd, tagEnd - nameEnd);
        const bool selfClosing = attrText.trimmed().endsWith(QLatin1Char('/'));
        QHash<QString, QString> attrs;
        static const QRegularExpression attrRe(QStringLiteral(
            "([A-Za-z_:][A-Za-z0-9_.:-]*)\\s*(?:=\\s*(?:\"([^\"]*)\"|'([^']*)'|([^\\s\"'=<>`]+)))?"));
        auto it = attrRe.globalMatch(attrText);
        while (it.hasNext()) {
            const QRegularExpressionMatch match = it.next();
            QString value;
            if (!match.captured(2).isNull())
                value = match.captured(2);
            else if (!match.captured(3).isNull())
                value = match.captured(3);
            else
                value = match.captured(4);
            attrs.insert(match.captured(1).toLower(), value);
        }

        if (isAllowedTag(tagName)) {
            if (tagName == QStringLiteral("img") && !allowRemoteImages) {
                const QString rawSrc = unescapeAttrValue(attrs.value(QStringLiteral("src")));
                const QUrl resolved = resolveResourceUrl(rawSrc, baseUrl);
                const QString scheme = resolved.scheme().toLower();
                if (scheme == QStringLiteral("http") || scheme == QStringLiteral("https")) {
                    out += escapeTextKeepEntities(attrs.value(QStringLiteral("alt")));
                    i = tagEnd + 1;
                    continue;
                }
            }
            bool selfClose = selfClosing;
            out += sanitizeTagAttributes(tagName, attrs, &selfClose, baseUrl,
                                         allowRemoteImages);
        }
        i = tagEnd + 1;
    }

    return out;
}

} // namespace MarkdownSupport
