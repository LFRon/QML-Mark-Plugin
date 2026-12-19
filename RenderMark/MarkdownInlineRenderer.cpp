#include "MarkdownInlineRenderer.h"

#include "MathRenderer.h"
#include "MarkdownSupport.h"

#include <QBuffer>
#include <QCache>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QFile>
#include <QImageReader>
#include <QJSEngine>
#include <QJSValue>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QRegularExpression>
#include <QSet>
#include <QTextBlock>
#include <QTextBlockFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTimer>

#include <limits>
#include <memory>

namespace {

constexpr qint64 kMaxImageBytes = 16 * 1024 * 1024;
constexpr int kMaxImageDimension = 8192;
constexpr qint64 kMaxImagePixels = 16 * 1024 * 1024;
constexpr int kMaxImageCacheCost = 64 * 1024 * 1024;
constexpr int kMaxFailedResources = 512;
constexpr int kMaxInlineRecursionDepth = 64;

QCache<QString, QImage> &resourceImageCache()
{
    static QCache<QString, QImage> cache(kMaxImageCacheCost);
    return cache;
}

QSet<QString> &failedResourceCache()
{
    static QSet<QString> cache;
    return cache;
}

void markResourceFailed(const QString &key)
{
    auto &failed = failedResourceCache();
    if (failed.size() >= kMaxFailedResources)
        failed.clear();
    failed.insert(key);
}

QSet<QString> &loadingResources()
{
    static QSet<QString> set;
    return set;
}

QList<QPointer<MarkdownInlineRenderer>> &liveRenderers()
{
    static QList<QPointer<MarkdownInlineRenderer>> list;
    return list;
}

void insertCachedResource(const QString &key, const QImage &image)
{
    if (image.isNull())
        return;
    const qint64 bytes = qint64(image.width()) * qint64(image.height())
        * qMax(1, image.depth() / 8);
    const int cost = int(qBound<qint64>(1, bytes, qint64(kMaxImageCacheCost)));
    resourceImageCache().insert(key, new QImage(image), cost);
}

void notifyLiveRenderers()
{
    const auto list = liveRenderers();
    for (MarkdownInlineRenderer *renderer : list) {
        if (renderer)
            renderer->rerender();
    }
}

QNetworkAccessManager *sharedNetworkManager()
{
    static QPointer<QNetworkAccessManager> manager;
    if (!manager)
        manager = new QNetworkAccessManager(QCoreApplication::instance());
    return manager;
}

bool imageTooLarge(const QImage &image)
{
    if (image.isNull())
        return false;
    if (image.width() > kMaxImageDimension || image.height() > kMaxImageDimension)
        return true;
    return qint64(image.width()) * qint64(image.height()) > kMaxImagePixels;
}

QByteArray percentDecode(const QByteArray &input)
{
    QByteArray out;
    out.reserve(input.size());
    for (int i = 0; i < input.size(); ++i) {
        if (input.at(i) == '%' && i + 2 < input.size()) {
            bool ok = false;
            const int hi = QString::fromLatin1(input.mid(i + 1, 1)).toInt(&ok, 16);
            const int lo = ok ? QString::fromLatin1(input.mid(i + 2, 1)).toInt(&ok, 16) : 0;
            if (ok) {
                out.append(char((hi << 4) | lo));
                i += 2;
                continue;
            }
        }
        out.append(input.at(i));
    }
    return out;
}

QImage readImageDevice(QIODevice *device);

QImage decodeDataImage(const QUrl &url)
{
    const QString text = QString::fromLatin1(url.toEncoded(QUrl::None));
    const QRegularExpression dataRe(QStringLiteral("^data:image/[^;,]+(;[^,]*)?,(.*)$"),
                                    QRegularExpression::CaseInsensitiveOption
                                        | QRegularExpression::DotMatchesEverythingOption);
    const QRegularExpressionMatch match = dataRe.match(text);
    if (!match.hasMatch())
        return QImage();
    const bool base64 = match.captured(1).contains(QStringLiteral("base64"), Qt::CaseInsensitive);
    const QByteArray payload = match.captured(2).toLatin1();
    if (payload.size() > kMaxImageBytes * 2)
        return QImage();
    const QByteArray bytes = base64 ? QByteArray::fromBase64(payload) : percentDecode(payload);
    if (bytes.isEmpty() || bytes.size() > kMaxImageBytes)
        return QImage();
    QBuffer buffer;
    buffer.setData(bytes);
    if (!buffer.open(QIODevice::ReadOnly))
        return QImage();
    return readImageDevice(&buffer);
}

QImage readImageDevice(QIODevice *device)
{
    if (!device)
        return QImage();
    QImageReader reader;
    if (device->isSequential()) {
        QByteArray data = device->read(kMaxImageBytes + 1);
        if (data.size() > kMaxImageBytes)
            return QImage();
        QBuffer buffer(&data);
        buffer.open(QIODevice::ReadOnly);
        reader.setDevice(&buffer);
        reader.setAutoTransform(true);
        return reader.read();
    }
    reader.setDevice(device);
    reader.setAutoTransform(true);
    const QSize size = reader.size();
    if (size.isValid()) {
        if (size.width() > kMaxImageDimension || size.height() > kMaxImageDimension
            || qint64(size.width()) * qint64(size.height()) > kMaxImagePixels) {
            return QImage();
        }
    }
    return reader.read();
}

bool startRemoteImageRequest(const QUrl &url, const QString &cacheKey)
{
    if (loadingResources().contains(cacheKey))
        return true;
    QNetworkAccessManager *manager = sharedNetworkManager();
    if (!manager)
        return false;

    QNetworkRequest request(url);
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
    request.setTransferTimeout(15000);
#endif
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply *reply = manager->get(request);
    loadingResources().insert(cacheKey);

    const auto buffer = std::make_shared<QByteArray>();
    const auto tooLarge = std::make_shared<bool>(false);
    const auto appendChunk = [reply, buffer, tooLarge]() {
        if (*tooLarge)
            return;
        const qint64 remaining = kMaxImageBytes + 1 - buffer->size();
        if (remaining <= 0) {
            *tooLarge = true;
            reply->abort();
            return;
        }
        buffer->append(reply->read(qMin<qint64>(remaining, 64 * 1024)));
        if (buffer->size() > kMaxImageBytes) {
            *tooLarge = true;
            reply->abort();
        }
    };
    QObject::connect(reply, &QNetworkReply::readyRead, reply, appendChunk);
    QObject::connect(reply, &QNetworkReply::finished, reply,
                     [reply, buffer, tooLarge, cacheKey, appendChunk]() {
        if (!*tooLarge && reply->bytesAvailable() > 0)
            appendChunk();
        const bool ok = !*tooLarge && reply->error() == QNetworkReply::NoError
            && reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() < 400;
        reply->deleteLater();
        loadingResources().remove(cacheKey);

        QImage image;
        if (ok) {
            QBuffer dataBuffer;
            dataBuffer.setData(*buffer);
            if (dataBuffer.open(QIODevice::ReadOnly))
                image = readImageDevice(&dataBuffer);
        }
        if (image.isNull() || imageTooLarge(image)) {
            markResourceFailed(cacheKey);
        } else {
            insertCachedResource(cacheKey, image);
            failedResourceCache().remove(cacheKey);
        }
        notifyLiveRenderers();
    });
    return true;
}

QImage loadImageResource(const QUrl &url)
{
    const QString cacheKey = url.toString();
    auto &cache = resourceImageCache();
    if (QImage *cached = cache.object(cacheKey))
        return *cached;
    if (failedResourceCache().contains(cacheKey))
        return QImage();

    QImage image;
    const QString scheme = url.scheme().toLower();
    if (scheme == QStringLiteral("http") || scheme == QStringLiteral("https")) {
        startRemoteImageRequest(url, cacheKey);
        return QImage();
    }
    if (scheme == QStringLiteral("data")) {
        image = decodeDataImage(url);
    } else if (scheme == QStringLiteral("file")) {
        const QString path = url.toLocalFile();
        if (!path.isEmpty()) {
            QFile file(path);
            if (file.open(QIODevice::ReadOnly))
                image = readImageDevice(&file);
        }
    } else if (scheme == QStringLiteral("qrc")) {
        QString path = url.path();
        if (!path.startsWith(QLatin1Char('/')))
            path.prepend(QLatin1Char('/'));
        QFile file(QStringLiteral(":") + path);
        if (file.open(QIODevice::ReadOnly))
            image = readImageDevice(&file);
    }

    if (image.isNull() || imageTooLarge(image)) {
        markResourceFailed(cacheKey);
        return QImage();
    }
    insertCachedResource(cacheKey, image);
    return image;
}

QString callbackNameForType(const QString &type)
{
    if (type == QStringLiteral("text"))
        return QStringLiteral("textNodeCallback");
    if (type == QStringLiteral("strong"))
        return QStringLiteral("strongNodeCallback");
    if (type == QStringLiteral("emph"))
        return QStringLiteral("emphasisNodeCallback");
    if (type == QStringLiteral("strikethrough"))
        return QStringLiteral("strikethroughNodeCallback");
    if (type == QStringLiteral("code"))
        return QStringLiteral("codeNodeCallback");
    if (type == QStringLiteral("link"))
        return QStringLiteral("linkNodeCallback");
    if (type == QStringLiteral("image"))
        return QStringLiteral("imageNodeCallback");
    if (type == QStringLiteral("html_inline"))
        return QStringLiteral("htmlInlineNodeCallback");
    if (type == QStringLiteral("html_block"))
        return QStringLiteral("htmlBlockNodeCallback");
    if (type == QStringLiteral("footnote_reference"))
        return QStringLiteral("footnoteReferenceNodeCallback");
    if (type == QStringLiteral("math_inline"))
        return QStringLiteral("mathInlineNodeCallback");
    if (type == QStringLiteral("math_block"))
        return QStringLiteral("mathBlockNodeCallback");
    if (type == QStringLiteral("softbreak"))
        return QStringLiteral("softbreakNodeCallback");
    if (type == QStringLiteral("linebreak"))
        return QStringLiteral("linebreakNodeCallback");
    if (type == QStringLiteral("unknown"))
        return QStringLiteral("unknownNodeCallback");
    return QString();
}

} // namespace

