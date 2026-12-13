# MarkQml

[简体中文](./README.md)

A native **Qt 6 + QML** Markdown renderer powered by `cmark-gfm`. It parses Markdown text into an AST (Abstract Syntax Tree) and recursively renders it through QML components — no WebEngine required.

---

## 🚀 Quick Start: Build and Use the RenderMark Library

### 1. Dependencies

- Qt 6.8+
- CMake 3.16+
- cmark-gfm (with extensions) — **managed via vcpkg**
- JKQTMathText (optional) — provided by the in-repo `jkqtplotter` overlay port, built against your local Qt on desktop and the Android Qt on Android; enabled by default, disable block-formula rendering with `-DMARKQML_ENABLE_MATH=OFF`
- CJK-friendly cmark-gfm fork (optional, enabled by default) — in-repo overlay port `cmark-gfm-cjk`; pass `-DMARKQML_USE_CMARK_CJK=OFF` to fall back to upstream cmark-gfm

### 2. Get the Source and Build

This project uses [vcpkg](https://github.com/microsoft/vcpkg) as the C++ dependency package manager. The `vcpkg.json` in the project root is a **manifest** that defines the required dependencies:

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

The vcpkg port for `cmark-gfm` automatically pulls the core library and all extensions (table, strikethrough, autolinks, tagfilter, tasklist); there is no need to declare extensions separately in `vcpkg.json`.

#### Choosing the cmark-gfm parser

`cmark` and `cmark-cjk` are mutually exclusive features: both install the same package name `cmark-gfm`, so vcpkg cannot have both at once.

```
  MARKQML_USE_CMARK_CJK
  ├─ ON  ─▶ feature cmark-cjk ─▶ overlay port (fork)
  └─ OFF ─▶ feature cmark     ─▶ upstream cmark-gfm (registry)
```

The fork is the default; it fixes the emphasis/strikethrough flanking rules for CJK text (`例子例子**"加粗"**例子例子` parses as bold). On a switch, vcpkg removes the other package before installing the new one, so no manual cleanup is needed.

```bash
# Fall back to the upstream parser (Qt path as appropriate for your machine)
cmake -S . -B build -DMARKQML_USE_CMARK_CJK=OFF -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64
```

#### Math dependency: the jkqtplotter overlay port

`jkqtplotter` is not in the official vcpkg registry. It lives in this repository as an overlay port (`vcpkg-ports/jkqtplotter`), mounted by `vcpkg-configuration.json`:

```json
{
  "overlay-ports": ["./vcpkg-ports"]
}
```

The port deliberately does **not** depend on vcpkg's `qtbase`/`qtsvg`: a process can only load one Qt build, and this project links the Qt installed on your machine. At build time the port points `find_package(Qt6)` at the Qt for the target platform (local desktop Qt, or the Android Qt prefix for Android builds), and the artifacts go back into the vcpkg install tree:

```
  vcpkg.json ─feature:math─▶ jkqtplotter port (in repo)
                                    │ find_package(Qt6)
                                    ▼
                target-platform Qt 6.8.3 (desktop msvc2022_64 / Android android_arm64_v8a)
                                    │ artifacts
                                    ▼
                      vcpkg_installed/…/JKQTMathText6
                                    │ POST_BUILD (Windows only)
                                    ▼
                            build dir (JKQT*.dll in place)
```

The four stages are: the feature pulls the port in, the port builds against the target platform's Qt, the artifacts land in the vcpkg install tree, and on Windows the build copies the DLLs next to the executable. Android triplets link statically, so the libraries are folded into the app's `.so`.

Switches and limits:

```bash
# Enabled by default (MARKQML_ENABLE_MATH=ON)
cmake -S . -B build -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64

# Fall back to plain-text formulas
cmake -S . -B build -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64 -DMARKQML_ENABLE_MATH=OFF
```

- The first build produces both release and debug, roughly doubling build time and install size; consumers link the configuration matching their build type. Android triplets link statically and produce a single `.a`
- The Qt prefix is not hardcoded in the port: `CMakeLists.txt` generates an overlay triplet under the build directory from the kit's `CMAKE_PREFIX_PATH` (name derived from platform/arch: `x64-windows`, `arm64-windows`, `arm64-android`, `x64-linux`, ...; it `include`s the matching built-in triplet and appends `LOCAL_QT_PREFIX`), and the port reads the prefix from it; changing machines or Qt versions only touches the kit. The default in the portfile is a last-resort fallback
- The binary cache does not invalidate when Qt changes; delete `vcpkg_installed` in the build directory and reconfigure
- Without a local Qt this project cannot be built; use `-DMARKQML_ENABLE_MATH=OFF` only to skip this dependency
- Android builds: the math backend is enabled just like on desktop; `jkqtplotter` is cross-compiled as a static library for `arm64-android` (or the matching ABI triplet), `cmark-gfm` is static as well, and both are linked into `libappMarkQml_<abi>.so`

#### How the build is wired

`CMakeLists.txt` includes vcpkg itself (preferring Qt's bundled `C:/Qt/Tools/vcpkg`, then `$ENV{VCPKG_ROOT}`), so neither the command line nor Qt Creator needs `CMAKE_TOOLCHAIN_FILE`. Qt Creator's own vcpkg auto-setup is skipped via `QT_CREATOR_SKIP_VCPKG_SETUP`: its generated toolchain copies `ANDROID_NDK_HOME` verbatim, and a backslash path makes CMake fail on an invalid escape.

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64
cmake --build build
```

In Qt Creator, just open the project and configure. On non-Windows hosts there is no bundled Qt vcpkg instance, so set `VCPKG_ROOT` to your own vcpkg.

### 3. Install RenderMark

After building this project with **Qt Creator**, enter the **build subdirectory** that contains `cmake_install.cmake` and run the install command:

```bash
# Note: not the build/ root, but the actual subdirectory generated by Qt Creator
cd build/Desktop_Qt_6_8_3_MSVC2022_64bit-RelWithDebInfo
cmake --install . --prefix "D:/temp"
```

> ⚠️ **Note**: `build/` itself is not the CMake build directory. The actual build directory is a subdirectory inside it (e.g. `Desktop_Qt_6_8_3_MSVC2022_64bit-RelWithDebInfo`). `cmake_install.cmake` lives in that subdirectory; running install against `build/` directly will fail with `Not a file: .../build/cmake_install.cmake`.

Directory layout after installation:

```
D:/temp/
├── bin/                          # .exe + .dll (runtime)
│   ├── RenderMark.dll
│   ├── cmark-gfm.dll
│   ├── cmark-gfm-extensions.dll
│   ├── JKQTCommon6.dll           # only with math rendering enabled
│   └── JKQTMathText6.dll         # only with math rendering enabled
├── lib/
│   ├── RenderMark.lib            # Windows import library
│   ├── cmake/RenderMark/         # find_package configuration
│   └── qml/RenderMark/           # QML module (qmldir + .qml + plugin)
└── include/RenderMark/           # C++ headers
```

> Note: The cmark-gfm libraries are bundled with RenderMark, so external projects **do not need to install cmark-gfm separately**; with math rendering enabled, the two JKQT DLLs are bundled as well.

### 4. Use in Another Qt Project

#### CMake Configuration

```cmake
list(APPEND CMAKE_PREFIX_PATH "D:/temp")
find_package(Qt6 REQUIRED COMPONENTS Quick)
find_package(RenderMark CONFIG REQUIRED)

# Provide the QML import path for Qt Creator's QML Language Server
set(QML_IMPORT_PATH "${RenderMark_QML_IMPORT_PATH}" CACHE STRING "")

qt_add_executable(MyApp main.cpp)
qt_add_qml_module(MyApp
    URI MyApp
    QML_FILES Main.qml
)

target_link_libraries(MyApp PRIVATE
    Qt6::Quick
    RenderMark::RenderMark    # Automatically links RenderMark + RenderMarkplugin
)
```

In **Qt Creator**: go to **Projects → Build → Initial CMake parameters** and add:

```
-DCMAKE_PREFIX_PATH=D:/temp
```

#### C++ Code

```cpp
#include <QGuiApplication>
#include <QQmlApplicationEngine>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;

    // If you need to load QML from the filesystem (instead of built-in resources), add the import path
    engine.addImportPath("D:/temp/lib/qml");

    engine.loadFromModule("MyApp", "Main");
    return app.exec();
}
```

> 📱 **Android**: You do **not** need to call `addImportPath` manually. The RenderMark QML module and `libRenderMarkplugin.so` are automatically bundled into the APK by Qt's deployment tool (`androiddeployqt`). The QML engine loads them directly from inside the APK at runtime.

#### Use in QML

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

#### Runtime Library Paths

**Windows (Desktop)**:

Make sure the following DLLs can be found at runtime:
- `RenderMark.dll`
- `cmark-gfm.dll`
- `cmark-gfm-extensions.dll`

Recommended: in Qt Creator, go to **Projects → Run → Environment** and add `D:/temp/bin` to `PATH`:
```
PATH=D:/temp/bin;%PATH%
```

**Android**:

- Android does not use DLLs; the equivalent is `.so` shared libraries. RenderMark and its QML plugin are `.so` files (`libRenderMark_<abi>.so`, `libRenderMarkplugin_<abi>.so`)
- `cmark-gfm` and `JKQTMathText` are **static libraries** on Android and are already folded into `libappMarkQml_<abi>.so`
- These `.so` files are automatically packaged into the APK's `libs/<abi>/` directory by `androiddeployqt` / Gradle
- **No manual path configuration is required** — Qt's Android deployment mechanism handles this automatically

#### Notes

- **MSVC Runtime Matching**: RenderMark and its dependency cmark-gfm are static libraries and must match the consuming project's MSVC runtime configuration. If RenderMark is built with `RelWithDebInfo` (`/MD`), the consuming project must also be built with `RelWithDebInfo` or `Release`; mixing with `Debug` (`/MDd`) will cause `_ITERATOR_DEBUG_LEVEL` linker errors.
- **No vcpkg required**: cmark-gfm is bundled with RenderMark, so external projects do not need a `vcpkg.json` or `CMAKE_TOOLCHAIN_FILE`.

## Features

- 🚀 **Pure QML Rendering** — No embedded browser, higher performance and lower memory footprint
- 📑 **Outline Preview** — Automatically extracts Markdown heading hierarchy into a clickable table of contents; click to scroll to the corresponding heading
- 🖼️ **Per-node Callbacks** — Every AST node type exposes a `<type>NodeCallback` that receives the rendered QML Item when the node finishes loading, ideal for attaching click handlers or further customization
- 🎨 **Four Built-in Themes** — Light / Dark / Cold / Warm, one-click switching with binding-driven live updates
- 📐 **AST-Driven Componentized Architecture** — Each Markdown node maps to an independent QML component, easy to extend
- 🔗 **GFM Extension Support** — Tables, strikethrough, task lists, autolinks, and more
- 🧮 **Block Math (Optional)** — Renders `$$...$$` and `\[...\]` through JKQTMathText, with a plain-text fallback when the library is unavailable
- ⚡ **Component Cache Optimization** — Pre-caches QML `Component` objects to avoid repeated QML file parsing
- 🛡️ **No Initialization Conflicts** — Eliminates `required property` issues; safely passes AST nodes via `init()` + conditional `Binding`

---

## Screenshot

![Screenshot](./readme_res/run.png)

---

## Project Structure

```
MarkQml/
├── CMakeLists.txt          # Root CMake configuration
├── vcpkg.json              # vcpkg dependency manifest
├── main.cpp                # Application entry point
├── Main.qml                # Main window (toolbar + file dialog + render area)
├── test.md                 # Comprehensive test document (covers all node types)
├── README.md               # This file
│
└── RenderMark/             # Rendering library (QML module)
    ├── CMakeLists.txt
    ├── Mark.h / Mark.cpp              # cmark-gfm wrapper; provides parse / parseFile / toHtml
    ├── MarkNode.h / MarkNode.cpp      # AST node (accessible from QML)
    ├── MarkTree.h / MarkTree.cpp      # AST tree container
    │
    ├── RenderMark.qml                 # Root container (Flickable + Repeater)
    │   └── _compCache (Item)          # Component cache; preloads all Components
    │
    ├── MarkNodeComponent.qml          # [Core dispatcher] Loader + sourceComponent + cache
    ├── MarkColumnNodeComponent.qml    # Block-level vertical layout (Column)
    ├── MarkRowNodeComponent.qml       # Inline horizontal layout (Row)
    ├── MarkOutline.qml                # Outline preview component (auto-extracts heading hierarchy)
    │
    └── MarkNode*.qml                  # Various node rendering components (20+ files)
```

---

## Rendering Architecture

### 1. Overall Data Flow

```
Markdown text / file
    │
    ▼
┌─────────────┐     ┌─────────────┐     ┌─────────────────────────────┐
│  Mark.parse │ ──► │  MarkTree   │ ──► │  RenderMark (tree.root.children)│
│  (cmark-gfm)│     │  (AST tree) │     │  Root container iterates top-level Block nodes│
└─────────────┘     └─────────────┘     └─────────────────────────────┘
                                                │
                                                ▼
                                        MarkNodeComponent
                                          (Loader dispatch)
                                                │
                    ┌─────────────┬─────────────┼─────────────┬─────────────┐
                    ▼             ▼             ▼             ▼             ▼
              MarkNodeText  MarkNodeLink  MarkNodeItem  MarkNodeTable  ...
```

### 2. Bridge Between AST and QML — MarkNode

`MarkNode` inherits from `QObject` and is registered as `QML_ELEMENT`. Each AST node appears in QML as a JavaScript object with the following information:

| Property | Description | Applicable Nodes |
|----------|-------------|------------------|
| `type` | Node type string | All |
| `content` | Plain text content | text / code / html etc. |
| `children` | Child node list (`QVariantList`) | All |
| `level` | Heading level h1~h6 | heading |
| `url` / `title` | Link address and title | link / image |
| `ordered` / `start` | Ordered list flag and starting number | list |
| `columns` / `alignments` | Column count and alignment | table |
| `language` | Code language identifier | code_block |
| `parentNode` | Logical parent node | All |

In addition, `MarkNode` provides a set of convenient `isXxx()` methods (e.g. `isHeading()`, `isLink()`) for quick dispatch on the QML side.

### 3. Component Dispatch Mechanism — MarkNodeComponent

`RenderMark.qml` traverses `tree.root.children` via `Repeater`; each child node is handled by a `MarkNodeComponent` (essentially a `Loader`).

`MarkNodeComponent` adopts a **component caching** strategy:

1. `RenderMark` maintains `_compCache` (an `Item` container) which preloads all 26 `Component` objects;
2. `MarkNodeComponent` selects the corresponding `Component` from the cache via a `sourceComponent` binding based on `astNode` type;
3. In `Loader.onLoaded`, it calls `item.init(astNode, astStyle)` to initialize, and also passes `cache`;
4. If `Repeater` reuses a delegate but the `Loader`'s `item` is unexpectedly `null`, it forces a reload by resetting `sourceComponent` through `Qt.callLater`.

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
        // ... other branches
        return null;
    }

    onLoaded: {
        if (item && item.cache !== undefined) item.cache = root.cache;
        if (item && item.init) item.init(root.astNode, root.astStyle);
    }
}
```

**Key points**:
- **Block-level nodes** (paragraph, heading, list, block_quote, etc.) usually enter `MarkColumnNodeComponent.qml` or `MarkRowNodeComponent.qml` first, then continue dispatching child nodes through nested `MarkNodeComponent`s recursively.
- **Inline nodes** (text, link, code, strong, etc.) render directly inside a `Row`.
- **Special nodes** (table) use **flattened rendering**: `MarkNodeTable.qml` arranges all `table_cell`s in a single `GridLayout` to ensure column widths align automatically, rather than rendering `table_header` / `table_row` independently.

### 4. Safe Initialization — init() + Binding

To avoid initialization timing conflicts between `required property` and `Loader`, all rendering components uniformly adopt the following pattern:

```qml
Rectangle {
    id: root
    property var astNode: null
    property var astStyle: null

    function init(node, style) {
        astNode = node;
        astStyle = style;
    }

    // All properties depending on astNode / astStyle use Binding + when condition
    Binding on color {
        value: root.astStyle.codeBackground
        when: root.astStyle !== null
    }
}
```

- `init()` is called inside `Loader.onLoaded`, ensuring `astNode` / `astStyle` are ready before assignment;
- The `when` condition of `Binding` guarantees no property access is triggered in the `null` state, completely avoiding `TypeError: Cannot read property 'xxx' of undefined`.

### 5. Layout Principle — Bottom-Up Size Derivation

The QML components in this project follow a **bottom-up** size derivation principle:

- Parent container size is determined by child content (`childrenRect.width/height`, `implicitWidth/implicitHeight`)
- Avoids circular dependencies caused by `width: parent.width` or `anchors.fill: parent`
- Typical example: `MarkNodeCodeBlock.qml`'s `Rectangle` width and height are bound directly to its inner `Column`'s `childrenRect`

```qml
Rectangle {
    width: childrenRect.width
    height: childrenRect.height
    // Inner Column naturally derives its size; Rectangle follows content
}
```

### 6. Style Passing and Theme Switching

`RenderMark.qml` maintains a `QtObject`-based `markStyle` object (no longer a plain JS object):

```qml
QtObject {
    id: markStyle
    property color textColor: "#2c3e50"
    property color linkColor: "#3498db"
    property color codeBackground: "#eaf2f8"
    // ...
}
```

All child components receive this object through the `astStyle` property. Because `QtObject` supports property change notifications, all `Binding`s automatically re-evaluate when switching themes — **no need to destroy and recreate components**.

```qml
renderMark.setDarkTheme()   // Dark
renderMark.setLightTheme()  // Light
renderMark.setColdTheme()   // Cold (default)
renderMark.setWarmTheme()   // Warm
```

### 7. Inline Style Nesting

For nested structures like `**[bold link](url)**`, the AST is represented as `strong → link → text`. The handling approach is:

1. `strong` no longer assumes its child must be `text`; instead it creates `MarkNodeStrong.qml`, which uses `MarkRowNodeComponent` to recursively render all child nodes.
2. `MarkNodeText.qml` determines whether to apply `bold`, `italic`, `underline`, or `strikeout` by **traversing ancestor nodes** rather than only checking the parent node.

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

This correctly propagates styles through arbitrary nesting depths (e.g. `strong → emphasis → link → text`).

---

## 📦 Use Case

[testmarkqml](https://github.com/yourname/testmarkqml) is a minimal external-project example demonstrating how to integrate RenderMark into a standalone Qt 6 project.

**Project Structure**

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
        "# MarkQml Test Document\n\n" +
        "This is a test of **bold** and *italic* text.\n\n" +
        "## Code Block\n\n" +
        "```cpp\n" +
        "#include <iostream>\n\n" +
        "int main() {\n" +
        "    std::cout << "Hello MarkQml!" << std::endl;\n" +
        "    return 0;\n" +
        "}\n" +
        "```\n\n" +
        "## List Demo\n\n" +
        "- Unordered item A\n" +
        "- Unordered item B\n" +
        "- Unordered item C\n\n" +
        "1. Ordered item 1\n" +
        "2. Ordered item 2\n" +
        "3. Ordered item 3\n\n" +
        "## Link\n\n" +
        "[Qt Official Website](https://www.qt.io)\n\n" +
        "## Table\n\n" +
        "| Name | Type | Description |\n" +
        "|------|------|-------------|\n" +
        "| Mark | class | Markdown parser |\n" +
        "| MarkNode | class | AST node |\n" +
        "| MarkTree | class | AST tree container |\n\n" +
        "> This is a blockquote.\n\n" +
        "---\n\n" +
        "**Use the button above to open a local .md file for testing.**"
    }
}
```

---

## Usage

### Basic Usage

```qml
import RenderMark

