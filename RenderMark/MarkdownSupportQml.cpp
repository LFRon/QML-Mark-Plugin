#include "MarkdownSupportQml.h"

#include "MarkdownSupport.h"

MarkdownResourceResolver::MarkdownResourceResolver(QObject *parent)
    : QObject(parent)
{
}

QString MarkdownResourceResolver::resolveResourceUrl(const QString &url,
                                                     const QUrl &baseUrl) const
{
    return MarkdownSupport::resolveResourceUrl(url, baseUrl).toString();
}

QString MarkdownResourceResolver::sanitizeHtml(const QString &html,
                                               const QUrl &baseUrl,
                                               bool allowRemoteImages) const
{
    return MarkdownSupport::sanitizeHtml(html, baseUrl, allowRemoteImages);
}
