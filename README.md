# MarkQml

[English](./README_EN.md)

基于 **Qt 6 + QML** 的原生 Markdown 渲染器，使用 `cmark-gfm` 作为底层解析引擎，将 Markdown 文本解析为 AST（抽象语法树）后，通过 QML 组件递归渲染，不依赖 WebEngine。

---

## 🚀 快速开始：安装并使用 RenderMark 库

### 1. 依赖

- Qt 6.8+
- CMake 3.16+
- cmark-gfm（含 extensions）— **通过 vcpkg 管理**
- JKQTMathText（可选）— 由仓库内 overlay port `jkqtplotter` 提供，桌面构建链接本机 Qt，Android 构建链接 Android Qt；默认开启，可用 `-DMARKQML_ENABLE_MATH=OFF` 关闭块级数学公式渲染
- CJK 友好的 cmark-gfm 分支（可选，默认启用）— 仓库内 overlay port `cmark-gfm-cjk`，通过 `-DMARKQML_USE_CMARK_CJK=OFF` 退回上游 cmark-gfm

### 2. 获取源码并构建

本项目使用 [vcpkg](https://github.com/microsoft/vcpkg) 作为 C++ 依赖包管理器。项目根目录下的 `vcpkg.json` 是**清单文件（manifest）**，定义了项目所需的依赖：

```json
{
  "name": "markqml",
  "version": "1.1.0",
  "features": {
    "cmark": {
      "description": "Upstream cmark-gfm from the vcpkg registry",
      "dependencies": [
        "cmark-gfm"
      ]
    },
    "cmark-cjk": {
      "description": "CJK-friendly cmark-gfm fork (in-repo overlay port)",
      "dependencies": [
        "cmark-gfm-cjk"
      ]
    },
    "math": {
      "description": "Native math rendering via JKQTMathText",
      "dependencies": [
        "jkqtplotter"
      ]
    }
  }
}
```

`cmark-gfm` 的 vcpkg port 会自动拉取核心库以及所有扩展（table、strikethrough、autolinks、tagfilter、tasklist），无需在 `vcpkg.json` 中单独声明 extensions。

#### cmark-gfm 解析器选择

`cmark` 与 `cmark-cjk` 是互斥 feature：两者安装的都是同名包 `cmark-gfm`，vcpkg 里不能同时启用。

```
  MARKQML_USE_CMARK_CJK
  ├─ ON  ─▶ feature cmark-cjk ─▶ overlay port（fork）
  └─ OFF ─▶ feature cmark     ─▶ registry 的上游 cmark-gfm
```

默认走 fork，它修正了 CJK 强调/删除线的 flanking 规则（`例子例子**"加粗"**例子例子` 能解析成粗体）。切换时 vcpkg 会先移除另一个包再装新的，不需要手工清理。

```bash
# 退回上游解析器（路径按本机 Qt 填写）
cmake -S . -B build -DMARKQML_USE_CMARK_CJK=OFF -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64
```

#### 数学渲染依赖：jkqtplotter overlay port

`jkqtplotter` 不在 vcpkg 官方 registry 里，而是仓库内的 overlay port（`vcpkg-ports/jkqtplotter`），由 `vcpkg-configuration.json` 挂载：

```json
{
  "overlay-ports": ["./vcpkg-ports"]
}
```

它刻意**不依赖 vcpkg 的 `qtbase`/`qtsvg`**：一个进程只能加载一份 Qt，而本工程链接的是本机安装的 Qt。port 在编译期把 `find_package(Qt6)` 指向目标平台对应的 Qt（桌面本机 Qt，Android 用 Android Qt 前缀），产物再回到 vcpkg 安装树：

```
  vcpkg.json ─feature:math─▶ jkqtplotter port（仓库内）
                                    │ 编译期 find_package(Qt6)
                                    ▼
                          目标平台 Qt 6.8.3（桌面 msvc2022_64 / Android android_arm64_v8a）
                                    │ 产出
                                    ▼
                      vcpkg_installed/…/JKQTMathText6
                                    │ POST_BUILD（仅 Windows）
                                    ▼
                            构建目录（JKQT*.dll 就位）
```

图里四段依次是：feature 拉起 port、port 用目标平台 Qt 编译、产物进入 vcpkg 安装树、Windows 构建时自动把 DLL 拷到输出目录；Android 下 vcpkg 三元组默认静态链接，库直接并进 app 的 `.so`。

开关与限制：

```bash
# 默认开启（MARKQML_ENABLE_MATH=ON）
cmake -S . -B build -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64

# 退回纯文本公式渲染
cmake -S . -B build -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64 -DMARKQML_ENABLE_MATH=OFF
```

- 首次构建同时产出 release + debug 两份，耗时与安装体积约翻倍；消费工程按自身构建类型链接对应的一份；Android 三元组是静态链接，只产出一份 `.a`
- Qt 前缀不写死在 port 里：`CMakeLists.txt` 会从 kit 的 `CMAKE_PREFIX_PATH` 生成构建目录下的 overlay triplet（名字按平台/架构推导：`x64-windows`、`arm64-windows`、`arm64-android`、`x64-linux` 等；内容先 `include` 该 vcpkg 实例的内置三元组，再叠加 `LOCAL_QT_PREFIX`），port 从 triplet 读前缀；换机器或换 Qt 只改 kit，portfile 的默认值仅作兜底
- 换 Qt 版本后二进制缓存不会失效：删掉构建目录下的 `vcpkg_installed` 再重新配置
- 没有本机 Qt 就编不了本工程；只想跳过这个依赖时配置 `-DMARKQML_ENABLE_MATH=OFF`
- Android 构建：数学后端与桌面同样开启；`jkqtplotter` 用 `arm64-android`（或对应 ABI）三元组交叉编译成静态库，`cmark-gfm` 同样静态链接，最终都并进 `libappMarkQml_<abi>.so`

#### 构建方式

项目在 `CMakeLists.txt` 顶部自行引入 vcpkg（优先 Qt 自带的 `C:/Qt/Tools/vcpkg`，其次 `$ENV{VCPKG_ROOT}`），命令行和 Qt Creator 都不必再传 `CMAKE_TOOLCHAIN_FILE`。Qt Creator 自带的 vcpkg 自动配置被 `QT_CREATOR_SKIP_VCPKG_SETUP` 跳过——它生成的 toolchain 会把 `ANDROID_NDK_HOME` 原样写进去，反斜杠路径会让 CMake 报非法转义。

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64
cmake --build build
```

Qt Creator 里直接打开项目配置构建即可。非 Windows 环境没有 Qt 自带实例，需要先设 `VCPKG_ROOT` 指向自己的 vcpkg。

### 3. 安装 RenderMark

使用 **Qt Creator** 编译本项目后，进入包含 `cmake_install.cmake` 的**构建子目录**执行安装指令：

```bash
# 注意：不是 build/ 根目录，而是 Qt Creator 实际生成的子目录
cd build/Desktop_Qt_6_8_3_MSVC2022_64bit-RelWithDebInfo
cmake --install . --prefix "D:/temp"
```

> ⚠️ **注意**：`build/` 本身不是 CMake 构建目录，真正的构建目录是其下的子目录（如 `Desktop_Qt_6_8_3_MSVC2022_64bit-RelWithDebInfo`）。`cmake_install.cmake` 位于该子目录内，直接对 `build/` 执行会报错 `Not a file: .../build/cmake_install.cmake`。

安装后的目录结构示例：

```
D:/temp/
├── bin/                          # .exe + .dll（运行时）
│   ├── RenderMark.dll
│   ├── cmark-gfm.dll
│   ├── cmark-gfm-extensions.dll
│   ├── JKQTCommon6.dll           # 仅在启用数学渲染时
│   └── JKQTMathText6.dll         # 仅在启用数学渲染时
├── lib/
│   ├── RenderMark.lib            # Windows import library
│   ├── cmake/RenderMark/         # find_package 配置
│   └── qml/RenderMark/           # QML 模块（qmldir + .qml + 插件）
└── include/RenderMark/           # C++ 头文件
```

> 注：cmark-gfm 的库文件已随 RenderMark 一起打包安装，外部项目**无需自行安装 cmark-gfm**；启用数学渲染时 JKQT 的两个 DLL 同样随包安装。

### 4. 在其他 Qt 项目中使用

#### CMake 配置

```cmake
list(APPEND CMAKE_PREFIX_PATH "D:/temp")
find_package(Qt6 REQUIRED COMPONENTS Quick)
find_package(RenderMark CONFIG REQUIRED)

# 为 Qt Creator 的 QML Language Server 提供 RenderMark 的 QML 导入路径
set(QML_IMPORT_PATH "${RenderMark_QML_IMPORT_PATH}" CACHE STRING "")

qt_add_executable(MyApp main.cpp)
qt_add_qml_module(MyApp
    URI MyApp
    QML_FILES Main.qml
)

target_link_libraries(MyApp PRIVATE
    Qt6::Quick
    RenderMark::RenderMark    # 自动链接 RenderMark + RenderMarkplugin
)
```

在 **Qt Creator** 中设置：**Projects → Build → Initial CMake parameters** 添加：

```
-DCMAKE_PREFIX_PATH=D:/temp
```

#### C++ 代码

```cpp
#include <QGuiApplication>
#include <QQmlApplicationEngine>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;

    // 如需从文件系统加载 QML（而非内置资源），添加导入路径
    engine.addImportPath("D:/temp/lib/qml");

    engine.loadFromModule("MyApp", "Main");
    return app.exec();
}
```

> 📱 **Android 平台**：不需要手动 `addImportPath`。RenderMark 的 QML 模块和 `libRenderMarkplugin.so` 会由 Qt 部署工具（`androiddeployqt`）自动打包进 APK，运行时 QML 引擎直接从 APK 内部加载。

#### QML 中使用

```qml
import QtQuick
import RenderMark 1.0

