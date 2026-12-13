# PR #1（Enhance Rendering）审阅遗留问题

- 审阅对象：merge commit `5753f50`（Merge pull request #1 from LFRon/master）
- PR 提交：44 个，改动 34 个文件（+2152 / −277）
- 审阅依据：`stack/references/{qml,coding-style,modularization,logging-memory,cmake,vcpkg}.md`、`review/references/{qt-review-checklist,qt-qml-review-checklist}.md`
- 结论：功能与架构无阻断问题，当前工作树构建通过；以下为后续可以修复的规范债与提示项，不影响合并后的使用。

## 一、待修复项

| # | 优先级 | 位置 | 问题 | 建议 | 状态 |
|---|--------|------|------|------|------|
| 1 | 低 | `RenderMark/MathTextItem.h:64-70` | 新类私有成员使用 `m_latex` / `m_fontSize` / `m_color` / `m_padding` / `m_error` / `m_image` / `m_lastDpr`，不符合“新增代码私有成员用 `_` 前缀”的约定 | 统一改为 `_latex`、`_fontSize` 等，并同步 `.cpp` | 待修复 |
| 2 | 低 | `RenderMark/Mark.cpp:40-44` | `MathPlaceholder` 结构体定义后没有任何引用（死代码） | 删除该结构体 | 待修复 |
| 3 | 低 | `RenderMark/MarkNode.h:56,94` | `isTasklist` 同时暴露为 `Q_PROPERTY` 和 `Q_INVOKABLE` 方法（Qt 清单 PRP-3：属性不要与元方法重名，QML 中属性会遮蔽方法） | 删除多余的 `Q_INVOKABLE bool isTasklist()`，QML 继续用属性 | 待修复 |
| 4 | 低 | `RenderMark/MarkNodeCodeBlock.qml:86`、`RenderMark/MarkInlineText.qml:133`、`RenderMark/MarkNodeImage.qml:115` | 新增用户可见字符串未包 `qsTr()`：`复制`、`[图片: `、`加载中...`、`图片加载失败`；复制按钮是自搭可交互控件 | 字符串包 `qsTr()`；复制按钮补 `Accessible.role: Accessible.Button` 与 `Accessible.name` | 待修复 |

## 二、提示项（不计入打回）

| # | 位置 | 说明 | 建议 |
|---|------|------|------|
| 5 | `RenderMark/MarkNodeParagraph.qml:75-110`、`RenderMark/MarkInlineText.qml:76-149` | 两处各自实现了一套 AST 递归遍历 | 后续可抽公共遍历函数，减少重复 |
| 6 | `RenderMark/RenderMark.qml`、`tests/*.qml` | 大量 `property var` / `var`（lint BND-1、JS-1） | 属存量风格；新增代码可逐步迁移为类型化属性与 `let`/`const` |
| 7 | `RenderMark/MathTextItem.cpp:142-150` | 只在 `ItemSceneChange` 时检查 devicePixelRatio；窗口在同一场景下切换到不同 DPR 的屏幕时不会重建缓存 | 如需支持跨屏热切换，可监听 `window.screen.devicePixelRatioChanged` 后 `rebuild()` |
| 8 | `RenderMark/CMakeLists.txt:141-210` | 非 Windows 且非 `CMARK_GFM_CJK_ROOT` 的构建不再安装 cmark 库（原分支实际引用 `.lib/.dll`，本就只在 Windows 有效） | 安装说明中明确 Linux 需要自行提供 cmark-gfm |
| 9 | `RenderMark/MarkInlineText.qml:190`、`MarkNodeParagraph.qml:21-23` | `text` / `soleMathFormula` 等绑定内调用函数（PRF-7） | 目前只随 `astNode` 变化，非热路径；若未来节点可变需改为缓存属性 |

## 三、已修复项

| 位置 | 问题 | 修复 |
|------|------|------|
| `RenderMark/RenderMark.qml`（原 `onSourceChanged`） | `file:///` URL 用 `substring(7)` 截断，Windows 上得到 `/C:/...` 前导斜杠，`QFile` 打不开 | 提交 `0a78480`：改由 `Mark::parseFile` 使用 `QUrl::toLocalFile()` 转换，QML 直接传 `source` |

## 四、修复后的验证方式

1. 构建（使用 build skill 的 `windows-msvc2022-qt6.8-markqml` 档案）：

```bash
python ~/.kimi-code/skills/build/scripts/run_build.py \
  --profile ~/.kimi-code/skills/build/references/windows-msvc2022-qt6.8-markqml.json \
  --project-root D:/code/MarkQml --mode build
```

2. QML 回归测试（三套）：

```bash
qmltestrunner -input tests/tst_render_mark.qml \
  -import build/Desktop_Qt_6_8_3_MSVC2022_64bit_RelWithDebInfo \
  -import build/Desktop_Qt_6_8_3_MSVC2022_64bit_RelWithDebInfo/RenderMark
# 同理：tests/tst_render_cjk.qml、tests/tst_render_math.qml
```

3. 手动功能验证：打开 `tests/fixtures/feature-tour.md` 逐节对照文中的「预期」。

## 五、数学渲染说明

本地构建已启用 JKQTMathText：JKQtPlotter 5.0.0 源码编译安装于 `D:/app/JKQtPlotter`，MarkQml 构建档案使用 `-DJKQTMATH_TEXT_ROOT=D:/app/JKQtPlotter`，`RENDERMARK_ENABLE_MATH_TEXT` 已生效。运行时需要的 `JKQTCommon6.dll`、`JKQTMath6.dll`、`JKQTMathText6.dll` 已复制到构建输出目录。

本机复现用的 JKQtPlotter 编译参数（源码 `D:/app/JKQtPlotter-source`，构建目录 `D:/app/JKQtPlotter-build`）：

```text
-G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=ON
-DJKQtPlotter_BUILD_EXAMPLES=OFF -DJKQtPlotter_BUILD_TOOLS=OFF -DJKQtPlotter_BUILD_TESTS=OFF
-DJKQtPlotter_BUILD_LIB_JKQTPLOTTER=OFF -DJKQtPlotter_BUILD_LIB_JKQTFASTPLOTTER=OFF
-DJKQtPlotter_BUILD_DECORATE_LIBNAMES_WITH_BUILDTYPE=OFF
-DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64
-DCMAKE_INSTALL_PREFIX=D:/app/JKQtPlotter
```

其他机器重新启用：先按上面的方式用本机 Qt 编译安装 JKQtPlotter，配置时传入同一参数：

```bash
-DJKQTMATH_TEXT_ROOT=<JKQtPlotter 安装前缀>
```

`CMakeLists.txt` 会在找到 `JKQTMathText6` 后定义 `RENDERMARK_ENABLE_MATH_TEXT` 并链接 `JKQTPlotter::JKQTMathText`。
