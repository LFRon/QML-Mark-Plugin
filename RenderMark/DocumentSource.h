#pragma once

#include "rendermark_export.h"

#include <QObject>
#include <QString>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

/// 文档来源值对象：url 表达身份与读取位置，baseUrl 只用于相对资源解析。
/// content: 没有天然目录语义时 baseUrl 为空。
struct RENDERMARK_EXPORT DocumentSource
{
    Q_GADGET
    QML_VALUE_TYPE(documentSource)
    QML_STRUCTURED_VALUE

    Q_PROPERTY(QUrl url MEMBER url)
    Q_PROPERTY(QUrl baseUrl MEMBER baseUrl)

public:
    static DocumentSource fromUrl(const QUrl &url);
    static DocumentSource fromUserInput(const QString &input);

    QUrl url;
    QUrl baseUrl;
};

Q_DECLARE_METATYPE(DocumentSource)