Window {
    width: 800; height: 600; visible: true

    RenderMark {
        anchors.fill: parent
        markdown: "# Hello World"
    }
}
```

#### 运行时库路径

**Windows（桌面端）**：

确保以下 DLL 能被加载：
- `RenderMark.dll`
- `cmark-gfm.dll`
- `cmark-gfm-extensions.dll`

推荐方式：在 Qt Creator → **Projects → Run → Environment** 中，将 `D:/temp/bin` 加入 `PATH`：
```
PATH=D:/temp/bin;%PATH%
```

**Android**：

- Android 没有 DLL 概念，对应的是 `.so` 共享库；RenderMark 及其 QML 插件是 `.so`（`libRenderMark_<abi>.so`、`libRenderMarkplugin_<abi>.so`）
- `cmark-gfm` 与 `JKQTMathText` 在 Android 三元组下是**静态库**，已直接并进 `libappMarkQml_<abi>.so`
- 这些 `.so` 文件由 `androiddeployqt` / Gradle 自动打包到 APK 的 `libs/<abi>/` 目录下
- **不需要手动配置路径**，Qt 的 Android 部署机制会自动处理

#### 注意事项

- **MSVC 运行时匹配**：RenderMark 及其依赖的 cmark-gfm 是静态库，必须与使用项目的 MSVC 运行时配置一致。若 RenderMark 用 `RelWithDebInfo`（`/MD`）构建，则使用它的项目也需用 `RelWithDebInfo` 或 `Release` 构建；混用 `Debug`（`/MDd`）会导致 `_ITERATOR_DEBUG_LEVEL` 链接错误。
- **无需 vcpkg**：cmark-gfm 已随 RenderMark 一起打包，外部项目不需要 `vcpkg.json` 或 `CMAKE_TOOLCHAIN_FILE`。

## 特性

- 🚀 **纯 QML 渲染** — 无需内嵌浏览器，性能更高、内存占用更低
- 📑 **大纲预览** — 自动提取 Markdown heading 层级，生成可点击目录树，点击后自动滚动定位到对应标题
- 🖼️ **按节点回调** — 每种 AST 节点类型都暴露 `<type>NodeCallback`，组件渲染完成时把 QML Item 传给外部，可挂载点击交互、二次定制等
- 🎨 **四种内置主题** — 亮色 / 暗色 / 冷色 / 暖色，一键切换，绑定驱动实时生效
- 📐 **AST 驱动组件化架构** — 每个 Markdown 节点对应独立 QML 组件，易于扩展
- 🔗 **GFM 扩展支持** — 表格、删除线、任务列表、自动链接等
- 🧮 **块级数学公式（可选）** — 支持 `$$...$$` 与 `\[...\]`，使用 JKQTMathText 原生渲染；未启用时自动回退为公式文本
- ⚡ **组件缓存优化** — 预缓存 QML `Component` 对象，避免每次重复解析 QML 文件
- 🛡️ **无初始化冲突** — 取消 `required property`，通过 `init()` + `Binding` 条件绑定安全传递 AST 节点

---

## 运行效果

![运行效果](./readme_res/run.png)

---

## 项目结构

```
MarkQml/
├── CMakeLists.txt          # 根 CMake 配置
├── vcpkg.json              # vcpkg 依赖清单
├── main.cpp                # 程序入口
├── Main.qml                # 主窗口（工具栏 + 文件对话框 + 渲染区）
├── test.md                 # 综合测试文档（覆盖全部节点类型）
├── README.md               # 本文件
│
└── RenderMark/             # 渲染库（QML 模块）
    ├── CMakeLists.txt
    ├── Mark.h / Mark.cpp              # cmark-gfm 封装，提供 parse / parseFile / toHtml
    ├── MarkNode.h / MarkNode.cpp      # AST 节点（QML 可访问）
    ├── MarkTree.h / MarkTree.cpp      # AST 树容器
    │
    ├── RenderMark.qml                 # 根容器（Flickable + Repeater）
    │   └── _compCache (Item)          # 组件缓存，预加载全部 Component
    │
    ├── MarkNodeComponent.qml          # 【核心分发器】Loader + sourceComponent + 组件缓存
    ├── MarkColumnNodeComponent.qml    # 块级垂直布局（Column）
    ├── MarkRowNodeComponent.qml       # 行内水平布局（Row）
    ├── MarkOutline.qml                # 大纲预览组件（自动提取 heading 层级）
    │
    └── MarkNode*.qml                  # 各类节点渲染组件（共 20+ 个）