struct MarkdownInlineRenderer::RenderContext
{
    MarkdownInlineRenderer *self = nullptr;
    QObject *renderMark = nullptr;
    QUrl baseUrl;
    int htmlPolicy = 1;
    bool preserveSoftBreaks = false;
    bool hardBreaks = false;
    bool allowRemoteImages = true;
    QVariantMap style;
    bool hasHookValue = false;
    QJSValue hooks;
    bool hasHooksMap = false;
    QVariantMap hooksMap;
    QHash<QString, QImage> resources;
    qreal availableWidth = 0;
    int headingLevel = 0;
    bool isTableCell = false;
    bool isHeaderCell = false;

    QString styleValue(const char *key, const QString &fallback) const
    {
        const QVariant value = style.value(QString::fromLatin1(key));
        if (!value.isValid() || !value.canConvert<QString>())
            return fallback;
        const QString text = value.toString();
        return text.isEmpty() ? fallback : text;
    }

    qreal styleNumber(const char *key, qreal fallback) const
    {
        const QVariant value = style.value(QString::fromLatin1(key));
        if (!value.isValid())
            return fallback;
        bool ok = false;
        const qreal number = value.toReal(&ok);
        return ok ? number : fallback;
    }

    QString textColor() const
    {
        return styleValue("textColor", QStringLiteral("#1a1a2e"));
    }
};

