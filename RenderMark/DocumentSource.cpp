#include "DocumentSource.h"

DocumentSource DocumentSource::fromUrl(const QUrl &url)
{
    DocumentSource source;
    source.url = url;
    if (url.scheme().compare(QStringLiteral("file"), Qt::CaseInsensitive) == 0)
        source.baseUrl = url.resolved(QUrl(QStringLiteral(".")));
    return source;
}

DocumentSource DocumentSource::fromUserInput(const QString &input)
{
    const QUrl inputUrl(input);
    const QString scheme = inputUrl.scheme();
    if (scheme.compare(QStringLiteral("file"), Qt::CaseInsensitive) == 0
        || scheme.compare(QStringLiteral("content"), Qt::CaseInsensitive) == 0) {
        return fromUrl(inputUrl);
    }
    return fromUrl(QUrl::fromLocalFile(input));
}
