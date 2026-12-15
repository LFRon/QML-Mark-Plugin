#include "Mark.h"
#include "CmarkSession.h"
#include "MarkMath.h"
#include "MarkTree.h"
#include "MarkTreeBuilder.h"

#include <QFile>
#include <QHash>
#include <QTextStream>
#include <QUrl>

#include <cmark-gfm.h>

Mark::Mark(QObject *parent)
    : QObject(parent)
    , _options(CMARK_OPT_DEFAULT)
{
}

Mark::~Mark() = default;

QString Mark::toHtml(const QString &markdown) const
{
    if (markdown.isEmpty())
        return QString();

    RenderMark::detail::CmarkSession session(_options);
    if (!session.parse(markdown))
        return QString();
    return session.renderHtml();
}

DocumentSource Mark::documentSource(const QUrl &url) const
{
    return DocumentSource::fromUserInput(url.toString());
}

MarkTree *Mark::parse(const QString &markdown) const
{
    MarkTree *tree = new MarkTree();
    if (markdown.isEmpty())
        return tree;

    QHash<QString, QString> mathReplacements;
    const QString protectedMarkdown = RenderMark::detail::MarkMath::protect(markdown,
                                                                            mathReplacements);

    RenderMark::detail::CmarkSession session(_options);
    if (!session.parse(protectedMarkdown))
        return tree;

    if (cmark_node *doc = session.document()) {
        RenderMark::detail::MarkTreeBuilder::build(doc, *tree);
        if (!mathReplacements.isEmpty())
            RenderMark::detail::MarkMath::restoreModel(tree, mathReplacements);
        RenderMark::detail::MarkTreeBuilder::finalize(*tree);
    }

    return tree;
}

MarkTree *Mark::parseDocument(const DocumentSource &source) const
{
    QString location = source.url.toString();
    if (source.url.scheme().compare(QStringLiteral("file"), Qt::CaseInsensitive) == 0) {
        const QString localPath = source.url.toLocalFile();
        if (!localPath.isEmpty())
            location = localPath;
    }

    QFile file(location);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Failed to open file:" << location;
        return new MarkTree();
    }

    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    const QString content = in.readAll();
    file.close();

    return parse(content);
}

MarkTree *Mark::parseFile(const QString &filePath) const
{
    return parseDocument(DocumentSource::fromUserInput(filePath));
}

void Mark::setOptions(int options)
{
    _options = options;
}

int Mark::options() const
{
    return _options;
}