MarkdownInlineRenderer::MarkdownInlineRenderer(QObject *parent)
    : QObject(parent)
{
    liveRenderers().append(this);
}

MarkdownInlineRenderer::~MarkdownInlineRenderer()
{
    liveRenderers().removeAll(this);
}

MarkNodeRow MarkdownInlineRenderer::node() const
{
    return _node;
}

void MarkdownInlineRenderer::setNode(const MarkNodeRow &node)
{
    _node = node;
    emit nodeChanged();
    scheduleRender();
}

QObject *MarkdownInlineRenderer::renderMark() const
{
    return _renderMark;
}

void MarkdownInlineRenderer::setRenderMark(QObject *mark)
{
    if (_renderMark == mark)
        return;
    _renderMark = mark;
    emit renderMarkChanged();
    scheduleRender();
}

QQuickTextDocument *MarkdownInlineRenderer::textDocument() const
{
    return _textDocument;
}

void MarkdownInlineRenderer::setTextDocument(QQuickTextDocument *document)
{
    if (_textDocument == document)
        return;
    _textDocument = document;
    emit textDocumentChanged();
    scheduleRender();
}

int MarkdownInlineRenderer::headingLevel() const
{
    return _headingLevel;
}

void MarkdownInlineRenderer::setHeadingLevel(int level)
{
    if (_headingLevel == level)
        return;
    _headingLevel = level;
    emit headingLevelChanged();
    scheduleRender();
}