```

---

## 渲染架构设计

### 1. 整体数据流

```
Markdown 文本 / 文件
    │
    ▼
┌─────────────┐     ┌─────────────┐     ┌─────────────────────────────┐
│  Mark.parse │ ──► │  MarkTree   │ ──► │  RenderMark (tree.root.children)│
│  (cmark-gfm)│     │  (AST 树)   │     │  根容器遍历顶层 Block 节点      │
└─────────────┘     └─────────────┘     └─────────────────────────────┘
                                                │
                                                ▼
                                        MarkNodeComponent
                                          (Loader 分发)
                                                │
                    ┌─────────────┬─────────────┼─────────────┬─────────────┐
                    ▼             ▼             ▼             ▼             ▼
              MarkNodeText  MarkNodeLink  MarkNodeItem  MarkNodeTable  ...
```

### 2. AST 与 QML 的桥梁 —— MarkNode

`MarkNode` 继承自 `QObject` 并注册为 `QML_ELEMENT`，每个 AST 节点在 QML 中表现为一个带有以下信息的 JavaScript 对象：

| 属性 | 说明 | 适用节点 |
|------|------|----------|
| `type` | 节点类型字符串 | 全部 |
| `content` | 纯文本内容 | text / code / html 等 |
| `children` | 子节点列表 (`QVariantList`) | 全部 |
| `level` | 标题级别 h1~h6 | heading |
| `url` / `title` | 链接地址与标题 | link / image |
| `ordered` / `start` | 有序列表标志与起始序号 | list |
| `columns` / `alignments` | 列数与对齐方式 | table |
| `language` | 代码语言标识 | code_block |
| `parentNode` | 逻辑父节点 | 全部 |

此外，`MarkNode` 提供了一系列 `isXxx()` 便捷判断方法（如 `isHeading()`、`isLink()`），方便 QML 端快速分发。

### 3. 组件分发机制 —— MarkNodeComponent

`RenderMark.qml` 通过 `Repeater` 遍历 `tree.root.children`，每个子节点由一个 `MarkNodeComponent`（本质是一个 `Loader`）接管。

`MarkNodeComponent` 采用**组件缓存**策略：

1. `RenderMark` 内部维护 `_compCache`（`Item` 容器），预加载全部 26 种 `Component` 对象；
2. `MarkNodeComponent` 通过 `sourceComponent` 绑定，根据 `astNode` 类型从缓存中选取对应 `Component`；
3. `Loader.onLoaded` 中调用 `item.init(astNode, astStyle)` 完成初始化，同时传递 `cache`；
4. 若 `Repeater` 重用了 delegate 但 `Loader` 的 `item` 意外为 `null`，通过 `Qt.callLater` 强制重置 `sourceComponent` 触发重新加载。

```qml
Loader {
    id: root
    property var astNode: null
    property var astStyle: null
    property var cache: null

    sourceComponent: {
        var node = astNode;
        var c = cache;
        if (!c || !node) return null;
        if (node.isDocument()) return c.document;
        if (node.isParagraph()) return c.paragraph;
        // ... 其他分支
        return null;
    }

    onLoaded: {
        if (item && item.cache !== undefined) item.cache = root.cache;
        if (item && item.init) item.init(root.astNode, root.astStyle);
    }
}
```

**关键点**：
- **块级节点**（paragraph、heading、list、block_quote 等）通常先进入 `MarkColumnNodeComponent.qml` 或 `MarkRowNodeComponent.qml`，再由内部的嵌套 `MarkNodeComponent` 继续分发子节点，形成递归。
- **行内节点**（text、link、code、strong 等）直接在 `Row` 内完成渲染。
- **特殊节点**（table）采用**扁平化渲染**：`MarkNodeTable.qml` 使用 `GridLayout` 将所有 `table_cell` 统一排列，确保列宽自动对齐。

### 4. 安全初始化 —— init() + Binding

为避免 `required property` 与 `Loader` 之间的初始化时序冲突，所有渲染组件统一采用以下模式：

```qml
Rectangle {
    id: root
    property var astNode: null
    property var astStyle: null

    function init(node, style) {
        astNode = node;
        astStyle = style;
    }

    // 所有依赖 astNode / astStyle 的属性均使用 Binding + when 条件
    Binding on color {
        value: root.astStyle.codeBackground
        when: root.astStyle !== null
    }
}
```

- `init()` 在 `Loader.onLoaded` 中被调用，确保 `astNode` / `astStyle` 就绪后才赋值；
- `Binding` 的 `when` 条件保证在 `null` 状态下不会触发属性访问，彻底规避 `TypeError: Cannot read property 'xxx' of undefined`。

### 5. 布局原则 —— 自下而上推导大小

本项目的 QML 组件遵循**自下而上（bottom-up）**的大小推导原则：

- 父容器的大小由子内容决定（`childrenRect.width/height`、`implicitWidth/implicitHeight`）
- 避免 `width: parent.width` 或 `anchors.fill: parent` 导致的循环依赖
- 典型示例：`MarkNodeCodeBlock.qml` 的 `Rectangle` 宽高直接绑定到内部 `Column` 的 `childrenRect`

```qml
Rectangle {
    width: childrenRect.width
    height: childrenRect.height
    // 内部 Column 自然推导尺寸，Rectangle 跟随内容
}
```

### 6. 样式传递与主题切换

`RenderMark.qml` 维护一个 `QtObject` 样式的 `markStyle` 对象（不再是普通 JS 对象）：

```qml
QtObject {
    id: markStyle
    property color textColor: "#2c3e50"
    property color linkColor: "#3498db"
    property color codeBackground: "#eaf2f8"
    // ...
}
```

所有子组件通过 `astStyle` 属性接收该对象。由于 `QtObject` 支持属性变更通知，切换主题时所有 `Binding` 会自动重新求值，**无需销毁重建组件**。

```qml
renderMark.setDarkTheme()   // 暗色
renderMark.setLightTheme()  // 亮色
renderMark.setColdTheme()   // 冷色（默认）
renderMark.setWarmTheme()   // 暖色
```

### 7. 行内样式嵌套

对于 `**[粗体链接](url)**` 这类嵌套结构，AST 表现为 `strong → link → text`。处理方式是：

1. `strong` 不再假设子节点一定是 `text`，而是创建 `MarkNodeStrong.qml`，内部用 `MarkRowNodeComponent` 递归渲染所有子节点。
2. `MarkNodeText.qml` 通过**遍历祖先节点**而非仅检查父节点，来判断是否需要应用 `bold`、`italic`、`underline`、`strikeout`。

```qml
font.bold: {
    var p = astNode.parentNode;
    while (p) {
        if (p.isStrong && p.isStrong()) return true;
        p = p.parentNode;
    }
    return false;
}
```

这样任意深度的嵌套（如 `strong → emphasis → link → text`）都能正确传递样式。

---

## 📦 使用案例

[testmarkqml](https://github.com/yourname/testmarkqml) 是一个最小的外部项目示例，演示如何在独立的 Qt 6 项目中集成 RenderMark。

**项目结构**

```
testmarkqml/
├── CMakeLists.txt
├── main.cpp
└── Main.qml
```

**CMakeLists.txt**

```cmake
cmake_minimum_required(VERSION 3.16)

