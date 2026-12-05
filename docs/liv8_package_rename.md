# Python 包名迁移为 liv8 — 2026-12-03

## 边界

用户要求后续通过 `import liv8` 导入。分发名称、源码目录、原生扩展安装位置及
Python 内部导入一并迁移为 `liv8`，包版本从 `0.0.1` 增至 `0.0.2`。
既有公开类、方法、异常和 JS 行为保持不变，不增加旧名兼容包。

```python
import liv8

with liv8.JSContext() as context:
    assert context.eval("1 + 1") == 2

with liv8.Page() as page:
    page.load("<html><body>hello</body></html>", "https://example.test/")
    assert page.eval("document.body.textContent") == "hello"
```

旧脚本将 `import iv8`、`from iv8 ...` 及 Python 限定名改成 `liv8`。
`pip install liv8` 指向新的分发名；本次仅构建本地 wheel，没有发布到包索引。
仓库 `iv8-runtime`、C++ 命名空间/头文件、`IV8_*` 构建选项、浏览器默认标识、
`iv8.console` 日志名和 DevTools 标识不在此次重命名范围内。
原有 `iv8 0.0.1` 安装和 wheel 保留；本次测试安装位于独立环境。
本次工作树包含用户既有未提交功能，不能只用 Git HEAD 标识产物。

## 验证与产物

本地 V8-linked 构建及独立安装验证通过。此节记录初次 macOS 构建。2026-12-03 后续
Windows x64 / Python 3.11 验证也已通过（run `47080405918` / artifact `15706621536`），
详见 [Windows 构建报告](liv8_windows_cp311.md)。Linux 和其他 Python ABI 的发布验证待完成。

| 检查 | 实际结果 |
|---|---|
| 平台 / Python | macOS arm64 / CPython 3.11.18 |
| 针对性回归 | 52 passed, 1 skipped（0.21s） |
| 全量离线回归 | 3747 passed, 2 skipped（63.77s） |
| 包与扩展 | `liv8` / `liv8._core`，元数据和 `liv8.__version__` 均为 `0.0.2` |
| 旧包依赖 | 测试 venv 中无 `iv8`；禁止旧名导入的独立进程验证通过 |
| 原生延迟导入 | undefined/嵌套转换、JSValue、JS 错误、转换和销毁错误、Page 均通过 |
| 打包内容 | wheel 无 `iv8/`，扩展、V8 和 TF-PSA-Crypto 许可证均在 `liv8/` |
| 安装一致性 | 14 个包内文件与 wheel 逐字节匹配 |
| V8 | 15.0.245.19，复用固定 monolith |

证据目录：`data/liv8-rename-2026-12-03/`。

- Git 基线：`c1a2ec89fbae47f8b8aff194b9f9fc4976275e72`；tree：`c34e013e85f45c3cbf39b13dc071b63c4770c21d`。
  工作树含既有未提交实现，详见 [构建源码清单](../data/liv8-rename-2026-12-03/source-manifest.json)
  中的 `files` / `build_inputs` / `status`，以及 [工作树补丁](../data/liv8-rename-2026-12-03/source.patch)。
  构建后确认全部 205 个构建输入哈希保持一致。
- wheel：[本地构建产物](../data/liv8-rename-2026-12-03/dist/liv8-0.0.2-cp311-cp311-macosx_11_0_arm64.whl)。
  SHA-256：`c37845826abb23b28abe26fabdb24f15e62d8fd4ec7641acf52b1b815142dbb6`。
- [构建日志](../data/liv8-rename-2026-12-03/build.log)、
  [针对性测试](../data/liv8-rename-2026-12-03/focused.log)、
  [全量测试](../data/liv8-rename-2026-12-03/full.log)。
- 安装目标：`/Users/lil/Desktop/iv8-runtime/data/liv8-rename-2026-12-03/venv`。
  [安装收据](../data/liv8-rename-2026-12-03/installation.json)；全新环境无需备份旧包。
- [最终验证清单](../data/liv8-rename-2026-12-03/verification-manifest.json) 记录最终文档、
  测试源码和日志哈希。此前 `0.0.1` wheel 及 `iv8-test` 环境保留。

在项目根目录中安装此 wheel 后即可使用新导入名：

```bash
python -m pip install data/liv8-rename-2026-12-03/dist/liv8-0.0.2-cp311-cp311-macosx_11_0_arm64.whl
python -c "import liv8; print(liv8.__version__)"
```

这次验证不声明跨平台发布完成，也不改变既有浏览器 API 能力边界。

## 提交 master 前复核 — 2026-12-05

用户要求检查项目并提交到远程 `master`。本次审查包迁移、构建/CI、原生
PerformanceObserver、Plugin/MimeType 集合、XHR NewTarget 和 debug toString
监控，未发现阻断提交的问题。

复核时 Git 基线仍为 `c1a2ec89fbae47f8b8aff194b9f9fc4976275e72`，远程
`master` 为 `090c604`，后者是当前分支祖先。本次待提交源码的全部 **205 个
构建输入**与上述 `source-manifest.json` 一致；安装环境的 **14 个包内文件**
与已记录的 macOS wheel 逐字节匹配。没有修改运行时代码、重新编译或安装，
因此保持版本 `0.0.2`。

macOS arm64 / CPython 3.11.18 / V8 15.0.245.19 实际复核结果：

| 检查 | 结果 |
|---|---|
| 包身份、插件集合、观察器、XHR、监控及日志针对性测试 | 250 passed（2.15s） |
| 全量离线回归 | 3747 passed, 2 skipped（64.06s） |
| move audit 工具及回归 | 83 passed（1.79s） |
| Python 语法解析 | 222 个文件通过 |

两项跳过是 V8-free skeleton 专用测试，在当前 V8-linked 构建中按条件跳过。
日志保存在 `data/master-review-2026-12-05/{focused,full,move-audit}.log`。
只提交项目源码、测试和文档；本地 `Claude outputs/`、wheel、环境和缓存不纳入。
本次没有新建远程发布运行或产物，其他 ABI/Linux 发布验证仍待完成；此前
Windows run/artifact 和产物哈希继续以 Windows 构建报告为准。