bool MarkdownInlineRenderer::isTableCell() const
{
    return _isTableCell;
}

void MarkdownInlineRenderer::setIsTableCell(bool value)
{
    if (_isTableCell == value)
        return;
    _isTableCell = value;
    emit isTableCellChanged();
    scheduleRender();
}

bool MarkdownInlineRenderer::isHeaderCell() const
{
    return _isHeaderCell;
}

void MarkdownInlineRenderer::setIsHeaderCell(bool value)
{
    if (_isHeaderCell == value)
        return;
    _isHeaderCell = value;
    emit isHeaderCellChanged();
    scheduleRender();
}

QVariantMap MarkdownInlineRenderer::styleConfig() const
{
    return _styleConfig;
}

void MarkdownInlineRenderer::setStyleConfig(const QVariantMap &config)
{
    if (_styleConfig == config)
        return;
    _styleConfig = config;
    emit styleConfigChanged();
    scheduleRender();
}

qreal MarkdownInlineRenderer::availableWidth() const
{
    return _availableWidth;
}

void MarkdownInlineRenderer::setAvailableWidth(qreal width)
{
    if (qFuzzyCompare(_availableWidth + 1.0, width + 1.0))
        return;
    _availableWidth = width;
    emit availableWidthChanged();
    scheduleRender();
}

QString MarkdownInlineRenderer::html() const
{
    return _html;
}

void MarkdownInlineRenderer::scheduleRender()
{
    if (_renderScheduled)
        return;
    _renderScheduled = true;
    QTimer::singleShot(0, this, [this]() {
        _renderScheduled = false;
        renderNow();
    });
}

void MarkdownInlineRenderer::rerender()
{
    if (_node.type.isEmpty())
        return;
    if (_renderScheduled)
        return;
    scheduleRender();
}

void MarkdownInlineRenderer::applyLineHeight(qreal multiplier)
{
    if (!_textDocument || multiplier <= 0)
        return;
    QTextDocument *doc = _textDocument->textDocument();
    if (!doc)
        return;
    const int height = qRound(multiplier * 100.0);
    if (height <= 0)
        return;
    QTextCursor cursor(doc);
    cursor.beginEditBlock();
    for (QTextBlock block = doc->begin(); block.isValid(); block = block.next()) {
        QTextBlockFormat format = block.blockFormat();
        if (format.lineHeightType() == QTextBlockFormat::ProportionalHeight
            && qRound(format.lineHeight()) == height) {
            continue;
        }
        format.setLineHeight(height, QTextBlockFormat::ProportionalHeight);
        QTextCursor blockCursor(block);
        blockCursor.setBlockFormat(format);
    }
    cursor.endEditBlock();
}

QString MarkdownInlineRenderer::effectiveFontSize(RenderContext &ctx) const
{
    const int level = ctx.headingLevel > 0 ? ctx.headingLevel : _headingLevel;
    if (level >= 1 && level <= 6) {
        const QString key = QStringLiteral("h%1Size").arg(level);
        return ctx.styleValue(key.toLatin1().constData(),
                              ctx.styleValue("baseFontSize", QStringLiteral("14")));
    }
    if (ctx.isTableCell || _isTableCell)
        return ctx.styleValue("paragraphFontSize",
                              ctx.styleValue("baseFontSize", QStringLiteral("14")));
    return ctx.styleValue("paragraphFontSize",
                          ctx.styleValue("baseFontSize", QStringLiteral("14")));
}

QString MarkdownInlineRenderer::resourceKey(const QString &prefix, const QString &value) const
{
    const QByteArray hash = QCryptographicHash::hash(value.toUtf8(), QCryptographicHash::Sha1)
                                .toHex();
    return prefix + QString::fromLatin1(hash);
}

