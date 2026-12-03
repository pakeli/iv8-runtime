# liv8 0.0.2 Windows Python 3.11 构建 — 2026-12-03

状态：构建与验证待完成。

用户要求 Windows Python 3.11 包，使用项目既有 Windows x64 / CPython 3.11 / clang-cl
构建链及固定 V8 15.0.245.19。全部 205 个构建输入与
`data/liv8-rename-2026-12-03/source-manifest.json` 完全一致，属于同一源码的新增平台产物，
因此沿用 `0.0.2`。不将 macOS wheel 改标签冒充 Windows 二进制。

构建在独立分支中执行；专用工作流限制为 Python 3.11，保留 LF 源码字节、验证
固定缓存的 BUILD_INFO，并逐文件验证构建输入。工作流驱动修改不改变运行时源码。
既有主工作区变更、安装环境及旧产物保留。完整跨平台发布仍不在本次验证范围内。

证据目录：`data/windows-cp311-2026-12-03/`。
