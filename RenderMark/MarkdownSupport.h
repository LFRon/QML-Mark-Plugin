#pragma once

#include <QString>
#include <QUrl>

/**
 * @brief Cross-platform helpers shared by the parser and renderers.
 *
 * Everything here is deliberately free of platform-specific APIs so the same
 * code path works on Linux, macOS, Windows, Android and iOS.
 */
namespace MarkdownSupport {

/** @brief Escape text for use in an HTML text node. */
QString escapeHtml(const QString &text);

/** @brief Escape text for use in a double-quoted HTML attribute. */
QString escapeAttr(const QString &text);

/** @brief True when a link may be handed to the desktop opener. */
bool isSafeLinkUrl(const QString &url);

/** @brief True when an image URL uses a safe, supported scheme. */
bool isSafeImageUrl(const QString &url);

/**
 * @brief Resolve a possibly relative resource URL against baseUrl.
 *
 * Handles Windows drive paths, file://, qrc:/, data:image/ and http(s) URLs.
 * Relative URLs without baseUrl resolve against the current working directory
 * via QUrl::fromLocalFile() rather than producing a platform-specific path.
 */
QUrl resolveResourceUrl(const QString &rawUrl, const QUrl &baseUrl);

/**
 * @brief Sanitize raw HTML to the subset understood by Qt rich text.
 *
 * Removes scripts/styles and event handlers, validates links/images and keeps
 * a conservative whitelist of formatting/table tags.
 */
QString sanitizeHtml(const QString &html, const QUrl &baseUrl = QUrl());

} // namespace MarkdownSupport