QString MarkdownInlineRenderer::renderChildren(const MarkNodeRow &node, RenderContext &ctx,
                                                 int depth)
{
    if (!node.childModel || depth > kMaxInlineRecursionDepth)
        return QString();
    QString out;
    const int count = node.childModel->count();
    out.reserve(count * 16);
    for (int i = 0; i < count; ++i) {
        const MarkNodeRow child = node.childModel->at(i);
        out += renderNode(child, ctx, depth);
    }
    return out;
}

QString MarkdownInlineRenderer::renderNode(const MarkNodeRow &node, RenderContext &ctx,
                                           int depth)
{
    if (node.type.isEmpty())
        return QString();
    if (depth > kMaxInlineRecursionDepth)
        return MarkdownSupport::escapeHtml(node.plainText.isEmpty() ? node.content
                                                                    : node.plainText);

    const QString type = node.type;
    QString html;
    QString hookKey = type;

    if (type == QStringLiteral("text")) {
        html = MarkdownSupport::escapeHtml(node.content);
    } else if (type == QStringLiteral("softbreak")) {
        html = (ctx.preserveSoftBreaks || ctx.hardBreaks) ? QStringLiteral("<br/>")
                                                           : QStringLiteral(" ");
    } else if (type == QStringLiteral("linebreak")) {
        html = QStringLiteral("<br/>");
    } else if (type == QStringLiteral("strong")) {
        const QString inner = renderChildren(node, ctx, depth + 1);
        const QString color = ctx.styleValue("strongColor", ctx.textColor());
        const bool bold = ctx.style.value(QStringLiteral("strongBold")).isValid()
            ? ctx.style.value(QStringLiteral("strongBold")).toBool() : true;
        const QString style = QStringLiteral("color:") + MarkdownSupport::escapeAttr(color)
            + (bold ? QStringLiteral("; font-weight:700") : QString());
        html = QStringLiteral("<span style=\"") + style + QStringLiteral("\">") + inner
            + QStringLiteral("</span>");
    } else if (type == QStringLiteral("emph")) {
        hookKey = QStringLiteral("emphasis");
        const QString inner = renderChildren(node, ctx, depth + 1);
        const QString color = ctx.styleValue("emphasisColor", ctx.textColor());
        const bool italic = ctx.style.value(QStringLiteral("emphasisItalic")).isValid()
            ? ctx.style.value(QStringLiteral("emphasisItalic")).toBool() : true;
        const QString style = QStringLiteral("color:") + MarkdownSupport::escapeAttr(color)
            + (italic ? QStringLiteral("; font-style:italic") : QString());
        html = QStringLiteral("<span style=\"") + style + QStringLiteral("\">") + inner
            + QStringLiteral("</span>");
    } else if (type == QStringLiteral("strikethrough")) {
        const QString inner = renderChildren(node, ctx, depth + 1);
        const QString color = ctx.styleValue("strikethroughColor", ctx.textColor());
        const bool strike = ctx.style.value(QStringLiteral("strikethroughStrikeout")).isValid()
            ? ctx.style.value(QStringLiteral("strikethroughStrikeout")).toBool() : true;
        const QString style = QStringLiteral("color:") + MarkdownSupport::escapeAttr(color)
            + (strike ? QStringLiteral("; text-decoration:line-through") : QString());
        html = QStringLiteral("<span style=\"") + style + QStringLiteral("\">") + inner
            + QStringLiteral("</span>");
    } else if (type == QStringLiteral("code")) {
        const QString codeColor = ctx.styleValue("codeColor", ctx.textColor());
        const QString codeBg = ctx.styleValue("codeBackground", QStringLiteral("#f1f5f9"));
        const QString mono = ctx.styleValue("codeFontFamily", QStringLiteral("monospace"));
        html = QStringLiteral("<span style=\"font-family:")
            + MarkdownSupport::escapeAttr(mono) + QStringLiteral("; color:")
            + MarkdownSupport::escapeAttr(codeColor) + QStringLiteral("; background-color:")
            + MarkdownSupport::escapeAttr(codeBg) + QStringLiteral(";\">")
            + MarkdownSupport::escapeHtml(node.content) + QStringLiteral("</span>");
    } else if (type == QStringLiteral("link")) {
        const QString label = renderChildren(node, ctx, depth + 1);
        const QString href = node.url.trimmed();
        const bool renderableHref = href.isEmpty()
            || MarkdownSupport::isRenderableLinkUrl(href);
        if (!renderableHref) {
            html = label;
        } else {
            const QString linkColor = ctx.styleValue("linkColor", QStringLiteral("#2563eb"));
            const bool underline = ctx.style.value(QStringLiteral("linkUnderline")).isValid()
                ? ctx.style.value(QStringLiteral("linkUnderline")).toBool() : true;
            html = QStringLiteral("<a href=\"") + MarkdownSupport::escapeAttr(href)
                + QLatin1Char('"');
            if (!node.title.isEmpty())
                html += QStringLiteral(" title=\"") + MarkdownSupport::escapeAttr(node.title)
                    + QLatin1Char('"');
            html += QStringLiteral(" style=\"color:") + MarkdownSupport::escapeAttr(linkColor)
                + QStringLiteral("; text-decoration:")
                + (underline ? QStringLiteral("underline") : QStringLiteral("none"))
                + QStringLiteral(";\">") + label + QStringLiteral("</a>");
        }
    } else if (type == QStringLiteral("image")) {
        html = renderImage(node, ctx);
    } else if (type == QStringLiteral("html_inline")) {
        hookKey = QStringLiteral("htmlInline");
        if (ctx.htmlPolicy == 1)
            html = MarkdownSupport::sanitizeHtml(node.content, ctx.baseUrl,
                                                 ctx.allowRemoteImages);
        else if (ctx.htmlPolicy == 2)
            html = node.content;
        else
            html = MarkdownSupport::escapeHtml(node.content);
    } else if (type == QStringLiteral("html_block")) {
        hookKey = QStringLiteral("htmlBlock");
        if (ctx.htmlPolicy == 1)
            html = MarkdownSupport::sanitizeHtml(node.content, ctx.baseUrl,
                                                 ctx.allowRemoteImages);
        else if (ctx.htmlPolicy == 2)
            html = node.content;
        else
            html = MarkdownSupport::escapeHtml(node.content);
    } else if (type == QStringLiteral("footnote_reference")) {
        hookKey = QStringLiteral("footnoteReference");
        html = renderFootnoteReference(node, ctx);
    } else if (type == QStringLiteral("math_inline") || type == QStringLiteral("math_block")) {
        hookKey = type == QStringLiteral("math_inline")
            ? QStringLiteral("mathInline") : QStringLiteral("mathBlock");
        html = renderMath(node, ctx);
    } else if (type == QStringLiteral("unknown")) {
        html = MarkdownSupport::escapeHtml(node.content.isEmpty() ? node.plainText
                                                                  : node.content);
    } else if (node.childModel && node.childModel->count() > 0) {
        html = renderChildren(node, ctx, depth + 1);
    } else {
        html = MarkdownSupport::escapeHtml(node.content);
    }

    html = applyHook(node, hookKey, html, ctx);
    notifyInlineCallback(node);
    return html;
}

