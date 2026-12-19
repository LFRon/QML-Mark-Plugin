# MarkQml

[English](./README_EN.md)

基于 **Qt 6 + QML** 的原生 Markdown 渲染器：`cmark-gfm` 把文本解析成分层的节点数据模型，再投影成有序的渲染块列表，由 QML 组件按 role 渲染；支持动态渲染与全量渲染两种视图，不依赖 WebEngine。仓库同时提供可复用的 `RenderMark` 库（`find_package(RenderMark)`）和一个演示程序。

![运行效果](./readme_res/run.png)

## 特性

- **纯 QML 渲染** — 无内嵌浏览器，内存与启动开销都小
- **数据模型 → 渲染模型** — `MarkTree` 保留完整分层结构；`MarkRenderModel` 将其投影为视图可直接遍历的有序块列表，视图与 AST 结构解耦
- **双渲染视图** — 动态渲染 `MarkBlockView` 按可见区域惰性创建块并自管滚动；全量渲染 `MarkBlockRepeater` 一次创建全部块、尺寸随内容；两者共享同一份渲染模型与节点分发
- **GFM 扩展** — 表格、删除线、任务列表、自动链接、脚注（默认开启，可按引用顺序编号并点击跳转）
- **数学公式（可选）** — 块级 `$$...$$` / `\[...\]`、行内 `$...$` / `\(...\)` 与 MathML `<math>` 块由 JKQTMathText 原生排版，缺失时回退可读文本；代码块与货币符号不会被误判
- **Mermaid 流程图（原生）** — ```` ```mermaid ```` 的 `flowchart`/`graph` 常用方向与链式节点由 QML 原生绘制（无 WebEngine/外部进程），不支持的图类型回退为代码块
- **CommonMark / GFM 对齐** — 默认按标准语义渲染原始 HTML（安全白名单子集，令牌过滤、事件清理与危险 URL 拦截），支持相对/锚点链接、`0.` 起始有序列表、GFM 表格/任务列表/删除线/自动链接/脚注
- **行内富文本渲染层** — C++ `MarkdownInlineRenderer` 统一处理行内节点、行内图片（本地 / `data:` / 远程资源注入）、脚注上标和行内公式，并保留节点回调与 `inlineHooks`
- **HTML 安全策略** — `htmlPolicy` 默认使用白名单安全子集（按 CommonMark 语义渲染 HTML，同时移除脚本/事件/危险样式），也可显式选择转义显示或原始富文本
- **CJK 友好解析（默认）** — 使用修正 emphasis/strikethrough flanking 规则的 cmark-gfm fork
- **6 套主题** — Daylight / Midnight / Glacier / Caramel / Forest / Neon，运行时切换即时生效
- **节点组件替换** — 通过 `nodeSources` 替换任意节点的渲染组件
- **自适应嵌入** — `fitContent` 把滚动交给外层列表
- **桌面 + Android** — 同一套代码，Android 走原生文件选择与静态链接

## 快速开始

### 依赖

| 依赖 | 来源 | 说明 |
|---|---|---|
| Qt 6.8+ | 本机安装 | 需要 Quick 模块 |
| CMake 3.16+ | 本机安装 | |
| vcpkg | 本机实例（Windows 推荐） | 自动探测，见下文；GNU/Linux 可直接使用系统包或 `CMARK_GFM_ROOT` |
| cmark-gfm | vcpkg manifest feature / 系统开发包 | 默认取仓库内 CJK fork，可切上游 |
| JKQTMathText | vcpkg manifest feature | 仓库内 overlay port，用本机 / Android Qt 编译 |

### 构建

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64
cmake --build build
```

Qt Creator 里直接打开项目、选 kit 配置即可。`CMakeLists.txt` 会自己 `include` vcpkg 工具链，命令行和 IDE 都不必再传 `CMAKE_TOOLCHAIN_FILE`；Qt Creator 自带的 vcpkg 自动配置被 `QT_CREATOR_SKIP_VCPKG_SETUP` 跳过——它会把 `ANDROID_NDK_HOME` 原样写进生成的 toolchain，反斜杠路径会让 CMake 报非法转义。

vcpkg 实例按顺序探测：`C:/Qt/Tools/vcpkg` → `$ENV{VCPKG_ROOT}` → `C:/vcpkg` → 源码树内 `vcpkg/`、`3rdparty/vcpkg/`。都找不到时退回系统已安装的包。