project(testmarkqml VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)

list(APPEND CMAKE_PREFIX_PATH "D:/temp")

find_package(RenderMark CONFIG REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Quick)

set(QML_IMPORT_PATH "${RenderMark_QML_IMPORT_PATH}" CACHE STRING "")

qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(apptestmarkqml
    main.cpp
)

qt_add_qml_module(apptestmarkqml
    URI testmarkqml
    QML_FILES
        Main.qml
)

set_target_properties(apptestmarkqml PROPERTIES
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(apptestmarkqml
    PRIVATE Qt6::Quick
    RenderMark::RenderMark
)
```

**main.cpp**

```cpp
#include <QGuiApplication>
#include <QQmlApplicationEngine>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

    engine.addImportPath("D:/temp/RenderMark/lib/qml");
    engine.loadFromModule("testmarkqml", "Main");

    return app.exec();
}
```

**Main.qml**

```qml
import QtQuick
import RenderMark 1.0 as RenderMark

Window {
    width: 640
    height: 480
    visible: true
    title: qsTr("Hello World")

    RenderMark.RenderMark {
        anchors.fill: parent
        markdown:
        "# MarkQml 测试文档\n\n" +
        "这是一个 **粗体** 和 *斜体* 的测试。\n\n" +
        "## 代码块\n\n" +
        "```cpp\n" +
        "#include <iostream>\n\n" +
        "int main() {\n" +
        "    std::cout << "Hello MarkQml!" << std::endl;\n" +
        "    return 0;\n" +
        "}\n" +
        "```\n\n" +
        "## 列表演示\n\n" +
        "- 无序列表项 A\n" +
        "- 无序列表项 B\n" +
        "- 无序列表项 C\n\n" +
        "1. 有序列表项 1\n" +
        "2. 有序列表项 2\n" +
        "3. 有序列表项 3\n\n" +
        "## 链接与图片\n\n" +
        "[Qt 官方网站](https://www.qt.io)\n\n" +
        "## 表格\n\n" +
        "| 名称 | 类型 | 说明 |\n" +
        "|------|------|------|\n" +
        "| Mark | class | Markdown 解析器 |\n" +
        "| MarkNode | class | AST 节点 |\n" +
        "| MarkTree | class | AST 树容器 |\n\n" +
        "> 这是一段引用块的内容。\n\n" +
        "---\n\n" +
        "**请使用上方按钮打开本地的 .md 文件进行测试。**"
    }
}
```

---

## 使用

### 基本用法

```qml
import RenderMark