QString MarkdownInlineRenderer::renderImage(const MarkNodeRow &node, RenderContext &ctx)
{
    const QString rawUrl = node.url.trimmed();
    const QString alt = node.plainText;
    const QString fallback = MarkdownSupport::escapeHtml(alt.isEmpty() ? rawUrl : alt);
    if (rawUrl.isEmpty() || !MarkdownSupport::isSafeImageUrl(rawUrl))
        return fallback;

    const QUrl resolved = MarkdownSupport::resolveResourceUrl(rawUrl, ctx.baseUrl);
    if (resolved.isEmpty())
        return fallback;
    const QString scheme = resolved.scheme().toLower();
    if (!ctx.allowRemoteImages
        && (scheme == QStringLiteral("http") || scheme == QStringLiteral("https"))) {
        return fallback;
    }

    const QString key = resourceKey(QStringLiteral("markdown-image://image/"),
                                    resolved.toString());
    const QImage image = loadImageResource(resolved);
    if (image.isNull())
        return fallback;

    ctx.resources.insert(key, image);
    qreal width = image.width();
    qreal height = image.height();
    const qreal maxWidth = ctx.styleNumber("imageMaxWidth", -1);
    const qreal maxHeight = ctx.styleNumber("imageMaxHeight", -1);
    const qreal limitWidth = maxWidth > 0 ? maxWidth
                                          : (ctx.availableWidth > 0 ? ctx.availableWidth : 600);
    if (width > limitWidth && width > 0) {
        const qreal scale = limitWidth / width;
        width *= scale;
        height *= scale;
    }
    const qreal limitHeight = maxHeight > 0 ? maxHeight : 4096;
    if (height > limitHeight && height > 0) {
        const qreal scale = limitHeight / height;
        width *= scale;
        height *= scale;
    }
    if (width < 1)
        width = 1;
    if (height < 1)
        height = 1;

    const QString href = QStringLiteral("markdown-image-click://")
        + QString::fromLatin1(QUrl::toPercentEncoding(rawUrl));
    return QStringLiteral("<a href=\"") + MarkdownSupport::escapeAttr(href)
        + QStringLiteral("\" style=\"text-decoration:none;\"><img src=\"")
        + MarkdownSupport::escapeAttr(key) + QStringLiteral("\" width=\"")
        + QString::number(qRound(width)) + QStringLiteral("\" height=\"")
        + QString::number(qRound(height)) + QStringLiteral("\" alt=\"")
        + MarkdownSupport::escapeAttr(alt) + QStringLiteral("\" /></a>");
}

