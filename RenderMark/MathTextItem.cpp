#include "MathTextItem.h"

#include "MathRenderer.h"

#include <QPainter>
#include <QQuickWindow>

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

    QSizeF logicalSize;
    QString error;
    _image = MathRenderer::renderFormula(_latex, _fontSize, _color, _padding, dpr,
                                         &logicalSize, &error);
    _error = error;

    if (_image.isNull())
        setImplicitSize(0, 0);
    else
        setImplicitSize(logicalSize.width(), logicalSize.height());

    update();
    emit errorChanged();
}

void MathTextItem::rebuildFallback()
{
    rebuild();
}
