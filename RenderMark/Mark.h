#pragma once

#include "rendermark_export.h"

#include "DocumentSource.h"
#include "MarkTree.h"

#include <QObject>
#include <QQmlEngine>
#include <QString>

/**
 * @brief Markdown 解析器主类
 *
 * 封装 cmark-gfm 库，提供：
 *  1. toHtml() —— 直接输出 HTML 字符串
 *  2. documentSource() —— 构造跨平台文档来源
 *  3. parse() / parseDocument() / parseFile() —— 输出 AST 树（MarkTree），供 QML 遍历渲染
 *
 * 继承 QObject 并注册为 QML 元素，可直接在 QML 中实例化使用。
 */
class RENDERMARK_EXPORT Mark : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool footnotes READ footnotes WRITE setFootnotes NOTIFY footnotesChanged)
    Q_PROPERTY(bool smartPunctuation READ smartPunctuation WRITE setSmartPunctuation NOTIFY smartPunctuationChanged)
    Q_PROPERTY(bool hardBreaks READ hardBreaks WRITE setHardBreaks NOTIFY hardBreaksChanged)
    Q_PROPERTY(bool validateUtf8 READ validateUtf8 WRITE setValidateUtf8 NOTIFY validateUtf8Changed)
public:
    explicit Mark(QObject *parent = nullptr);
    ~Mark() override;

    /**
     * @brief 将 Markdown 文本一次性转换为 HTML
     * @param markdown 输入的 Markdown 文本
     * @return 渲染后的 HTML 字符串
     */
    Q_INVOKABLE QString toHtml(const QString &markdown) const;

    /**
     * @brief 将 Markdown 文本一次性解析为 AST
     * @param markdown 输入的 Markdown 文本
     * @return AST 树（根节点 type 为 "document"）
     */
    Q_INVOKABLE MarkTree *parse(const QString &markdown) const;

    /**
     * @brief 构造跨平台文档来源
     * @param url file:、content: URI 或普通本地路径
     * @return 包含文档身份与可选相对资源基准的值对象
     */
    Q_INVOKABLE DocumentSource documentSource(const QUrl &url) const;

    /**
     * @brief 读取统一文档来源并解析为 AST
     * @param source 由 file:、content: URI 或普通本地路径构造的文档来源
     * @return AST 树；若读取失败则返回空树
     */
    Q_INVOKABLE MarkTree *parseDocument(const DocumentSource &source) const;

    /**
     * @brief 从本地文件读取 Markdown 并解析为 AST
     * @param filePath 本地路径或 file: URL（盘符、UNC、百分号编码按平台解析）
     * @return AST 树；若文件打开失败则返回空树
     */
    Q_INVOKABLE MarkTree *parseFile(const QString &filePath) const;

    /**
     * @brief 设置 cmark 渲染选项
     * @param options 选项位掩码
     */
    void setOptions(int options);

    /**
     * @brief 获取当前渲染选项
     * @return 当前选项位掩码
     */
    int options() const;

    bool footnotes() const;
    void setFootnotes(bool enabled);

    bool smartPunctuation() const;
    void setSmartPunctuation(bool enabled);

    bool hardBreaks() const;
    void setHardBreaks(bool enabled);

    bool validateUtf8() const;
    void setValidateUtf8(bool enabled);

signals:
    void footnotesChanged();
    void smartPunctuationChanged();
    void hardBreaksChanged();
    void validateUtf8Changed();

private:
    int effectiveOptions() const;

    int _options = 0;
    bool _footnotes = true;
    bool _smartPunctuation = false;
    bool _hardBreaks = false;
    bool _validateUtf8 = false;
};
