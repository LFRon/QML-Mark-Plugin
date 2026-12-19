#pragma once

#include "rendermark_export.h"

#include <QColor>
#include <QHash>
#include <QImage>
#include <QSizeF>
#include <QString>

/**
 * @brief Shared formula rasterizer used by both block and inline math nodes.
 *
 * Keeping validation and rendering in one place guarantees that untrusted
 * formulas are bounded identically in block and inline contexts. When
 * JKQTMathText is not available at build time the helper renders the formula
 * source as plain text so the renderer stays usable in minimal builds.
 */
namespace MathRenderer {

constexpr int kMaxFormulaChars = 8192;
constexpr int kMaxFormulaDepth = 64;
constexpr int kMaxFormulaCommands = 1024;
constexpr int kMaxRenderedDimension = 4096;
constexpr qint64 kMaxRenderedPixels = 8 * 1024 * 1024;

/**
 * @brief Render a LaTeX formula to an ARGB image.
 * @param latex Formula source (without surrounding delimiters).
 * @param fontSize Logical font size in pixels.
 * @param color Foreground colour.
 * @param padding Padding in logical pixels.
 * @param dpr Device pixel ratio for rasterization.
 * @param logicalSize Optional output for the logical image size.
 * @param error Optional output for a parse/limit error message.
 * @return The rendered image, or a null image for an empty formula.
 */
struct MacroDefinition
{
    QString body;
    int argumentCount = 0;
};

/**
 * @brief Extract \newcommand / \DeclareMathOperator definitions and expand macros.
 *
 * Definitions are removed from the returned formula and stored in  macros so
 * later formulas in the same Markdown document can reuse them.
 */
RENDERMARK_EXPORT QString expandDocumentMacros(const QString &latex,
                                               QHash<QString, MacroDefinition> &macros);

/**
 * @brief Normalize common TeX/MathJax constructs to the JKQTMathText subset.
 */
RENDERMARK_EXPORT QString normalizeLatex(const QString &latex);

RENDERMARK_EXPORT QImage renderFormula(const QString &latex, int fontSize, const QColor &color,
                                       int padding, qreal dpr, QSizeF *logicalSize = nullptr,
                                       QString *error = nullptr);

} // namespace MathRenderer
