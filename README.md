# MarkQml

[English](./README_EN.md)

基于 **Qt 6 + QML** 的原生 Markdown 渲染器：`cmark-gfm` 把文本解析成分层的节点模型，QML 组件按 role 递归渲染，不依赖 WebEngine。仓库同时提供可复用的 `RenderMark` 库（`find_package(RenderMark)`）和一个演示程序。

![运行效果](./readme_res/run.png)

## 特性

- **纯 QML 渲染** — 无内嵌浏览器，内存与启动开销都小
- **分层数据模型** — 每层节点都是 `QAbstractListModel`，行数据以 role 暴露，组件按 role 渲染并可整体替换
- **GFM 扩展** — 表格、删除线、任务列表、自动链接
- **块级数学公式（可选）** — `$$...$$` 与 `\[...\]` 由 JKQTMathText 原生排版，缺失时回退纯文本；行内 `$...$` 保持文本
- **CJK 友好解析（默认）** — 使用修正 emphasis/strikethrough flanking 规则的 cmark-gfm fork
- **6 套主题** — Daylight / Midnight / Glacier / Caramel / Forest / Neon，运行时切换即时生效
- **大纲与回调** — 大纲组件、26 种节点渲染回调、节点组件替换
- **流式友好** — `parseDelay` 合并高频更新，`fitContent` 把滚动交给外层列表
- **桌面 + Android** — 同一套代码，Android 走原生文件选择与静态链接

## 快速开始

### 依赖

| 依赖 | 来源 | 说明 |
|---|---|---|
| Qt 6.8+ | 本机安装 | 需要 Quick 模块 |
| CMake 3.16+ | 本机安装 | |
| vcpkg | 本机实例 | 自动探测，见下文 |
| cmark-gfm | vcpkg manifest feature | 默认取仓库内 CJK fork，可切上游 |
| JKQTMathText | vcpkg manifest feature | 仓库内 overlay port，用本机 / Android Qt 编译 |

### 构建

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64
cmake --build build
```

Qt Creator 里直接打开项目、选 kit 配置即可。`CMakeLists.txt` 会自己 `include` vcpkg 工具链，命令行和 IDE 都不必再传 `CMAKE_TOOLCHAIN_FILE`；Qt Creator 自带的 vcpkg 自动配置被 `QT_CREATOR_SKIP_VCPKG_SETUP` 跳过——它会把 `ANDROID_NDK_HOME` 原样写进生成的 toolchain，反斜杠路径会让 CMake 报非法转义。

vcpkg 实例按顺序探测：`C:/Qt/Tools/vcpkg` → `$ENV{VCPKG_ROOT}` → `C:/vcpkg` → 源码树内 `vcpkg/`、`3rdparty/vcpkg/`。都找不到时退回系统已安装的包。

### 依赖开关

| CMake 选项 | 默认 | 关闭后 |
|---|---|---|
| `MARKQML_USE_CMARK_CJK` | ON | 改用 registry 的上游 `cmark-gfm` |
| `MARKQML_ENABLE_MATH` | ON | 公式退化为纯文本，不再需要 JKQTMathText |

```bash
cmake -S . -B build -DMARKQML_USE_CMARK_CJK=OFF -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64
cmake -S . -B build -DMARKQML_ENABLE_MATH=OFF -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64
```

两个选项最终转成 vcpkg manifest feature（`cmark-cjk` / `cmark` / `math`），改完重新配置即生效，不必清缓存。

### Android

Qt Creator 选 Android kit 配置构建，其余步骤相同：

- vcpkg 三元组按 `ANDROID_ABI` 自动推导：`arm64-v8a → arm64-android`、`armeabi-v7a → arm-neon-android` 等
- `cmark-gfm` 与 JKQTMathText 在 Android 三元组下静态链接，直接并进 `libappMarkQml_<abi>.so`，APK 里没有额外 DLL 需要部署
- 「打开文件」走原生 `ACTION_OPEN_DOCUMENT`，可直接选 `content://` 文档

## 依赖是怎么接进来的

两个第三方解析/排版库都用仓库内 overlay port 固化，由 `vcpkg-configuration.json` 挂载 `vcpkg-ports/`：