RenderMark {
    anchors.fill: parent
    markdown: "# Hello\n\nThis is **bold** and *italic*."
}
```

### 切换主题

```qml
renderMark.setDarkTheme()   // 暗色
renderMark.setLightTheme()  // 亮色
renderMark.setColdTheme()   // 冷色（默认）
renderMark.setWarmTheme()   // 暖色
```

### 加载本地文件

通过 `source` 加载时，需同时设置 `baseUrl` 以解析文档中的相对路径图片：

```qml
renderMark.source = "file:///C:/path/to/file.md"
renderMark.baseUrl = "file:///C:/path/to/"

// 或直接传入 AST
renderMark.tree = renderMark.parser.parseFile("/path/to/file.md")
```

### 大纲预览

`RenderMark` 不再内置 outline 联动；用 `onTreeReady` + `headingNodeCallback` 自行实现：

```qml
import RenderMark

RenderMark {
    id: renderMark
    anchors.fill: parent
    markdown: "# 标题一\n\n## 标题二\n\n正文内容"

    // tree 重新渲染时清空大纲
    onTreeReady: outlineView.rebuild()

    // heading 渲染完成时把它注册到大纲
    headingNodeCallback: (item) => {
        outlineView.registerHeading(item.astNode, item)
    }
}

MarkOutline {
    id: outlineView
    anchors.top: parent.top
    anchors.bottom: parent.bottom
    anchors.right: parent.right
    width: parent.width / 4
    onHeadingClicked: (node, item) => {
        if (item) renderMark.scrollToHeading(item);
    }
}
```

**说明**：
- `treeReady` 信号在 `tree` 变化时发出；连接到 `outlineView.rebuild()` 即可清空旧 heading 数据。
- `headingNodeCallback(item)` 在每个 heading 组件渲染完成时调用，把 `item` 作为它的 QML 实例传出，内部包含 `astNode` / `astStyle` 等属性。
- `MarkOutline.registerHeading(node, item)` 把一条 heading 加入大纲；`MarkOutline` 自身的 `headingClicked(node, item)` 信号让你拿到点击的 item，再传给 `RenderMark.scrollToHeading(item)` 即可滚动定位。
- 滚动时保留 20px 顶部边距。

### 外部事件回调（节点渲染完成）

每种节点类型都暴露一个 `<type>NodeCallback` 属性，组件在 `Component.onCompleted` 之后会自动调用（如果用户配置了），并把渲染出的 QML Item 作为参数传入：

```qml
RenderMark {
    anchors.fill: parent
    markdown: "..."

    headingNodeCallback: (item) => {
        // item.astNode 是 MarkNode；item.renderMark 指向 RenderMark 自身
        // item.astStyle 派生自 renderMark.style，可直接读
        console.log("heading", item.astNode.level, item.astNode.plainText())
    }

    imageNodeCallback: (item) => {
        // 由外部决定要不要给图片挂监听、加 MouseArea 等交互
    }
}
```

可用的回调（与 26 个节点类型一一对应）：

| 节点类型 | 回调属性 |
|---|---|
| `document` | `documentNodeCallback` |
| `paragraph` | `paragraphNodeCallback` |
| `heading` | `headingNodeCallback` |
| `text` | `textNodeCallback` |
| `link` | `linkNodeCallback` |
| `image` | `imageNodeCallback` |
| `list` | `listNodeCallback` |
| `item` | `itemNodeCallback` |
| `code_block` | `codeBlockNodeCallback` |
| `code` | `codeNodeCallback` |
| `block_quote` | `blockQuoteNodeCallback` |
| `thematic_break` | `thematicBreakNodeCallback` |
| `table` | `tableNodeCallback` |
| `table_header` | `tableHeaderNodeCallback` |
| `table_row` | `tableRowNodeCallback` |
| `table_cell` | `tableCellNodeCallback` |
| `strong` | `strongNodeCallback` |
| `emphasis` | `emphasisNodeCallback` |
| `strikethrough` | `strikethroughNodeCallback` |
| `html_block` | `htmlBlockNodeCallback` |
| `html_inline` | `htmlInlineNodeCallback` |
| `footnote_definition` | `footnoteDefinitionNodeCallback` |
| `footnote_reference` | `footnoteReferenceNodeCallback` |
| `softbreak` | `softbreakNodeCallback` |
| `linebreak` | `linebreakNodeCallback` |
| `unknown` | `unknownNodeCallback` |

**说明**：
- 默认全部为 `null`，未配置则跳过。
- 调用时机为 `Component.onCompleted` 后的下一帧（`Qt.callLater`），保证 `astNode` / `astStyle` / `renderMark` 已就绪。
- 回调中可访问 `item.astNode`（MarkNode）、`item.astStyle`（派生自 `renderMark.style`）、`item.renderMark`（RenderMark 实例自身，可由此访问 `baseUrl`、`compCache`、其他 callback 等）。

### 读取内置解析器

```qml
// 获取 HTML 字符串
var html = renderMark.parser.toHtml("# Markdown")

