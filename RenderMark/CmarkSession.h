#pragma once

#include <QString>

#include <memory>

struct cmark_node;
struct cmark_parser;

namespace RenderMark::detail {

/// 职责：只负责一次 cmark 解析会话的资源与生命周期。
/// 不负责：Markdown 预处理、AST 模型转换。
/// 生命周期：由调用方按次创建；同步对象，析构即释放全部 cmark 资源。
class CmarkSession final
{
public:
    explicit CmarkSession(int options);
    ~CmarkSession();

    CmarkSession(const CmarkSession &) = delete;
    CmarkSession &operator=(const CmarkSession &) = delete;

    /// @note 每个会话只解析一份文档；parser 创建或解析失败时返回 false。
    bool parse(const QString &markdown);

    /// @return 会话持有的文档节点，调用方不得释放；解析失败时返回 nullptr。
    cmark_node *document() const;

    /// @return 当前文档的 HTML；尚未成功解析或渲染失败时返回空字符串。
    QString renderHtml() const;

private:
    struct ParserDeleter
    {
        void operator()(cmark_parser *parser) const;
    };

    struct NodeDeleter
    {
        void operator()(cmark_node *node) const;
    };

    std::unique_ptr<cmark_parser, ParserDeleter> _parser;
    std::unique_ptr<cmark_node, NodeDeleter> _document;
    int _options = 0;
};

} // namespace RenderMark::detail
