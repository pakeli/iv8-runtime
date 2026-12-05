# liv8 0.0.2 Windows Python 3.11 构建 — 2026-12-03

状态：**Windows x64 / CPython 3.11 构建、安装、测试与下载产物核验全部通过。**
本次只验证 Windows Python 3.11；其余 ABI 和 Linux 发布验证仍待完成。

## 产物与用法

- 文件：[liv8-0.0.2-cp311-cp311-win_amd64.whl](../data/windows-cp311-2026-12-03/dist/liv8-0.0.2-cp311-cp311-win_amd64.whl)。
- 目标：Windows 64 位（AMD64），CPython 3.11，内含固定 V8 15.0.245.19。
- SHA-256：`78ff3f57516b00876c922b541bcc09d3ce637f04b4cc8b57936c4bbb69b1a992`。
- 已用 delvewheel 1.13.3 修复并附带所需 MSVCP140 DLL；交付的是 `wheelhouse` 的修复版。

```powershell
py -3.11 -m pip install .\liv8-0.0.2-cp311-cp311-win_amd64.whl
py -3.11 -c "import liv8; print(liv8.__version__)"
```

## 固定源码与构建

全部 **205 个构建输入**与 macOS `liv8 0.0.2` 的源码清单逐字节一致。没有新增运行时
源码修订，属于同版本的新增平台产物，因此沿用 `0.0.2`。

- 独立构建分支：`codex/liv8-0.0.2-windows-cp311`。
- 源码快照/工作流提交：`a36893f3165951b47b90da13c664d282da9a760a`；tree：`1957f31cec5e09bcb52d0c709fac4d42dee0f273`。
- [构建输入与提交清单](../data/windows-cp311-2026-12-03/build-source.json)。原工作区含
  既有未提交功能；这次在独立 worktree 中按项目路径复制、提交，没有包含用户输出目录或环境。
- 工作流专用调整：只选 Python 3.11；checkout 保持 LF；用固定缓存键复用既有 Windows V8；
  检查 BUILD_INFO、V8/平台和全部 205 个构建输入；构建、修复和测试命令均检查退出码。
- 缓存键：`v8-win-x64-c02092c24c39b2bee5295321cbf697b727e6dc462e7ca64e6917fbb4ab3b14d9`。
  这是原 Windows CRLF checkout 算出的已验证键；V8 构建脚本及 pin 与原记录相同。
  本次命中缓存，没有重新编译 V8。
- [GitHub Actions 运行](https://github.com/pakeli/iv8-runtime/actions/runs/47080405918)：run `47080405918`；wheel job `144162708080`；
  artifact `15706621536`（`liv8-windows-wheel-cp3.11`）。
- ZIP SHA-256：`4f14793409e1488f418cc34f7ee9fd7d429a624b959c5f4083bbcf3b36b09d00`，
  已匹配 GitHub artifact digest 并通过 ZIP CRC 检查。

## 实际验证结果

| 检查 | 结果 |
|---|---|
| 环境 | Windows Server 2022 x64 / CPython 3.11.9 |
| 包名与原生导入针对性检查 | **52 passed, 1 skipped** |
| 既有 46 模块发布检查 | **1372 passed** |
| 全量离线回归 | **3745 passed, 4 skipped** |
| 版本 | wheel METADATA 和安装后的 `liv8.__version__` 均为 `0.0.2` |
| 固定源码 | Git blob、本地构建快照、Windows checkout 的全部 205 项 SHA-256 一致 |
| 二进制与依赖 | PE32+ x64、Python 3.11 ABI、MSVCP140 DLL 名称/哈希/导入表通过 |
| wheel 内容 | 17 个 RECORD 项的哈希通过，无旧 `iv8/` 包；许可证内容校验通过 |
| Python 源码 | 与固定源码一致，仅允许并精确核对 delvewheel 官方 v2 引导补丁 |

四个跳过项分别为两个 V8-free 专用测试和两个 Unix 字符设备测试。
测试来自实际 Windows 安装后的 wheel，运行于源码目录之外。

[安装收据](../data/windows-cp311-2026-12-03/installation.json) 记录临时 runner 环境
`C:\hostedtoolcache\windows\Python\3.11.9\x64`；没有替换用户环境，无需旧包备份。
原始日志与证据：

- [运行日志](../data/windows-cp311-2026-12-03/windows-run.log)
- [测试结果](../data/windows-cp311-2026-12-03/test-summary.json)
- [Windows 源码/平台收据](../data/windows-cp311-2026-12-03/artifacts/data/windows-build-input-verification.json)
- [严格 wheel 核验](../data/windows-cp311-2026-12-03/wheel-verification.json)
- [最终验证清单](../data/windows-cp311-2026-12-03/verification-manifest.json)

构建和产物下载完成；未发布版本 tag 或包索引，完整跨平台里程碑没有标记为完成。
