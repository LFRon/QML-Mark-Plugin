#pragma once

#include <QHash>
#include <QString>

class MarkNodeModel;

namespace RenderMark::detail::MarkMath {

struct MathToken
{
    QString formula;
    QString original;
    bool display = false;
};

/// 将块级/行内数学公式替换为占位符，并记录本次解析所需的恢复映射。
QString protect(const QString &markdown, QHash<QString, MathToken> &replacements);

/// 递归恢复模型中的公式占位符；行内公式会拆分为 math_inline 行，
/// 独立成段的显示公式保留 $$...$$ 文本供段落检测。model 的所有权仍属于调用方。
void restoreModel(MarkNodeModel *model, const QHash<QString, MathToken> &replacements);

} // namespace RenderMark::detail::MarkMath