### GNU/Linux（GCC / Clang）

GNU/Linux 不要求 vcpkg：没有 `cmark-gfm` 的 CMake CONFIG 包时，构建脚本会回退到 pkg-config / `find_path + find_library`，也可以直接指定 `CMARK_GFM_ROOT` 前缀。安装步骤会把 cmark-gfm 运行库一并装入 `lib/`（或发行版 `lib64/`）。

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMARK_GFM_ROOT=/path/to/cmark-gfm-cjk/prefix
cmake --build build
ctest --test-dir build --output-on-failure

# LLVM/Clang 同样支持
CC=clang CXX=clang++ cmake -S . -B build-clang -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMARK_GFM_ROOT=/path/to/cmark-gfm-cjk/prefix
```

没有 CMake CONFIG 包时，需先安装系统 `cmark-gfm` 开发包（头文件 + `libcmark-gfm` / `libcmark-gfm-extensions`）或自行构建 CJK fork 并安装到某个前缀。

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
| `tree` | 顶层 `MarkTree` 数据模型（`parser.parse()` 的返回值），每行带 role 与 `childModel` |
| `renderModel` | 由 `tree` 投影得到的有序渲染块模型（`MarkRenderModel`），视图实际消费的模型 |
| `transparentTypes` | 投影时可展开的透明容器类型列表（默认空，保留完整顶层块），如 `["block_quote"]` |
| `parser` | 内置解析器：`parse()` / `parseFile()` / `toHtml()`，`parse()` 返回模型树 |
| `style` | 样式对象（`QtObject`），主题切换即时生效 |
| `baseFontSize` / `bgColor` | 基础字号 / 背景色 |
| `footnotes` | 是否解析 GFM 脚注（默认 `true`） |
| `smartPunctuation` / `hardBreaks` / `validateUtf8` | cmark 解析选项，默认关闭 |
| `preserveSoftBreaks` | 软换行是否显示为可见换行（默认 `false`，按空格处理） |
| `htmlPolicy` | `htmlPolicySafeSubset`（默认）/ `htmlPolicyEscape` / `htmlPolicyRaw` |
| `inlineHooks` | 行内节点钩子：`{ type: function(node, defaultHtml) => html }` |
| `openLinksExternally` | 点击安全链接时是否默认交给系统浏览器（默认 `true`） |
| `fitContent` | `false`（默认）走动态块视图，按可见区域创建并自管滚动；`true` 走全量块视图，高度跟随内容、滚动交给外层 |
| `animate` | 块淡入动画，动态与全量视图统一；流式输出时可关 |

### 切换主题

```qml
renderMark.setDaylightTheme()   // 默认
renderMark.setMidnightTheme()
renderMark.setGlacierTheme()
renderMark.setCaramelTheme()
renderMark.setForestTheme()
renderMark.setNeonTheme()
```

### 替换节点渲染组件

`nodeSources` 把节点类型映射到渲染文件，外部可改写：

```qml
Component.onCompleted: {
    renderMark.nodeSources.code_block = "MyCodeBlock.qml"
}
```

自定义文件与内置组件遵循同一约定：声明 `required property markNodeRow node` 与 `required property MarkRenderHost renderMark`。`node` 是模型行的值类型副本（C++ `MarkNodeRow` 的 QML 映射，字段与 role 同名），`renderMark` 是渲染宿主 `MarkRenderHost`，提供 `style`、`nodeSources`、`baseUrl` 与链接安全策略。相对路径以 `MarkNodeComponent.qml` 所在目录为基准，外部工程建议写绝对 URL；改动只影响之后创建的节点，已在屏的内容需重设 `markdown` / `tree` 才会重建。

可替换键为 cmark 类型字符串：`document`、`paragraph`、`heading`、`text`、`link`、`image`、`list`、`item`、`tasklist`、`code_block`、`code`、`block_quote`、`thematic_break`、`table`、`table_header`、`table_row`、`table_cell`、`strong`、`emph`、`strikethrough`、`html_block`、`html_inline`、`footnote_definition`、`footnote_reference`、`softbreak`、`linebreak`、`math_inline`、`unknown`。

### 节点回调与交互信号

`RenderMark`（继承 `MarkRenderHost`）重新提供块级/行内节点回调：块级回调接收渲染 item，行内回调接收 `markNodeRow` 值对象；例如 `paragraphNodeCallback`、`linkNodeCallback`、`tableCellNodeCallback`、`footnoteDefinitionNodeCallback`。行内节点还支持 `inlineHooks` 返回自定义 HTML 片段。

```qml
RenderMark {
    onLinkActivated: function(node, url) { /* 自定义打开逻辑 */ }
    onImageClicked: function(node, url) { }
    onFootnoteActivated: function(index, node) { }
    onTasklistToggled: function(node, checked) { }
}
```

`linkActivated(node, url)`、`imageClicked(node, url)`、`footnoteActivated(index, node)` 与 `tasklistToggled(node, checked)` 为新增交互信号；默认安全链接仍会交给系统浏览器，设置 `openLinksExternally: false` 可完全自行接管。

## 渲染架构

核心是一条“数据模型 → 渲染模型 → 视图”的单向链路：解析器只负责产出完整树，投影层只负责把树变成视图能线性消费的块列表，视图层只负责把这些块画出来。

```
  Markdown ──▶ Mark::parse / parseFile
     │
     ▼
  MarkTree        数据模型：完整分层，行带 role/childModel
     │
     │ MarkRenderProjection（按 transparentTypes 展开）
     ▼
  MarkRenderModel 渲染模型：有序块列表，仅暴露 node role
     │
     ▼
  RenderMark
     ├─ fitContent=false ─▶ MarkBlockView（ListView）
     │                     只建可见块、自管滚动、输出宽高
     └─ fitContent=true  ─▶ MarkBlockRepeater（Column+Repeater）
                           全量建块、尺寸随内容、外层滚动
                               │
                               │ 两种视图共用
                               ▼
                       MarkNodeComponent（Loader）
                         ├─ 行内 ─▶ MarkInlineText
                         ├─ 块级 ─▶ MarkColumnNodeComponent
                         └─ 表格 ─▶ MarkNodeTable
