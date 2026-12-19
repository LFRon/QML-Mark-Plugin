#pragma once

#include "rendermark_export.h"

#include <QObject>
#include <QString>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

/**
 * @brief QML-facing wrappers for MarkdownSupport helpers.
 *
 * MarkRenderHost is a pure QML component, so it owns one instance of this
 * helper to resolve relative resource paths and sanitize raw HTML without
 * duplicating platform path logic in JavaScript.
 */
class RENDERMARK_EXPORT MarkdownResourceResolver : public QObject
{
    Q_OBJECT
    QML_ELEMENT

public:
    explicit MarkdownResourceResolver(QObject *parent = nullptr);

    Q_INVOKABLE QString resolveResourceUrl(const QString &url,
                                           const QUrl &baseUrl = QUrl()) const;
    Q_INVOKABLE QString sanitizeHtml(const QString &html,
                                     const QUrl &baseUrl = QUrl(),
                                     bool allowRemoteImages = true) const;
};
