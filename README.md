# liv8

liv8 是将 Google V8 嵌入 Python 的原生 JavaScript 运行时，提供纯 JS 上下文和浏览器 API 子集环境。它用于离线执行网页脚本，并通过 debug 日志查看已接入监控的 API 操作及 liv8 返回值。

完整的项目定位、功能范围、安装方式和可运行示例见 **[中文使用指南](docs/project_guide_zh.md)**。

各版本的修改、验证结果和构建记录见 **[版本变更记录](CHANGELOG.md)**。
当前稳定版为 `1.2.1`，分发包名和 Python 导入名均为 `liv8`。使用旧包名的代码请改为 `import liv8` 或 `from liv8 import ...`。

## 安装

从 [GitHub Releases](https://github.com/pakeli/iv8-runtime/releases/tag/v1.2.1) 下载匹配 CPython 3.11–3.14 的 wheel。支持 Apple Silicon macOS、Windows x64 和 Linux x86-64。可对照发布页的 `SHA256SUMS` 核验文件。将下载的 wheel 放入当前目录，在目标 Python 环境中执行以下命令。

```bash
python -m pip install --no-index --find-links=. liv8==1.2.1
python -c "import liv8; print(liv8.__version__, liv8._v8_runtime_version)"
```

[1.2.1 发布说明](docs/release_notes_v1.2.1.md)包含初始化失败后的处理方式和调试日志上限。

## 快速开始

```python
import liv8

with liv8.Page(mode="debug") as page:
    page.load('<html><body><div id="message">你好 liv8</div></body></html>',
              "https://example.test/")
    print(page.eval("document.querySelector('#message').textContent"))
    page.eval("document.cookie")
```

`mode` 只在创建 Page 时设置，默认 `prod` 不输出 API 日志。外部脚本由调用者提供，Promise 和定时器需要显式推进；页面网络请求、完整布局和渲染尚未实现。

- 支持标准 CPython 3.11–3.14。[各平台验证记录](docs/release_1_2_1.md)
- V8 固定版本：15.0.245.19。
- 项目许可证：Apache-2.0；wheel 同时附带所用 V8 和相关依赖的许可证。

开发和能力详情：[开发环境](docs/dev_setup.md) · [当前状态](docs/current_status.md) · [运行时能力](docs/runtime_surface.md)。
