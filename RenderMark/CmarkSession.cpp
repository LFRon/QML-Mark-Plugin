#include "CmarkSession.h"

#include <QByteArray>

#include <cmark-gfm-core-extensions.h>
#include <cmark-gfm.h>

namespace RenderMark::detail {
namespace {

void attachSyntaxExtension(cmark_parser *parser, const char *name)
{
    cmark_syntax_extension *extension = cmark_find_syntax_extension(name);
    if (extension)
        cmark_parser_attach_syntax_extension(parser, extension);
}

void setupParser(cmark_parser *parser)
{
    attachSyntaxExtension(parser, "table");
    attachSyntaxExtension(parser, "strikethrough");
    attachSyntaxExtension(parser, "autolink");
    attachSyntaxExtension(parser, "tagfilter");
    attachSyntaxExtension(parser, "tasklist");
}

} // namespace

void CmarkSession::ParserDeleter::operator()(cmark_parser *parser) const
{
    cmark_parser_free(parser);
}

void CmarkSession::NodeDeleter::operator()(cmark_node *node) const
{
    cmark_node_free(node);
}

CmarkSession::CmarkSession(int options)
    : _parser(cmark_parser_new(options))
    , _options(options)
{
    cmark_gfm_core_extensions_ensure_registered();
    if (_parser)
        setupParser(_parser.get());
}

CmarkSession::~CmarkSession() = default;

bool CmarkSession::parse(const QString &markdown)
{
    if (!_parser || _document)
        return false;

    const QByteArray utf8 = markdown.toUtf8();
    cmark_parser_feed(_parser.get(), utf8.constData(), utf8.size());
    _document.reset(cmark_parser_finish(_parser.get()));
    return _document != nullptr;
}

cmark_node *CmarkSession::document() const
{
    return _document.get();
}

QString CmarkSession::renderHtml() const
{
    if (!_parser || !_document)
        return QString();

    cmark_llist *extensions = cmark_parser_get_syntax_extensions(_parser.get());
    char *html = cmark_render_html(_document.get(), _options, extensions);
    if (!html)
        return QString();

    const QString result = QString::fromUtf8(html);
    cmark_get_default_mem_allocator()->free(html);
    return result;
}

} // namespace RenderMark::detail