```

- **为什么分两层模型（核心设计）** — `MarkTree`（`MarkNodeModel`）忠实保留 Markdown 的嵌套结构，解析器直接产出，查询接口（`depth`/`flatten`/`findAll`/`findFirst`）面向语义；`MarkRenderModel` 只面向视图，把树投影成视图可线性遍历的块列表。视图组件不必理解 AST 嵌套，也不维护父子指针；未来更换视图策略时只改消费方式，数据模型不动。
- **投影规则** — `MarkRenderProjection` 前序遍历 `MarkNodeModel`：默认（`transparentTypes` 为空）每个顶层块连同其子树作为一个渲染块；列入 `transparentTypes` 的容器（如 `block_quote`）不单独成块，递归展开其子节点。投影只读数据原型，不修改树；块行中的 `childModel` 仍归原模型所有。
- **渲染模型** — `MarkRenderModel` 是 `QAbstractListModel`，行数据通过单一 `node` role 暴露 `markNodeRow` 值类型副本，提供 `count` 与 `at(row)`；`tree` 切换、树销毁或 `transparentTypes` 变化时整体重建。它持有数据原型的引用，不接管其子模型所有权。
- **动态视图** — `fitContent: false` 时由 `MarkBlockView` 渲染：它是 `ListView`，只创建可见区域附近的 `MarkNodeComponent`，自管纵横滚动；`contentWidth` 取所有块的最大宽度，长代码块或 CJK 段落可横向拖动。
- **全量视图** — `fitContent: true` 时由 `MarkBlockRepeater` 渲染：`Column` + `Repeater` 一次创建全部块，宽高随 `childrenRect`，`RenderMark` 高度绑定内容高度，滚动交给外层容器。
- **模式切换** — 两种视图共享同一 `MarkRenderModel`、同一 `MarkNodeComponent` 分发与统一的块淡入动画；切换 `fitContent` 只切换内容加载器，不重新解析文档。
- **分发与块内递归** — `MarkNodeComponent` 是 `Loader`，按 `node.type` 从 `nodeSources` 取文件，`setSource(url, { node, renderMark })` 在创建时注入属性；块内部的 `childModel` 继续由 `MarkColumnNodeComponent` 递归遍历，行内节点由 `MarkInlineText` 拼一段富文本，表格用 `GridLayout` 扁平化排列保证列宽对齐。
- **初始化**：组件声明 `required property`，属性随创建注入，不做 `init()` 与判空；`node` 是 `markNodeRow` 值类型副本，不存在父链，继承态在模型构建期算好
- **类型边界**：节点组件只依赖 `MarkRenderHost`（样式 / 链接 / 节点映射契约），`RenderMark` 继承它并负责解析、模式切换与滚动。子组件若直接引用 `RenderMark`，会与其内部实例化的分发器形成 QML 文件类型环，模块加载时直接失败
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
├─ main.cpp / Main.qml       演示程序（打开文件、主题）
├─ AndroidFilePicker.*       Android content:// 文件选择
├─ RenderMark/               渲染库：QML 模块、解析器、模型与视图
│  ├─ Mark.cpp               解析器，直接产出模型树
│  ├─ MarkNodeModel.*        分层节点数据模型（role + childModel）
│  ├─ MarkTree.*             顶层数据模型与查询接口
│  ├─ MarkRenderProjection.* 数据模型 → 渲染块投影（透明容器展开）
│  ├─ MarkRenderModel.*      面向视图的有序渲染块列表模型
│  ├─ MarkRenderHost.qml     渲染宿主契约（样式 / 链接 / 节点映射）
│  ├─ MarkBlockView.qml      动态渲染视图（ListView，按需创建）
│  ├─ MarkBlockRepeater.qml  全量渲染视图（Column + Repeater）
│  └─ MarkNodeComponent.qml  节点分发器（Loader）
├─ tests/                    QML 回归测试与 fixtures
└─ docs/                     设计与审阅文档
```

