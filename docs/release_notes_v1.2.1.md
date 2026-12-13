# liv8 1.2.1

liv8 1.2.1 改进了离线 Page 环境的初始化、调试日志和任务调度。内置 V8 15.0.245.19，Python 公共接口保持不变。

### 从 1.1.0 升级

- Page 逐步检查原生环境安装。初始化失败时保留具体阶段或原始 JavaScript 异常，清理失效的上下文。修复 1.2.0 本地测试发现的错误消息丢失问题。原生环境安装失败后请重新创建 Page。页面脚本自身抛错时，仍可检查已经加载的内容。
- 每批 debug 日志最多保留 16,384 条同步记录。同步和异步文本载荷分别限制为 8 MiB。超限后会提示丢弃数量，已保留的记录仍显示完整值。需要完整日志时，建议将长任务拆成多次调用。该预算不限制整个进程的内存。
- 统一原生构造器分派。每次加载都有独立的计时器、动画帧和空闲回调队列，继续由调用者显式推进。

### 安装

从[正式发布页](https://github.com/pakeli/iv8-runtime/releases/tag/v1.2.1)下载与 Python 版本及平台匹配的一个 wheel，对照同页的 `SHA256SUMS` 校验。标准 CPython 3.11、3.12、3.13、3.14 对应 cp311、cp312、cp313、cp314。支持 Apple Silicon macOS 11+、Windows x64 和 Linux x86-64（manylinux）。在目标虚拟环境中进入下载目录后执行以下命令。

```bash
python -m pip install --no-index --find-links=. liv8==1.2.1
python -c "import liv8; print(liv8.__version__, liv8._v8_runtime_version)"
```

Page 仅提供离线浏览器 API 子集，不自动联网或渲染页面。分享日志前请检查脚本 URL 和数据。

[中文使用指南](https://github.com/pakeli/iv8-runtime/blob/v1.2.1/docs/project_guide_zh.md) · [12 组验证结果与文件摘要](https://github.com/pakeli/iv8-runtime/blob/v1.2.1/docs/release_1_2_1.md) · [版本记录](https://github.com/pakeli/iv8-runtime/blob/v1.2.1/CHANGELOG.md)
