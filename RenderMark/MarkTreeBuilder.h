#pragma once

struct cmark_node;
class MarkTree;

namespace RenderMark::detail::MarkTreeBuilder {

/// 将 cmark 文档转换为原始模型；document 与 tree 的所有权均属于调用方。
void build(cmark_node *document, MarkTree &tree);

/// 计算模型的派生字段；必须在数学占位符恢复完成后调用。
void finalize(MarkTree &tree);

} // namespace RenderMark::detail::MarkTreeBuilder