```
  vcpkg.json（manifest）
     ├─ feature cmark-cjk ─▶ vcpkg-ports/cmark-gfm-cjk ─▶ CJK fork
     ├─ feature cmark     ─▶ registry 的上游 cmark-gfm
     └─ feature math      ─▶ vcpkg-ports/jkqtplotter
                              └─ 用本机 / Android Qt 编译
```

### cmark-gfm-cjk：修正 CJK 强调规则

上游 cmark-gfm 的 emphasis / strikethrough flanking 规则按西文空白判断，中文紧贴标点时 `例子例子**"加粗"**例子例子`、`a~~a()~~あ` 不会解析成粗体 / 删除线。fork <https://github.com/LFRon/cmark-gfm-cjk> 修正了这些规则（0.29.0.gfm.14）。

- port 钉死 commit + SHA512，安装名仍为 `cmark-gfm` / `cmark-gfm-extensions`，项目侧无需区分来源
- `cmark` 与 `cmark-cjk` 互斥（装的是同名包），切换时 vcpkg 自动替换
- portfile 固化了两个编译坑：源码含 UTF-8 需 `/utf-8`（否则 C4819 在 `/WX` 下变错误）；扩展库需补 `libcmark_gfm_EXPORTS`（否则按 dllimport 编译触发 C4273）
- 这版导出的 config 不符合 `find_package` 约定，portfile 额外补了 config 包装、头文件目录与 tools 安装

### jkqtplotter：用本机 Qt 编译，不拉 qtbase

JKQTPlotter 不在 vcpkg registry。port 刻意不依赖 vcpkg 的 `qtbase` / `qtsvg`——一个进程只能加载一份 Qt，本工程链接的是本机（或 Android）安装的 Qt：

```
  vcpkg feature:math
          │
          ▼
  vcpkg-ports/jkqtplotter ──find_package(Qt6)──▶ 目标平台 Qt 6.8.3
          │                                              │
          ▼                                              │ 产物
  vcpkg_installed/…/JKQTMathText6  ◀─────────────────────┘
          │ POST_BUILD（仅 Windows）
          ▼
  构建目录（JKQT*.dll 就位）      Android：静态 .a 并入 .so
```

- Qt 前缀不写死在 portfile：`CMakeLists.txt` 从 kit 的 `CMAKE_PREFIX_PATH` 生成构建目录下的 overlay triplet（名字按平台/架构推导，如 `x64-windows`、`arm64-android`），port 用 `${LOCAL_QT_PREFIX}` 读取。换机器或换 Qt 只改 kit，portfile 默认值仅作兜底
- Windows 首次构建会同时产出 release + debug 两份，耗时与安装体积约翻倍；换 Qt 版本后删掉构建目录的 `vcpkg_installed` 重新配置
- Android 三元组静态链接，只产出一份 `.a`，运行时无需拷贝
- 没有本机 Qt 就编不了本工程；只想跳过这个依赖时配置 `-DMARKQML_ENABLE_MATH=OFF`

## 安装 RenderMark 供其他项目使用

```bash
# 进入含 cmake_install.cmake 的构建子目录（不是 build/ 根目录）
cd build/<构建子目录>
cmake --install . --prefix D:/temp
```

```
D:/temp/
├─ bin/     RenderMark.dll、cmark-gfm*.dll、JKQT*.dll
├─ lib/     cmake/RenderMark/、qml/RenderMark/、import library
└─ include/RenderMark/   C++ 头文件
```

cmark-gfm 与 JKQT 的运行时库随包安装，**外部项目不需要自己的 vcpkg 清单**。

**CMake**：

```cmake
list(APPEND CMAKE_PREFIX_PATH "D:/temp")
find_package(Qt6 REQUIRED COMPONENTS Quick)
find_package(RenderMark CONFIG REQUIRED)

# 让 Qt Creator 的 QML Language Server 找到模块
set(QML_IMPORT_PATH "${RenderMark_QML_IMPORT_PATH}" CACHE STRING "")

qt_add_executable(MyApp main.cpp)
qt_add_qml_module(MyApp URI MyApp QML_FILES Main.qml)

target_link_libraries(MyApp PRIVATE Qt6::Quick RenderMark::RenderMark)
```

**C++**（仅当 QML 从文件系统加载时需要加导入路径；Android 由 `androiddeployqt` 自动打包进 APK）：