// 获取 AST 树（MarkTree）
var tree = renderMark.parser.parse("# Markdown")
console.log(tree.printTree())   // 打印树形结构
```

### 自定义节点渲染组件

`RenderMark` 内部的组件缓存通过 `compCache` 属性对外暴露，外部可替换任意节点类型的默认渲染组件：

```qml
RenderMark {
    id: renderMark
    markdown: "..."

    Component {
        id: customCodeBlock
        Rectangle {
            id: cb
            property var astNode: null
            property var renderMark: null
            readonly property var astStyle: renderMark ? renderMark.style : null

            function init(node, rm) {
                astNode = node;
                renderMark = rm;
            }

            // 自定义渲染逻辑……
            Binding on color {
                value: cb.astStyle.codeBackground
                when: cb.astStyle !== null
            }
        }
    }

    Component.onCompleted: {
        compCache.codeBlock = customCodeBlock
    }
}
```

可替换的属性名（与 AST 节点类型一一对应）：

`text`、`link`、`paragraph`、`heading`、`list`、`item`、`codeBlock`、`code`、`blockQuote`、`thematicBreak`、`table`、`tableHeader`、`tableRow`、`tableCell`、`image`、`document`、`strong`、`emphasis`、`strikethrough`、`htmlBlock`、`htmlInline`、`footnoteDefinition`、`footnoteReference`、`softbreak`、`linebreak`、`unknown`

**自定义组件需遵循的约定**：

- 声明 `property var astNode: null` 与 `property var renderMark: null`
- 提供 `function init(node, rm)`，由 `MarkNodeComponent.onLoaded` 自动调用并赋值 `astNode` 与 `renderMark`
- 如需访问样式或组件缓存，按需添加派生属性（保持 readonly 跟随 renderMark）：
  - `readonly property var astStyle: renderMark ? renderMark.style : null`
  - `readonly property var cache: renderMark ? renderMark.compCache : null`
- 所有依赖 `astNode` / `astStyle` 的属性都使用 `Binding { when: ... }`，避免在初始化的 null 窗口里抛 `TypeError`
- 容器组件嵌套使用 `MarkRowNodeComponent` / `MarkColumnNodeComponent` 时，仅传 `astNode` + `renderMark` 即可，astStyle / cache 会由它们自行从 renderMark 派生

未被赋值的属性会自动回退到内置默认实现，因此可以只覆盖关心的几个节点类型。

---

## 许可证

MIT
