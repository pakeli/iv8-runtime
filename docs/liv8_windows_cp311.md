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

## 2026-12-08 — Windows Python 3.11/3.12 重建

用户要求基于上版代码构建 Windows wheel，随后确认只构建 Python 3.11、3.12。
运行时基线 `ccaa4ecc260ea9023f61f8ad429618a146ee8c05`（liv8 0.0.2），
不包含当前工作区 0.0.3 的 frameElement 修复。205 个构建输入与原 0.0.2
清单逐字节一致，没有运行时源码或元数据修改，因此沿用 0.0.2。旧产物保留。

独立分支 `codex/liv8-0.0.2-windows-cp311-cp312-20261208`；构建驱动提交
`469374e1a55c53280f463c4774875a1e529a899a`，tree
`bcb4e251f1b3e33c620a3cb287b59c4d9ff2742d`。该提交仅调整工作流、源码校验及
构建记录，使用与 2026-12-03 相同的固定 Windows V8 缓存键，实际命中缓存。

[Actions run 47974681734](https://github.com/pakeli/iv8-runtime/actions/runs/47974681734)
于 2026-12-08 11:00:54（Asia/Shanghai）完成，全部任务成功。

| Python / ABI | wheel job | artifact | 针对性 | 发布检查 | 全量 |
|---|---|---|---|---|---|
| 3.11.9 / cp311 | 147169173734 | 16129552853 | 52 passed, 1 skipped | 1372 passed | 3745 passed, 4 skipped |
| 3.12.10 / cp312 | 147169173718 | 16128559293 | 52 passed, 1 skipped | 1372 passed | 3745 passed, 4 skipped |

产物均为 Windows x64、V8 15.0.245.19，经过 delvewheel 1.13.3 修复，下载文件：

- [liv8-0.0.2-cp311-cp311-win_amd64.whl](../data/windows-cp311-cp312-2026-12-08/dist/liv8-0.0.2-cp311-cp311-win_amd64.whl)，
  SHA-256 `9ee21774facb40690670a0342953ebef35b88722a75cabafe0a25ab2f72cd373`。
- [liv8-0.0.2-cp312-cp312-win_amd64.whl](../data/windows-cp311-cp312-2026-12-08/dist/liv8-0.0.2-cp312-cp312-win_amd64.whl)，
  SHA-256 `1e47d9e7b6d188ad67fb83f3950daac0f7848a7cc35446756fa9f3874611e555`。

对应环境中安装：

```powershell
py -3.11 -m pip install .\liv8-0.0.2-cp311-cp311-win_amd64.whl
py -3.12 -m pip install .\liv8-0.0.2-cp312-cp312-win_amd64.whl
```

两个 artifact ZIP 均匹配 GitHub SHA-256 digest 并通过 CRC。每个 wheel 的
METADATA/Requires-Python/ABI、PE32+ x64、python311.dll 或 python312.dll、
MSVCP140 依赖、17 项 RECORD、Python 源码、精确 delvewheel 引导补丁及全部
许可证均通过离线核验。各 Windows runner 先安装 repaired wheel，确认
`liv8.__version__ == "0.0.2"` 和 V8 后，在源码目录外运行测试。
四项全量跳过仍为两个 V8-free 专用测试和两个 Unix 字符设备测试。

证据目录：`data/windows-cp311-cp312-2026-12-08/`。

- [源码/提交清单](../data/windows-cp311-cp312-2026-12-08/build-source.json)
- [安装收据](../data/windows-cp311-cp312-2026-12-08/installation.json)：临时 runner 的
  `C:\hostedtoolcache\windows\Python\3.11.9\x64` 和 `3.12.10\x64`；无需用户环境备份。
- [测试统计](../data/windows-cp311-cp312-2026-12-08/test-summary.json)、每 ABI 的 JUnit XML 及 `windows-run.log`
- `artifact-verification.json`、`wheel-verification-cp311.json`、`wheel-verification-cp312.json`
- [交付文件校验和](../data/windows-cp311-cp312-2026-12-08/dist/SHA256SUMS)

仅构建和交付这两个 ABI；没有发布 tag/PyPI，没有把构建分支合入 master，
也不将本次结果视为完整跨平台发布矩阵通过。