```cpp
QQmlApplicationEngine engine;
engine.addImportPath("D:/temp/lib/qml");
engine.loadFromModule("MyApp", "Main");
```

注意事项：

- Windows 运行时把 `D:/temp/bin` 加入 `PATH`
- RenderMark 与其依赖需使用同一套 MSVC 运行时：`Release` / `RelWithDebInfo`（`/MD`）不要与 `Debug`（`/MDd`）混用，否则 DLL 边界上会遇到 CRT 堆错误

## QML API

### 最小示例

```qml
import QtQuick
import RenderMark

RenderMark {
    anchors.fill: parent
    markdown: "# Hello\n\nThis is **bold** and *italic*."
}
```

### 主要属性与方法

| 名称 | 说明 |
|---|---|
| `markdown` | Markdown 字符串，变化后自动解析 |
| `source` | 文件路径或 `file://` URL，变化后自动加载 |
| `baseUrl` | 相对图片的基准目录，`source` 加载时自动推导 |
| `tree` | 顶层 `MarkTree` 模型（`parser.parse()` 的返回值），每行带 role 与 `childModel` |
| `parser` | 内置解析器：`parse()` / `parseFile()` / `toHtml()`，`parse()` 返回模型树 |
| `style` | 样式对象（`QtObject`），主题切换即时生效 |
| `baseFontSize` / `bgColor` | 基础字号 / 背景色 |
| `fitContent` | 高度跟随内容，滚动交给外层 ListView |
| `codeWrap` | 代码块是否自动换行 |
| `animate` | 块淡入动画，流式输出时可关 |
| `parseDelay` | 流式更新时的最小解析间隔（毫秒） |
| `scrollToHeading(item)` | 滚动到指定 heading |

### 切换主题

```qml
renderMark.setDaylightTheme()   // 默认
renderMark.setMidnightTheme()
renderMark.setGlacierTheme()
renderMark.setCaramelTheme()
renderMark.setForestTheme()
renderMark.setNeonTheme()
```

### 大纲

`RenderMark` 不自带大纲联动，用 `onTreeReady` + `headingNodeCallback` 组装：

```qml
RenderMark {
    id: renderMark
    markdown: "# 标题一\n\n## 标题二\n\n正文"

    onTreeReady: outline.rebuild()
    headingNodeCallback: (item) => outline.registerHeading(item.node, item)
}

MarkOutline {
    id: outline
    onHeadingClicked: (node, item) => renderMark.scrollToHeading(item)
}
```

### 节点渲染回调

每种节点渲染完成后把 QML Item 传给对应的 `<type>NodeCallback`，默认 `null` 时跳过。调用时机在 `Component.onCompleted` 之后，可读取 `item.node`（role 快照）、`item.astStyle`、`item.renderMark`。

| 节点 | 回调 | 节点 | 回调 |
|---|---|---|---|
| document | documentNodeCallback | strong | strongNodeCallback |
| paragraph | paragraphNodeCallback | emphasis | emphasisNodeCallback |
| heading | headingNodeCallback | strikethrough | strikethroughNodeCallback |
| text | textNodeCallback | code | codeNodeCallback |
| link | linkNodeCallback | code_block | codeBlockNodeCallback |
| image | imageNodeCallback | block_quote | blockQuoteNodeCallback |
| list | listNodeCallback | item | itemNodeCallback |
| table | tableNodeCallback | table_header | tableHeaderNodeCallback |
| table_row | tableRowNodeCallback | table_cell | tableCellNodeCallback |
| thematic_break | thematicBreakNodeCallback | html_block | htmlBlockNodeCallback |
| html_inline | htmlInlineNodeCallback | footnote_definition | footnoteDefinitionNodeCallback |
| footnote_reference | footnoteReferenceNodeCallback | softbreak | softbreakNodeCallback |
| linebreak | linebreakNodeCallback | unknown | unknownNodeCallback |

### 替换节点渲染组件

`compCache` 暴露所有节点的组件，赋值即替换：

```qml
Component {
    id: myCodeBlock
    Item {
        property var node: null
        property var renderMark: null
        readonly property var astStyle: renderMark ? renderMark.style : null
        function init(nodeData, rm) { node = nodeData; renderMark = rm }
    }
}

Component.onCompleted: compCache.codeBlock = myCodeBlock
```