RenderMark {
    anchors.fill: parent
    markdown: "# Hello\n\nThis is **bold** and *italic*."
}
```

### Switching Themes

```qml
renderMark.setDarkTheme()   // Dark
renderMark.setLightTheme()  // Light
renderMark.setColdTheme()   // Cold (default)
renderMark.setWarmTheme()   // Warm
```

### Loading Local Files

When loading via `source`, set `baseUrl` together so that relative image paths in the document can be resolved correctly:

```qml
renderMark.source = "file:///C:/path/to/file.md"
renderMark.baseUrl = "file:///C:/path/to/"

// Or pass the AST directly
renderMark.tree = renderMark.parser.parseFile("/path/to/file.md")
```

### Outline Preview

`RenderMark` no longer wires outline integration internally; build it yourself with `onTreeReady` + `headingNodeCallback`:

```qml
import RenderMark

RenderMark {
    id: renderMark
    anchors.fill: parent
    markdown: "# Heading 1\n\n## Heading 2\n\nBody text"

    // Clear the outline whenever the tree is rebuilt
    onTreeReady: outlineView.rebuild()

    // Register each heading into the outline when it finishes rendering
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

**Notes**:
- `treeReady` is emitted whenever `tree` changes; connecting it to `outlineView.rebuild()` clears stale heading entries.
- `headingNodeCallback(item)` fires when each heading component finishes rendering and hands you the QML instance (with `astNode` / `astStyle` etc.).
- `MarkOutline.registerHeading(node, item)` adds one heading entry; `MarkOutline.headingClicked(node, item)` hands the clicked QML item back so you can pass it to `RenderMark.scrollToHeading(item)`.
- Scrolling preserves a 20px top margin.

### Per-Node Callbacks (Render Completion)

Every node type exposes a `<type>NodeCallback` property. When the corresponding component finishes loading, RenderMark invokes the callback (if assigned) and passes in the rendered QML Item:

```qml
RenderMark {
    anchors.fill: parent
    markdown: "..."

    headingNodeCallback: (item) => {
        // item.astNode is the MarkNode; item.renderMark points back to RenderMark
        // item.astStyle is derived from renderMark.style and can be read directly
        console.log("heading", item.astNode.level, item.astNode.plainText())
    }

    imageNodeCallback: (item) => {
        // Up to the consumer whether to attach click handlers, MouseArea, etc.
    }
}
```

Available callbacks (one per AST node type, 26 total):

| Node type | Callback property |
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

**Notes**:
- All callbacks default to `null`; unassigned ones are skipped.
- Invocation timing is one frame after `Component.onCompleted` (`Qt.callLater`), guaranteeing `astNode` / `astStyle` / `renderMark` are all in place.
- Inside the callback you can access `item.astNode` (MarkNode), `item.astStyle` (derived from `renderMark.style`), and `item.renderMark` (the RenderMark instance itself — gives you `baseUrl`, `compCache`, other callbacks, etc.).

### Accessing the Built-in Parser

```qml
// Get HTML string
var html = renderMark.parser.toHtml("# Markdown")

// Get AST tree (MarkTree)
var tree = renderMark.parser.parse("# Markdown")
console.log(tree.printTree())   // Print tree structure
```

### Custom Node Rendering Components

The internal component cache is exposed via the `compCache` property, allowing you to replace the default rendering component for any node type:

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

            // Custom rendering logic...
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

Overridable property names (one-to-one with AST node types):

`text`, `link`, `paragraph`, `heading`, `list`, `item`, `codeBlock`, `code`, `blockQuote`, `thematicBreak`, `table`, `tableHeader`, `tableRow`, `tableCell`, `image`, `document`, `strong`, `emphasis`, `strikethrough`, `htmlBlock`, `htmlInline`, `footnoteDefinition`, `footnoteReference`, `softbreak`, `linebreak`, `unknown`

**Contract for custom components**:

- Declare `property var astNode: null` and `property var renderMark: null`
- Provide `function init(node, rm)` — `MarkNodeComponent.onLoaded` calls it to assign `astNode` and `renderMark`
- For style / component cache access, add derived properties as needed (keep them `readonly` so they always track `renderMark`):
  - `readonly property var astStyle: renderMark ? renderMark.style : null`
  - `readonly property var cache: renderMark ? renderMark.compCache : null`
- All properties depending on `astNode` / `astStyle` should use `Binding { when: ... }` to avoid `TypeError` during the brief null window at initialization
- When nesting `MarkRowNodeComponent` / `MarkColumnNodeComponent` inside a custom component, only pass `astNode` + `renderMark`; `astStyle` / `cache` will be derived from `renderMark` automatically

Properties that are not overridden automatically fall back to the built-in default implementations, so you only need to override the node types you care about.

---

## License

MIT
