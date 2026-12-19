#pragma once

#include "MarkNodeModel.h"
#include "rendermark_export.h"

#include <QHash>
#include <QImage>
#include <QObject>
#include <QQuickTextDocument>
#include <QString>
#include <QStringList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class QNetworkAccessManager;

/**
 * @brief C++ inline renderer for one Markdown inline container.
 *
 * It walks the inline model rows (text, links, images, code, emphasis,
 * footnote references, inline math, HTML) and produces a Qt rich-text HTML
 * fragment. Images and inline formulas are added to the target QTextDocument
 * as ImageResource entries before the HTML is assigned, so QML TextEdit can
 * display local, qrc, data: and remote images without WebEngine.
 *
 * The component is exposed to QML as `MarkdownInlineRenderer`; `MarkInlineText`
 * instantiates it next to its TextEdit.
 */
class RENDERMARK_EXPORT MarkdownInlineRenderer : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(MarkNodeRow node READ node WRITE setNode NOTIFY nodeChanged)
    Q_PROPERTY(QObject *renderMark READ renderMark WRITE setRenderMark NOTIFY renderMarkChanged)
    Q_PROPERTY(QQuickTextDocument *textDocument READ textDocument WRITE setTextDocument NOTIFY textDocumentChanged)
    Q_PROPERTY(int headingLevel READ headingLevel WRITE setHeadingLevel NOTIFY headingLevelChanged)
    Q_PROPERTY(bool isTableCell READ isTableCell WRITE setIsTableCell NOTIFY isTableCellChanged)
    Q_PROPERTY(bool isHeaderCell READ isHeaderCell WRITE setIsHeaderCell NOTIFY isHeaderCellChanged)
    Q_PROPERTY(QVariantMap styleConfig READ styleConfig WRITE setStyleConfig NOTIFY styleConfigChanged)
    Q_PROPERTY(qreal availableWidth READ availableWidth WRITE setAvailableWidth NOTIFY availableWidthChanged)
    Q_PROPERTY(QString html READ html NOTIFY htmlChanged)

public:
    explicit MarkdownInlineRenderer(QObject *parent = nullptr);
    ~MarkdownInlineRenderer() override;

    MarkNodeRow node() const;
    void setNode(const MarkNodeRow &node);

    QObject *renderMark() const;
    void setRenderMark(QObject *mark);

    QQuickTextDocument *textDocument() const;
    void setTextDocument(QQuickTextDocument *document);

    int headingLevel() const;
    void setHeadingLevel(int level);

    bool isTableCell() const;
    void setIsTableCell(bool value);

    bool isHeaderCell() const;
    void setIsHeaderCell(bool value);

    QVariantMap styleConfig() const;
    void setStyleConfig(const QVariantMap &config);

    qreal availableWidth() const;
    void setAvailableWidth(qreal width);

    QString html() const;

    /**
     * @brief Manually trigger a re-render.
     *
     * Normally called automatically when any input property changes or an
     * asynchronous image download finishes.
     */
    Q_INVOKABLE void rerender();

    /**
     * @brief Apply a proportional line height to all blocks in the target document.
     *
     * TextEdit does not expose a QML lineHeight property, so MarkInlineText
     * calls this helper after assigning the rendered HTML.
     */
    Q_INVOKABLE void applyLineHeight(qreal multiplier);

signals:
    void nodeChanged();
    void renderMarkChanged();
    void textDocumentChanged();
    void headingLevelChanged();
    void isTableCellChanged();
    void isHeaderCellChanged();
    void styleConfigChanged();
    void availableWidthChanged();
    void htmlChanged();

private:
    struct RenderContext;

    void scheduleRender();
    void renderNow();
    QString renderNode(const MarkNodeRow &node, RenderContext &ctx, int depth = 0);
    QString renderChildren(const MarkNodeRow &node, RenderContext &ctx, int depth = 0);
    QString renderImage(const MarkNodeRow &node, RenderContext &ctx);
    QString renderMath(const MarkNodeRow &node, RenderContext &ctx);
    QString renderFootnoteReference(const MarkNodeRow &node, RenderContext &ctx);
    QString applyHook(const MarkNodeRow &node, const QString &typeKey,
                      const QString &defaultHtml, RenderContext &ctx);
    void notifyInlineCallback(const MarkNodeRow &node);
    QString effectiveFontSize(RenderContext &ctx) const;
    QString resourceKey(const QString &prefix, const QString &value) const;

    MarkNodeRow _node;
    QObject *_renderMark = nullptr;
    QQuickTextDocument *_textDocument = nullptr;
    int _headingLevel = 0;
    bool _isTableCell = false;
    bool _isHeaderCell = false;
    QVariantMap _styleConfig;
    qreal _availableWidth = 0;
    QString _html;
    bool _renderScheduled = false;
    QNetworkAccessManager *_network = nullptr;
};