可替换键：`text`、`link`、`paragraph`、`heading`、`list`、`item`、`codeBlock`、`code`、`blockQuote`、`thematicBreak`、`table`、`tableHeader`、`tableRow`、`tableCell`、`image`、`document`、`strong`、`emphasis`、`strikethrough`、`htmlBlock`、`htmlInline`、`footnoteDefinition`、`footnoteReference`、`softbreak`、`linebreak`、`unknown`；未赋值的键保持内置实现。

自定义组件须声明 `node` / `renderMark` 两个属性并实现 `init(nodeData, rm)`；`node` 是模型行的 role 快照，依赖它做绑定时用 `Binding { when: ... }`，避免初始化窗口中读到 `null`。

## 渲染架构

```
  Markdown ──▶ Mark::parse / parseFile ──▶ MarkTree（顶层模型）
                                              │ row 的 role/childModel
                                              ▼
  RenderMark（Flickable）
    └─ Repeater ─▶ MarkNodeComponent（Loader）
         ├─ 行内 ─▶ MarkInlineText
         ├─ 块级 ─▶ MarkColumnNodeComponent
         └─ 表格 ─▶ MarkNodeTable
```

- **模型**：每层节点是一个 `MarkNodeModel`，行数据以 role 暴露（`type`/`content`/继承态/`childModel`）；`MarkTree` 就是顶层模型
- **分发**：`MarkNodeComponent` 是 `Loader`，按 `node.type` 查表从 `compCache` 选组件，`onLoaded` 里调 `item.init(node, renderMark)`
- **递归**：块级节点进入 `MarkColumnNodeComponent` 遍历 `childModel`；行内节点由 `MarkInlineText` 拼一段富文本；表格用 `GridLayout` 扁平化排列，保证列宽对齐
- **初始化**：`node` 是 role 快照，不存在父链；继承态（粗体、标题级别、列表序号）在模型构建期算好
- **样式**：`style` 是 `QtObject`，属性变更会通知全部绑定，切主题不重建组件

## 项目结构

```
MarkQml/
├─ CMakeLists.txt            根配置（vcpkg、开关、triplet）
├─ vcpkg.json                manifest features
├─ vcpkg-configuration.json  overlay ports 挂载
├─ vcpkg-ports/
│  ├─ cmark-gfm-cjk/         CJK fork（安装为同名包 cmark-gfm）
│  └─ jkqtplotter/           用本机 / Android Qt 编译 JKQTMathText
├─ main.cpp / Main.qml       演示程序（打开文件、主题、大纲）
├─ AndroidFilePicker.*       Android content:// 文件选择
├─ RenderMark/               渲染库：QML 模块、解析器、分层模型
│  ├─ Mark.cpp               解析器，直接产出模型树
│  ├─ MarkNodeModel.*        分层节点模型（role + childModel）
│  └─ MarkTree.*             顶层模型与查询接口
├─ tests/                    QML 回归测试与 fixtures
└─ docs/                     设计与审阅文档
```

## 测试

```bash
qmltestrunner -input tests/tst_render_mark.qml \
  -import build -import build/RenderMark
```

三套用例：`tst_render_mark`（布局、表格、任务列表、代码块、HTML 转义）、`tst_render_cjk`（CJK 强调规则）、`tst_render_math`（块级公式与回退）。运行细节见 `tests/README.md`。

## 2.0 API 变化

- `MarkNode` 类删除：节点数据由 `MarkNodeModel` 的 role 提供，`MarkTree` 本身是顶层模型
- `MarkTree.root`、`MarkNode.children` 移除：子节点统一用 `childModel`（`count` + `at(row)`）
- `item.astNode` → `item.node`：回调、大纲、自定义组件拿到的都是 role 快照
- `plainText()` → `plainText` role；`isXxx()` 方法改为比较 `node.type`
- `MarkTree.depthOf/contains/removeNode/replaceNode` 移除；`flatten/findAll/findFirst` 返回 role 快照
- 新增继承态 role：`bold`、`italic`、`strikeout`、`underline`、`headingLevel`、`colorKind`、`indexInParent`、`listOrdered`、`listStart`、`blockQuoteDepth`

## 许可证

MIT