QString MarkdownInlineRenderer::renderMath(const MarkNodeRow &node, RenderContext &ctx)
{
    const QString formula = node.content.trimmed();
    if (formula.isEmpty())
        return MarkdownSupport::escapeHtml(node.plainText);

    const int fontSize = qMax(8, effectiveFontSize(ctx).toInt());
    const QString colorName = ctx.textColor();
    const QColor color = QColor(colorName).isValid() ? QColor(colorName)
                                                     : QColor(QStringLiteral("#1a1a2e"));
    const QString cacheKey = formula + QLatin1Char('|') + QString::number(fontSize)
        + QLatin1Char('|') + color.name(QColor::HexArgb)
        + QLatin1String("|inline");
    const QString key = resourceKey(QStringLiteral("markdown-math://formula/"), cacheKey);

    auto &cache = resourceImageCache();
    QImage image;
    if (QImage *cached = cache.object(key))
        image = *cached;
    else {
        QString error;
        image = MathRenderer::renderFormula(formula, fontSize, color, 2, 1.0, nullptr,
                                            &error, false);
        if (!image.isNull())
            insertCachedResource(key, image);
    }
    if (image.isNull())
        return MarkdownSupport::escapeHtml(formula);

    ctx.resources.insert(key, image);
    return QStringLiteral("<img src=\"") + MarkdownSupport::escapeAttr(key)
        + QStringLiteral("\" width=\"") + QString::number(qMax(1, image.width()))
        + QStringLiteral("\" height=\"") + QString::number(qMax(1, image.height()))
        + QStringLiteral("\" alt=\"") + MarkdownSupport::escapeAttr(formula)
        + QStringLiteral("\" style=\"vertical-align:middle;\" />");
}

QString MarkdownInlineRenderer::renderFootnoteReference(const MarkNodeRow &node,
                                                        RenderContext &ctx)
{
    int index = node.footnoteIndex;
    if (index <= 0) {
        bool ok = false;
        const int parsed = node.content.toInt(&ok);
        if (ok && parsed > 0)
            index = parsed;
    }
    if (index <= 0) {
        return QStringLiteral("<sup>[") + MarkdownSupport::escapeHtml(node.content)
            + QStringLiteral("]</sup>");
    }
    const QString color = ctx.styleValue("linkColor", QStringLiteral("#2563eb"));
    return QStringLiteral("<sup><a href=\"footnote://") + QString::number(index)
        + QStringLiteral("\" style=\"color:") + MarkdownSupport::escapeAttr(color)
        + QStringLiteral("; text-decoration:none;\">") + QString::number(index)
        + QStringLiteral("</a></sup>");
}

