#pragma once

#include <QHash>
#include <QString>

class MarkNodeModel;

namespace RenderMark::detail::MarkMath {

/// 将数学公式替换为占位符，并记录本次解析所需的恢复映射。
QString protect(const QString &markdown, QHash<QString, QString> &replacements);

/// 递归恢复模型中的公式占位符；model 的所有权仍属于调用方。
void restoreModel(MarkNodeModel *model, const QHash<QString, QString> &replacements);

} // namespace RenderMark::detail::MarkMath
