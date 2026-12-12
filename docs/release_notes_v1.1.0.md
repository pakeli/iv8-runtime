# liv8 1.1.0

liv8 将 Google V8 嵌入 Python，提供独立的 JavaScript 执行上下文和用于离线运行网页脚本的 Page 环境。本版采用经过 1.0.8 功能冻结验证的运行时代码，内置 V8 15.0.245.19。

### 安装

从[正式发布页](https://github.com/pakeli/iv8-runtime/releases/tag/v1.1.0)下载与 Python 版本及平台匹配的一个 wheel。CPython 3.11、3.12、3.13、3.14 分别对应文件名中的 cp311、cp312、cp313、cp314。

| 系统 | 文件标识 |
|---|---|
| macOS 11+，Apple Silicon | macosx_11_0_arm64 |
| Windows x64 | win_amd64 |
| Linux x86-64，glibc 2.27 及以上 | manylinux_2_27_x86_64 或 manylinux_2_28_x86_64 |

可对照同页的 `SHA256SUMS` 核验文件。在目标虚拟环境中进入下载目录，运行以下命令。

```bash
python -m pip install --no-index --find-links=. liv8==1.1.0
python -c "import liv8; print(liv8.__version__, liv8._v8_runtime_version)"
```

### 主要能力

- 使用 `liv8.JSContext` 执行 JavaScript，在不同上下文中隔离状态。改进大整数、BigInt 和 UTF-16 字符串转换。
- 使用 `liv8.Page` 运行调用者提供的 HTML 和脚本，支持 DOM、BOM、Web Storage、同文档 History 和显式任务推进。
- 构造时选择 `mode="debug"`，观察属性读取、结构查询、Symbol 协议、只读写入尝试和异步结果。日志前置脚本名、行号和列号，重点操作最多展示五层用户栈。同批次折叠相同调用栈，保留所有访问记录。
- 默认 `mode="prod"` 保持 API 日志关闭。使用旧包名的代码请改为 `import liv8`。依赖日志文本的程序请适配位置前缀和缩进行。

### 范围

Page 提供可配置的离线浏览器 API 子集。它不会自动发送 HTTP 请求或执行完整页面渲染，外部脚本由调用者提供。调试日志可能含脚本 URL 和实际数据，请在分享前检查内容。

[中文使用指南](https://github.com/pakeli/iv8-runtime/blob/v1.1.0/docs/project_guide_zh.md) · [12 组验证结果与哈希](https://github.com/pakeli/iv8-runtime/blob/v1.1.0/docs/release_1_1_0.md) · [版本记录](https://github.com/pakeli/iv8-runtime/blob/v1.1.0/CHANGELOG.md)