QString MarkdownInlineRenderer::applyHook(const MarkNodeRow &node, const QString &typeKey,
                                          const QString &defaultHtml, RenderContext &ctx)
{
    QJSValue hook;
    if (ctx.hasHookValue && (ctx.hooks.isObject() || ctx.hooks.isCallable())) {
        hook = ctx.hooks.property(typeKey);
        if (!hook.isCallable() && typeKey != node.type)
            hook = ctx.hooks.property(node.type);
    }
    if (!hook.isCallable() && ctx.hasHooksMap) {
        const QVariant value = ctx.hooksMap.value(typeKey);
        if (value.canConvert<QJSValue>())
            hook = value.value<QJSValue>();
        if (!hook.isCallable() && typeKey != node.type) {
            const QVariant raw = ctx.hooksMap.value(node.type);
            if (raw.canConvert<QJSValue>())
                hook = raw.value<QJSValue>();
        }
    }
    if (!hook.isCallable())
        return defaultHtml;

    QJSEngine *engine = _renderMark ? qjsEngine(_renderMark) : nullptr;
    if (!engine)
        return defaultHtml;
    QJSValueList args;
    args << engine->toScriptValue(node)
         << QJSValue(defaultHtml);
    const QJSValue result = hook.call(args);
    if (result.isError()) {
        qWarning() << "RenderMark inlineHooks error:" << result.toString();
        return defaultHtml;
    }
    return result.isString() ? result.toString() : defaultHtml;
}

void MarkdownInlineRenderer::notifyInlineCallback(const MarkNodeRow &node)
{
    if (!_renderMark)
        return;
    const QString callbackName = callbackNameForType(node.type);
    if (callbackName.isEmpty())
        return;
    const QVariant callbackVar = _renderMark->property(callbackName.toLatin1().constData());
    if (!callbackVar.isValid() || !callbackVar.canConvert<QJSValue>())
        return;
    const QJSValue callback = callbackVar.value<QJSValue>();
    if (!callback.isCallable())
        return;
    QJSEngine *engine = qjsEngine(_renderMark);
    if (!engine)
        return;
    QJSValueList args;
    args << engine->toScriptValue(node);
    const QJSValue result = callback.call(args);
    if (result.isError())
        qWarning() << "RenderMark" << callbackName << "error:" << result.toString();
}

void MarkdownInlineRenderer::renderNow()
{
    RenderContext ctx;
    ctx.self = this;
    ctx.renderMark = _renderMark;
    ctx.style = _styleConfig;
    ctx.availableWidth = _availableWidth;
    ctx.headingLevel = _headingLevel;
    ctx.isTableCell = _isTableCell;
    ctx.isHeaderCell = _isHeaderCell;

    if (_renderMark) {
        const QVariant baseVar = _renderMark->property("baseUrl");
        if (baseVar.canConvert<QUrl>())
            ctx.baseUrl = baseVar.toUrl();
        else
            ctx.baseUrl = QUrl(baseVar.toString());
        ctx.htmlPolicy = _renderMark->property("htmlPolicy").toInt();
        ctx.preserveSoftBreaks = _renderMark->property("preserveSoftBreaks").toBool();
        ctx.hardBreaks = _renderMark->property("hardBreaks").toBool();
        const QVariant allowRemoteVar = _renderMark->property("allowRemoteImages");
        ctx.allowRemoteImages = !allowRemoteVar.isValid() || allowRemoteVar.toBool();

        const QVariant hooksVar = _renderMark->property("inlineHooks");
        if (hooksVar.isValid()) {
            if (hooksVar.canConvert<QJSValue>()) {
                ctx.hooks = hooksVar.value<QJSValue>();
                ctx.hasHookValue = true;
            } else if (hooksVar.canConvert<QVariantMap>()) {
                ctx.hooksMap = hooksVar.toMap();
                ctx.hasHooksMap = !ctx.hooksMap.isEmpty();
            }
        }
    }

    QString newHtml;
    if (!_node.type.isEmpty()) {
        if (_node.childModel)
            newHtml = renderChildren(_node, ctx);
        else
            newHtml = renderNode(_node, ctx);
    }

    if (QTextDocument *doc = _textDocument ? _textDocument->textDocument() : nullptr) {
        for (auto it = ctx.resources.cbegin(); it != ctx.resources.cend(); ++it) {
            if (!it.value().isNull())
                doc->addResource(QTextDocument::ImageResource, QUrl(it.key()), it.value());
        }
    }

    if (newHtml != _html) {
        _html = newHtml;
        emit htmlChanged();
    } else if (!_node.type.isEmpty() && _textDocument) {
        if (QTextDocument *doc = _textDocument->textDocument())
            doc->markContentsDirty(0, doc->characterCount());
    }
}
