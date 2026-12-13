#include "MathTextItem.h"

#include <QFont>
#include <QFontMetricsF>
#include <QPainter>
#include <QQuickWindow>
#include <QtMath>

#ifdef RENDERMARK_ENABLE_MATH_TEXT
#include "jkqtmathtext/jkqtmathtext.h"
#endif

namespace {

// Untrusted Markdown can contain formulas with thousands of glyphs or huge
// spacing commands. Bound both the parser input and the raster allocation so a
// single message cannot exhaust memory.
constexpr int kMaxFormulaChars = 8192;
constexpr int kMaxFormulaDepth = 64;
constexpr int kMaxFormulaCommands = 1024;
constexpr int kMaxRenderedDimension = 4096;
constexpr qint64 kMaxRenderedPixels = 8 * 1024 * 1024;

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
        *reason = QStringLiteral("Formula nesting exceeds the safe limit");
        return true;
    }
    if (commands > kMaxFormulaCommands) {
        *reason = QStringLiteral("Formula has too many commands to render safely");
        return true;
    }
    return false;
}

} // namespace

MathTextItem::MathTextItem(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
    setFlag(ItemHasContents, true);
}

QString MathTextItem::latex() const
{
    return _latex;
}

void MathTextItem::setLatex(const QString &latex)
{
    if (_latex == latex)
        return;
    _latex = latex;
    emit latexChanged();
    rebuild();
}

int MathTextItem::fontSize() const
{
    return _fontSize;
}

void MathTextItem::setFontSize(int fontSize)
{
    const int clamped = qBound(6, fontSize, 160);
    if (_fontSize == clamped)
        return;
    _fontSize = clamped;
    emit fontSizeChanged();
    rebuild();
}

QColor MathTextItem::color() const
{
    return _color;
}

void MathTextItem::setColor(const QColor &color)
{
    if (_color == color)
        return;
    _color = color;
    emit colorChanged();
    rebuild();
}

int MathTextItem::padding() const
{
    return _padding;
}

void MathTextItem::setPadding(int padding)
{
    const int clamped = qBound(0, padding, 64);
    if (_padding == clamped)
        return;
    _padding = clamped;
    emit paddingChanged();
    rebuild();
}

QString MathTextItem::error() const
{
    return _error;
}

void MathTextItem::paint(QPainter *painter)
{
    if (_image.isNull())
        rebuild();

    if (_image.isNull())
        return;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setRenderHint(QPainter::TextAntialiasing, true);
    painter->drawImage(QRectF(0, 0, width(), height()), _image);
    painter->restore();
}

void MathTextItem::itemChange(ItemChange change, const ItemChangeData &data)
{
    QQuickPaintedItem::itemChange(change, data);
    if (change == ItemSceneChange) {
        const qreal dpr = window() ? window()->devicePixelRatio() : 1.0;
        if (!qFuzzyCompare(dpr, _lastDpr))
            rebuild();
    }
}

void MathTextItem::rebuild()
{
    const qreal dpr = window() ? window()->devicePixelRatio() : 1.0;
    _lastDpr = dpr;
    _error.clear();
    _image = QImage();

    const QString formula = _latex.trimmed();
    if (formula.isEmpty()) {
        setImplicitSize(0, 0);
        update();
        emit errorChanged();
        return;
    }

    if (formula.size() > kMaxFormulaChars) {
        _error = QStringLiteral("Formula exceeds the %1 character limit")
                      .arg(kMaxFormulaChars);
        rebuildFallback();
        emit errorChanged();
        return;
    }
    if (formulaTooComplex(formula, &_error)) {
        rebuildFallback();
        emit errorChanged();
        return;
    }

#ifdef RENDERMARK_ENABLE_MATH_TEXT
    {
        JKQTMathText math;
        math.setFontSize(_fontSize);
        math.setFontColor(_color);

        if (math.parse(formula)) {
            QImage probe(1, 1, QImage::Format_ARGB32_Premultiplied);
            QPainter probePainter(&probe);
            const QSizeF formulaSize = math.getSize(probePainter);
            probePainter.end();

            const qreal widthPx = (formulaSize.width() + _padding * 2) * dpr;
            const qreal heightPx = (formulaSize.height() + _padding * 2) * dpr;
            if (!qIsFinite(widthPx) || !qIsFinite(heightPx) || widthPx <= 0
                || heightPx <= 0 || widthPx > kMaxRenderedDimension
                || heightPx > kMaxRenderedDimension
                || widthPx * heightPx > kMaxRenderedPixels) {
                _error = QStringLiteral("Formula is too large to render safely");
                rebuildFallback();
                emit errorChanged();
                return;
            }

            _image = math.drawIntoImage(false, QColor(Qt::transparent),
                                         _padding, dpr, 96);
            if (!_image.isNull()) {
                setImplicitSize(_image.width() / dpr, _image.height() / dpr);
                update();
                emit errorChanged();
                return;
            }
            _error = QStringLiteral("JKQTMathText returned an empty image");
        } else {
            _error = math.getErrorList().join(QStringLiteral("; "));
            if (_error.isEmpty())
                _error = QStringLiteral("JKQTMathText parse failed");
        }
    }
#endif

    rebuildFallback();
    emit errorChanged();
}

void MathTextItem::rebuildFallback()
{
    QFont font;
    font.setPixelSize(_fontSize);
    font.setStyleHint(QFont::Serif);

    const QFontMetricsF metrics(font);
    const int padding = _padding;
    const qreal availableWidth = qMax(1, kMaxRenderedDimension - padding * 2);

    QString displayText = _latex;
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
    painter.setPen(_color);
    painter.drawText(QPointF(padding, padding + metrics.ascent()), displayText);
    painter.end();

    _image = image;
    setImplicitSize(image.width(), image.height());
    update();
}
