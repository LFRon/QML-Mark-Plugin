#pragma once

#include "rendermark_export.h"

#include <QAbstractListModel>
#include <QHash>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>
#include <QtQmlIntegration/qqmlintegration.h>

class MarkNodeModel;

/**
 * @brief 树中一行的节点数据
 *
 * 每行对应一个 Markdown 节点，子节点由 childModel 持有，形成分层模型。
 * bold/italic/headingLevel 等继承态字段在构建期算好，QML 侧无需回溯父链。
 *
 * 以 QML 值类型 markNodeRow 暴露：QML 侧拿到的是副本，字段对应模型 role；
 * childModel 指向的子模型由父模型持有，QML 侧不得释放。
 */
struct RENDERMARK_EXPORT MarkNodeRow
{
    Q_GADGET
    QML_VALUE_TYPE(markNodeRow)
    QML_STRUCTURED_VALUE

    Q_PROPERTY(QString type MEMBER type)
    Q_PROPERTY(QString content MEMBER content)
    Q_PROPERTY(QString plainText MEMBER plainText)
    Q_PROPERTY(QString language MEMBER language)
    Q_PROPERTY(QString url MEMBER url)
    Q_PROPERTY(QString title MEMBER title)
    Q_PROPERTY(int level MEMBER level)
    Q_PROPERTY(bool ordered MEMBER ordered)
    Q_PROPERTY(int start MEMBER start)
    Q_PROPERTY(bool isTasklist READ isTasklist)
    Q_PROPERTY(bool tasklistChecked MEMBER tasklistChecked)
    Q_PROPERTY(int columns MEMBER columns)
    Q_PROPERTY(QVariantList alignments MEMBER alignments)
    Q_PROPERTY(bool isHeader MEMBER isHeader)
    Q_PROPERTY(int alignment MEMBER alignment)
    Q_PROPERTY(bool bold MEMBER bold)
    Q_PROPERTY(bool italic MEMBER italic)
    Q_PROPERTY(bool strikeout MEMBER strikeout)
    Q_PROPERTY(bool underline MEMBER underline)
    Q_PROPERTY(int headingLevel MEMBER headingLevel)
    Q_PROPERTY(QString colorKind MEMBER colorKind)
    Q_PROPERTY(bool inList MEMBER inList)
    Q_PROPERTY(bool listOrdered MEMBER listOrdered)
    Q_PROPERTY(int listStart MEMBER listStart)
    Q_PROPERTY(int indexInParent MEMBER indexInParent)
    Q_PROPERTY(int blockQuoteDepth MEMBER blockQuoteDepth)
    Q_PROPERTY(QString soleMathFormula MEMBER soleMathFormula)
    Q_PROPERTY(QString soleImageUrl MEMBER soleImageUrl)
    Q_PROPERTY(QString footnoteLabel MEMBER footnoteLabel)
    Q_PROPERTY(int footnoteIndex MEMBER footnoteIndex)
    Q_PROPERTY(int footnoteRefIndex MEMBER footnoteRefIndex)
    Q_PROPERTY(bool listTight MEMBER listTight)
    Q_PROPERTY(QString listDelimiter MEMBER listDelimiter)
    Q_PROPERTY(bool inTightList MEMBER inTightList)
    Q_PROPERTY(int listDepth MEMBER listDepth)
    Q_PROPERTY(MarkNodeModel *childModel MEMBER childModel)

public:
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
    QString footnoteLabel;     /**< 脚注标签，仅 footnote_definition / footnote_reference 有效 */
    int footnoteIndex = 0;     /**< 按首次引用顺序编号的脚注序号（从 1 开始） */
    int footnoteRefIndex = 0;  /**< 同一脚注的第几次引用（从 1 开始） */
    bool listTight = false;    /**< list 行是否紧凑（无空行分隔） */
    QString listDelimiter = QStringLiteral("."); /**< 有序列表分隔符 "." 或 ")" */
    bool inTightList = false;  /**< 是否继承自紧凑列表 */
    int listDepth = 0;         /**< 嵌套列表深度（最外层列表为 0） */
    MarkNodeModel *childModel = nullptr; /**< 子节点模型，叶子为 nullptr */

    /** @return 该行是否为任务列表项；对应模型 role isTasklist */
    bool isTasklist() const { return type == QStringLiteral("tasklist"); }
};

Q_DECLARE_METATYPE(MarkNodeRow)

/**
 * @brief 一层节点的列表模型
 *
 * 解析器为每个容器节点创建一个模型，行数据以 role 暴露给 QML；
 * 子节点通过 ChildModelRole 继续下潜。模型生命周期跟随父模型。
 */
class RENDERMARK_EXPORT MarkNodeModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ANONYMOUS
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
        FootnoteLabelRole,
        FootnoteIndexRole,
        FootnoteRefIndexRole,
        ListTightRole,
        ListDelimiterRole,
        InTightListRole,
        ListDepthRole,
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
     * @brief 返回一行的值类型副本
     * @param row 行号，越界返回 type 为空的默认值
     */
    Q_INVOKABLE MarkNodeRow at(int row) const;

    /** @brief 追加一行；childModel 的 parent 会转为本模型 */
    void appendRow(const MarkNodeRow &row);

    /**
     * @brief 用若干行替换指定行（解析后处理阶段拆分文本/公式行使用）
     *
     * 仅在模型尚未暴露给视图的构建阶段调用；会重置模型并发出 countChanged。
     */
    void replaceRowWithRows(int row, const QVector<MarkNodeRow> &rows);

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
