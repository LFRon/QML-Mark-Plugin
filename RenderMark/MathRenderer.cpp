#include "MathRenderer.h"

#include <QFont>
#include <QFontMetricsF>
#include <QPainter>
#include <QSizeF>
#include <QtMath>

#ifdef RENDERMARK_ENABLE_MATH_TEXT
#include "jkqtmathtext/jkqtmathtext.h"
#endif

namespace MathRenderer {

namespace {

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

QImage renderFormula(const QString &latex, int fontSize, const QColor &color,
                     int padding, qreal dpr, QSizeF *logicalSize, QString *error)
{
    if (logicalSize)
        *logicalSize = QSizeF(0, 0);
    if (error)
        error->clear();

    const int safeFontSize = qBound(6, fontSize, 160);
    const int safePadding = qBound(0, padding, 64);
    const qreal safeDpr = qBound(0.5, dpr, 4.0);
    const QString formula = latex.trimmed();
    if (formula.isEmpty())
        return QImage();

    if (formula.size() > kMaxFormulaChars) {
        if (error) {
            *error = QStringLiteral("Formula exceeds the %1 character limit")
                         .arg(kMaxFormulaChars);
        }
        return renderFallback(formula, safeFontSize, color, safePadding, logicalSize);
    }

    QString reason;
    if (formulaTooComplex(formula, &reason)) {
        if (error)
            *error = reason;
        return renderFallback(formula, safeFontSize, color, safePadding, logicalSize);
    }

#ifdef RENDERMARK_ENABLE_MATH_TEXT
    {
        JKQTMathText math;
        math.setFontSize(safeFontSize);
        math.setFontColor(color);

        if (math.parse(formula)) {
            QImage probe(1, 1, QImage::Format_ARGB32_Premultiplied);
            QPainter probePainter(&probe);
            const QSizeF formulaSize = math.getSize(probePainter);
            probePainter.end();

            const qreal widthPx = (formulaSize.width() + safePadding * 2) * safeDpr;
            const qreal heightPx = (formulaSize.height() + safePadding * 2) * safeDpr;
            if (!qIsFinite(widthPx) || !qIsFinite(heightPx) || widthPx <= 0
                || heightPx <= 0 || widthPx > kMaxRenderedDimension
                || heightPx > kMaxRenderedDimension
                || widthPx * heightPx > kMaxRenderedPixels) {
                if (error)
                    *error = QStringLiteral("Formula is too large to render safely");
                return renderFallback(formula, safeFontSize, color, safePadding, logicalSize);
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

    return renderFallback(formula, safeFontSize, color, safePadding, logicalSize);
}

} // namespace MathRenderer