## 测试

```bash
ctest --test-dir build --output-on-failure
```

CTest 在找到 `qmltestrunner` 时自动注册全部 QML 回归测试；也可以手动执行：

```bash
qmltestrunner -input tests/tst_render_mark.qml \
  -import build -import build/RenderMark
```

七套用例：`tst_render_mark`（布局、表格、任务列表、代码块、HTML 转义、链接安全与模式切换）、`tst_render_inline`（行内图片资源、行内公式、脚注引用、hooks/回调与 HTML 策略）、`tst_render_blocks`（HTML 块、列表分隔符与嵌套符号、有序任务列表、表格单元格回调/换行、脚注定义与样式边距）、`tst_render_cjk`（CJK 强调规则）、`tst_render_math`（块级公式与回退）、`tst_render_model`（解析选项、脚注、行内公式行、块投影、透明容器展开、模型切换与销毁）、`tst_render_block_view`（动态视图懒创建、滚动、内容宽度与 CJK 横向拖动）。运行细节见 `tests/README.md`。

## 2.0 API 变化

- `MarkNode` 类删除：节点数据由 `MarkNodeModel` 的 role 提供，`MarkTree` 本身是顶层模型
- `MarkTree.root`、`MarkNode.children` 移除：子节点统一用 `childModel`（`count` + `at(row)`）
- `item.astNode` → `item.node`：节点组件拿到的是 `markNodeRow` 值类型副本
- `plainText()` → `plainText` role；`isXxx()` 方法改为比较 `node.type`
- 大纲组件 `MarkOutline`、`scrollToHeading()`、`treeReady` 信号移除；节点回调在 `MarkRenderHost` 上重新提供（块级回调传 item，行内回调传 `markNodeRow`）
- `MarkTree.depthOf/contains/removeNode/replaceNode` 移除；`flatten/findAll` 返回 `markNodeRow` 列表，`findFirst` 返回单个值类型（找不到时 `type` 为空）
- 节点组件属性类型化：`node` 声明为 `markNodeRow`，`renderMark` 声明为 `MarkRenderHost`；`RenderMark` 由 `MarkRenderHost` 派生
- 新增继承态 role：`bold`、`italic`、`strikeout`、`underline`、`headingLevel`、`colorKind`、`indexInParent`、`listOrdered`、`listStart`、`blockQuoteDepth`
- 视图模型分层：新增 C++ 投影 `MarkRenderProjection` 与 QML 派生模型 `MarkRenderModel`，`RenderMark` 暴露 `renderModel` 与 `transparentTypes`，视图消费派生块模型而非直接消费树
- `fitContent` 扩展为渲染模式开关：`false` 使用动态块视图 `MarkBlockView`（惰性创建、自管滚动），`true` 使用全量块视图 `MarkBlockRepeater`（全量创建、高度随内容）

## 许可证

MIT
