# PR #1（Enhance Rendering）审阅遗留问题

- 审阅对象：merge commit `5753f50`（Merge pull request #1 from LFRon/master）
- PR 提交：44 个，改动 34 个文件（+2152 / −277）
- 审阅依据：`stack/references/{qml,coding-style,modularization,logging-memory,cmake,vcpkg}.md`、`review/references/{qt-review-checklist,qt-qml-review-checklist}.md`
- 结论：功能与架构无阻断问题，当前工作树构建通过；以下为后续可以修复的规范债与提示项，不影响合并后的使用。

## 一、待修复项

| # | 优先级 | 位置 | 问题 | 建议 | 状态 |
|---|--------|------|------|------|------|
| 1 | 低 | `RenderMark/MathTextItem.h:64-70` | 新类私有成员使用 `m_latex` / `m_fontSize` / `m_color` / `m_padding` / `m_error` / `m_image` / `m_lastDpr`，不符合“新增代码私有成员用 `_` 前缀”的约定 | 统一改为 `_latex`、`_fontSize` 等，并同步 `.cpp` | 已修复 |
| 2 | 低 | `RenderMark/Mark.cpp:40-44` | `MathPlaceholder` 结构体定义后没有任何引用（死代码） | 删除该结构体 | 已修复 |
| 3 | 低 | `RenderMark/MarkNode.h:56,94` | `isTasklist` 同时暴露为 `Q_PROPERTY` 和 `Q_INVOKABLE` 方法（Qt 清单 PRP-3：属性不要与元方法重名，QML 中属性会遮蔽方法） | 删除多余的 `Q_INVOKABLE bool isTasklist()`，QML 继续用属性 | 无需修复：原判据不成立。`bool MarkNode::isTasklist() const` 未标 `Q_INVOKABLE`，`moc_MarkNode.cpp` 中只生成属性读写，没有同名方法；`git log -S "Q_INVOKABLE bool isTasklist"` 无记录，QML 也无 `isTasklist()` 调用点 |
| 4 | 低 | `RenderMark/MarkNodeCodeBlock.qml:86`、`RenderMark/MarkInlineText.qml:133`、`RenderMark/MarkNodeImage.qml:115` | 新增用户可见字符串未包 `qsTr()`：`复制`、`[图片: `、`加载中...`、`图片加载失败`；复制按钮是自搭可交互控件 | 字符串包 `qsTr()`；复制按钮补 `Accessible.role: Accessible.Button` 与 `Accessible.name` | 已修复（图片占位改为 `qsTr("[图片: %1]")` + `.arg()`） |

## 二、提示项（不计入打回）

| # | 位置 | 说明 | 建议 |
|---|------|------|------|
| 5 | `RenderMark/MarkNodeParagraph.qml:75-110`、`RenderMark/MarkInlineText.qml:76-149` | 两处各自实现了一套 AST 递归遍历 | 后续可抽公共遍历函数，减少重复 |
| 6 | `RenderMark/RenderMark.qml`、`tests/*.qml` | 大量 `property var` / `var`（lint BND-1、JS-1） | 属存量风格；新增代码可逐步迁移为类型化属性与 `let`/`const` |
| 7 | `RenderMark/MathTextItem.cpp:142-150` | 只在 `ItemSceneChange` 时检查 devicePixelRatio；窗口在同一场景下切换到不同 DPR 的屏幕时不会重建缓存 | 如需支持跨屏热切换，可监听 `window.screen.devicePixelRatioChanged` 后 `rebuild()` |
| 8 | `RenderMark/CMakeLists.txt:141-210` | 非 Windows 且非 `CMARK_GFM_CJK_ROOT` 的构建不再安装 cmark 库（原分支实际引用 `.lib/.dll`，本就只在 Windows 有效） | 安装说明中明确 Linux 需要自行提供 cmark-gfm；`CMARK_GFM_CJK_ROOT` 分支已随 overlay port 接入删除（见第六节） |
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

数学渲染依赖已改由 vcpkg 管理：仓库内 overlay port `vcpkg-ports/jkqtplotter`（钉 `9e9f0af`，即 5.0.0 快照）用本机 Qt 编译，`vcpkg.json` 的 `math` feature 拉起它，`MARKQML_ENABLE_MATH`（默认 ON）控制开关。运行时 DLL 由 POST_BUILD 自动部署，不再手工拷贝。

```
  数学渲染依赖来源
  ├─ vcpkg-ports/jkqtplotter  ← 仓库内 overlay port，用本机 Qt 编译
  ├─ vcpkg.json feature math  ← 默认开启，MARKQML_ENABLE_MATH 控制
  └─ POST_BUILD 部署          ← JKQT*.dll 进构建目录
```

portfile 用的是本机手工编译时的同一组参数，对照关系如下：

```text
Release / 共享库 / Ninja                ← vcpkg 三元组 x64-windows 提供
-DJKQtPlotter_BUILD_EXAMPLES=OFF 等     ← portfile 的 OPTIONS
-DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/...     ← portfile 的 LOCAL_QT_PREFIX
```

换机器时改 portfile 里的 `LOCAL_QT_PREFIX`。旧做法（源码安装到 `D:/app/JKQtPlotter` 并传 `-DJKQTMATH_TEXT_ROOT`）已移除；`CMakeLists.txt` 现在只做 `find_package(JKQTMathText6 CONFIG QUIET)`，找到后定义 `RENDERMARK_ENABLE_MATH_TEXT` 并链接 `JKQTPlotter::JKQTMathText`。

## 六、CJK 友好的 cmark-gfm 接入

- Fork：<https://github.com/LFRon/cmark-gfm-cjk>（0.29.0.gfm.14，修正 CJK 强调/删除线的 flanking 规则）
- 接入方式：仓库内 overlay port `vcpkg-ports/cmark-gfm-cjk`（钉 `a49f767` + SHA512），安装名保持 `cmark-gfm` / `cmark-gfm-extensions`。`vcpkg.json` 的 `cmark-cjk` feature 拉起它，`MARKQML_USE_CMARK_CJK`（默认 ON）决定启用哪个解析器，OFF 时回退 registry 的上游包；两个 feature 互斥，因为装的是同名包。
- portfile 固化了原先手工编译的两个坑：
  - `/utf-8`：源码含 UTF-8 字符，默认按本地代码页解析触发 C4819，在 `/WX` 下变成错误。
  - `libcmark_gfm_EXPORTS`：扩展库 target 的 `DEFINE_SYMBOL` 与生成的导出头不匹配，`tasklist.c` 等会按 dllimport 编译（C4273）。
- 这版导出的格式偏旧，portfile 额外补了三件事：`cmark-gfmConfig.cmake` 包装（原文件名 `cmark-gfm.cmake` 不符合 `find_package` 约定）、`INTERFACE_INCLUDE_DIRECTORIES`、以及 `vcpkg_copy_tools` 把命令行程序移到 `tools/<port>/`（否则 `find_package` 报导入文件缺失）。
- 运行时：DLL 由构建的 POST_BUILD 步骤自动部署到输出目录，不再是手工复制。
- 验证：`例子例子**"加粗"**例子例子`、`中文*"斜体"*中文`、`a~~a()~~あ` 在 AST 中分别产生 `strong` / `emph` / `strikethrough`（普通 cmark 会保留字面量）；对应回归测试为 `tests/tst_render_cjk.qml`。
