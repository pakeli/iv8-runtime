# liv8

liv8 是将 Google V8 嵌入 Python 的原生 JavaScript 运行时，提供纯 JS 上下文和浏览器 API 子集环境。它用于离线执行网页脚本，并通过 debug 日志查看已接入监控的 API 操作及 liv8 返回值。

完整的项目定位、功能范围、安装方式和可运行示例见 **[中文使用指南](docs/project_guide_zh.md)**。

各版本的修改、验证结果和构建记录见 **[版本变更记录](CHANGELOG.md)**。
当前源码版本为 `0.0.2`，分发包名和 Python 导入名均改为 `liv8`。旧代码请将 `import iv8`／`from iv8 import ...` 改为 `import liv8`／`from liv8 import ...`；新包不提供 `iv8` 兼容别名。构建及验证状态以变更记录为准，后续修改并重新编译时继续递增版本。

安装匹配平台和 Python 版本的 V8 版 wheel 后：

```python
import liv8

with liv8.Page(mode="debug") as page:
    page.load('<html><body><div id="message">你好 liv8</div></body></html>',
              "https://example.test/")
    print(page.eval("document.querySelector('#message').textContent"))
    page.eval("document.cookie")
```

`mode` 只在创建 Page 时设置，默认 `prod` 不输出 API 日志。外部脚本由调用者提供，Promise 和定时器需要显式推进；页面网络请求、完整布局和渲染尚未实现。

- Python 版本范围：3.11–3.14；当前优先构建 macOS arm64／Python 3.11。
- V8 固定版本：15.0.245.19。
- 项目许可证：Apache-2.0；wheel 同时附带所用 V8 和相关依赖的许可证。

开发和能力详情：[开发环境](docs/dev_setup.md) · [当前状态](docs/current_status.md) · [运行时能力](docs/runtime_surface.md)。
