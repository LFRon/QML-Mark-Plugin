#pragma once

#include "rendermark_export.h"

#include <QAbstractListModel>
#include <QHash>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>

class MarkNodeModel;

/**
 * @brief 树中一行的节点数据
 *
 * 每行对应一个 Markdown 节点，子节点由 childModel 持有，形成分层模型。
 * bold/italic/headingLevel 等继承态字段在构建期算好，QML 侧无需回溯父链。
 */
struct RENDERMARK_EXPORT MarkNodeRow
{
    QString type;              /**< cmark 类型字符串，如 "paragraph"、"text" */
    QString content;           /**< text/code/code_block 的字面量 */
    QString plainText;         /**< 整棵子树拼接出的纯文本 */
    QString language;          /**< 代码块语言标识 */
    QString url;               /**< 链接/图片地址 */
    QString title;             /**< 链接/图片标题 */
    int level = 0;             /**< 标题级别 h1~h6 */
    bool ordered = false;      /**< 列表是否为有序列表 */
    int start = 0;             /**< 有序列表起始序号 */
    bool tasklistChecked = false; /**< 任务项勾选状态 */
    int columns = 0;           /**< 表格列数 */
    QVariantList alignments;   /**< 表格每列对齐：0=左 1=中 2=右 */
    bool isHeader = false;     /**< 表格行/单元格是否属于表头 */
    int alignment = 0;         /**< 表格单元格所在列的对齐方式 */
    bool bold = false;         /**< 是否处于 strong 祖先之下 */
    bool italic = false;       /**< 是否处于 emph 祖先之下 */
    bool strikeout = false;    /**< 是否处于 strikethrough 祖先之下 */
    bool underline = false;    /**< 是否处于 link 祖先之下 */
    int headingLevel = 0;      /**< 最近的 heading 祖先级别，0 表示无 */
    QString colorKind;         /**< 最近的 link/strong/emph/code/strikethrough 祖先 */
    bool inList = false;       /**< 是否处于 list 祖先之下 */
    bool listOrdered = false;  /**< 最近的 list 祖先是否有序 */
    int listStart = 0;         /**< 最近的 list 祖先起始序号 */
    int indexInParent = 0;     /**< 在父模型中的行号 */
    int blockQuoteDepth = 0;   /**< 外层 block_quote 层数 */
    QString soleMathFormula;   /**< 段落的唯一公式内容，空串表示不是数学段 */
    QString soleImageUrl;      /**< 段落唯一图片的地址，空串表示不是图片段 */
    MarkNodeModel *childModel = nullptr; /**< 子节点模型，叶子为 nullptr */
};

/**
 * @brief 一层节点的列表模型
 *
 * 解析器为每个容器节点创建一个模型，行数据以 role 暴露给 QML；
 * 子节点通过 ChildModelRole 继续下潜。模型生命周期跟随父模型。
 */
class RENDERMARK_EXPORT MarkNodeModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    /** @brief 暴露给 QML 的行数据 role */
    enum Role : int {
        TypeRole = Qt::UserRole + 1,
        ContentRole,
        PlainTextRole,
        LanguageRole,
        UrlRole,
        TitleRole,
        LevelRole,
        OrderedRole,
        StartRole,
        IsTasklistRole,
        TasklistCheckedRole,
        ColumnsRole,
        AlignmentsRole,
        IsHeaderRole,
        AlignmentRole,
        BoldRole,
        ItalicRole,
        StrikeoutRole,
        UnderlineRole,
        HeadingLevelRole,
        ColorKindRole,
        InListRole,
        ListOrderedRole,
        ListStartRole,
        IndexInParentRole,
        BlockQuoteDepthRole,
        SoleMathFormulaRole,
        SoleImageUrlRole,
        ChildModelRole,
        NodeRole
    };
    Q_ENUM(Role)

    explicit MarkNodeModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    /** @return 行数，供 QML 侧 JS 遍历 */
    int count() const;

    /**
     * @brief 以 role 名称为键返回一行数据
     * @param row 行号，越界返回空 map
     */
    Q_INVOKABLE QVariantMap at(int row) const;

    /** @brief 追加一行；childModel 的 parent 会转为本模型 */
    void appendRow(const MarkNodeRow &row);

    /** @return 行数据指针，越界返回 nullptr */
    MarkNodeRow *rowAt(int row);
    const MarkNodeRow *rowAt(int row) const;

    void setContent(int row, const QString &content);
    void setUrl(int row, const QString &url);
    void setTitle(int row, const QString &title);
    void setPlainText(int row, const QString &plainText);
    void setSoleMathFormula(int row, const QString &formula);
    void setSoleImageUrl(int row, const QString &url);

signals:
    void countChanged();

private:
    QVector<MarkNodeRow> _rows;
};
