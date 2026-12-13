# liv8 项目说明与使用指南

更新日期：2026-12-13。本文介绍本地候选版 `1.2.0` 和已发布的稳定版 `1.1.0`；各版本验证状态见 [版本变更记录](../CHANGELOG.md)。

## 项目定位

liv8 是将 Google V8 嵌入 Python 的原生 JavaScript 运行时。它提供纯 JavaScript 执行上下文，以及带有浏览器 API 子集的 `Page` 环境，用于离线运行网页脚本，观察脚本访问或调用了哪些已接入监控的 API，以及当前 liv8 环境给出的值。

常见使用流程是：由 Python 准备 HTML、JavaScript 和环境配置，交给 `Page` 执行，按需推进异步任务，再读取结果或查看 API 日志。浏览器对象的访问和操作在 JavaScript 中完成。

核心入口有两个：

| 入口 | 用途 |
|---|---|
| `liv8.JSContext()` | 执行纯 JavaScript，不安装 `window`、`document` 等 Page 宿主对象 |
| `liv8.Page()` | 执行依赖浏览器环境的脚本，提供已实现的 DOM、BOM、事件、数据对象和日志能力 |

项目采用 C++20、pybind11、CMake 和 scikit-build-core，固定使用 V8 15.0.245.19。上下文拥有独立的 V8 Isolate，并通过 `with` 或 `dispose()` 释放资源。

liv8 提供的是可配置的浏览器环境子集，没有完整浏览器的网络、布局和渲染系统。接口是否存在、可执行到什么程度，以及日志是否覆盖某条访问路径，需要分别看待。

## 当前实现的功能

| 功能 | 已实现的主要能力 | 主要边界 |
|---|---|---|
| JS 执行与 Python 交互 | `eval()`、基本类型转换、复杂值包装、异常信息、上下文隔离与释放 | 同一上下文不允许并发执行；Python 对象不会自动注入 JS |
| HTML 与 DOM | 静态 HTML、经典脚本、节点创建和修改、元素查询、属性、表单、HTML `DOMParser` | 外部源码由调用者提供；解析器和选择器是子集，没有布局与渲染 |
| BOM 与环境配置 | `window/self/top`、Navigator、Location、History、Screen、Performance 等 | 屏幕与身份字段来自配置；导航和前进后退主要记录意图 |
| 事件与调度 | EventTarget、事件传播、MutationObserver、Promise 微任务、定时器、动画帧、idle、Scheduler、Abort 与 Observable | 依赖显式执行方法，没有自动后台事件循环 |
| Cookie 与 Web Storage | 内存中的 `document.cookie`、`localStorage`、`sessionStorage` | 无磁盘持久化；Cookie 不是完整 HTTP Cookie 实现，Web Storage 尚无 origin 分区 |
| 插件与 MIME 类型 | 原生 `PluginArray`、`Plugin`、`MimeTypeArray`、`MimeType`，支持索引、名称查找、迭代和身份关系 | 由 PDF 配置选择空集合或 5 个插件／2 个 MIME 类型，只提供元数据 |
| 常用数据对象 | URL、URLSearchParams、TextEncoder／Decoder、Base64、Blob、File、FileReader、部分 structuredClone | 文本编解码仅 UTF-8；URL 不是完整 WHATWG 实现，`URL.searchParams` 当前为快照 |
| Crypto | 随机数、UUID、SHA-1／256／384／512 摘要 | `subtle`、UUID 受安全上下文限制；其他密钥操作尚不支持执行 |
| 虚拟文件系统 | `navigator.storage.getDirectory()`、目录和空文件创建、查询、删除、路径解析、异步枚举 | 数据在 Page 内存的 origin 分区中；不是宿主磁盘，写入流和 move 等未实现 |
| 日志与调试 | debug API 日志、V8 Inspector、独立 watch 通道和异步错误收集 | 日志覆盖已接入的原生路径，不等于所有 JS 对象访问或 Promise 最终结果的完整跟踪 |

已实现的原生接口会针对浏览器参考检查函数形态、原型链、描述符、接收者和部分行为。不能据此认定任意网页的浏览器检测都会通过。

## 安装与检查

分发包名和 Python 导入名均为 `liv8`，当前源码版本为 `1.2.1`（尚未构建）。旧代码需要把 `import iv8`／`from iv8 import ...` 改成 `import liv8`／`from liv8 import ...`；新包不提供 `iv8` 兼容别名。工程支持的 Python 版本范围为 3.11–3.14；wheel 必须同时匹配 Python ABI、操作系统和 CPU 架构。

各版本的构建、测试及产物记录见 [版本变更记录](../CHANGELOG.md)。V8 版本独立固定为 15.0.245.19。

### 验证 1.2.0 本地候选版

本地 macOS arm64 CPython 3.11 产物的安装方法见 [README](../README.md#安装)。有一项异常消息测试失败，详见[本地验证记录](runtime_1_2_0_report.md)。跨平台验证仍待完成。

### 安装 1.1.0 稳定版

在 [GitHub Releases](https://github.com/pakeli/iv8-runtime/releases/tag/v1.1.0) 选择 1.1.0，下载与操作系统、CPU 架构和 CPython 版本匹配的 wheel。文件名中的 cp311、cp312、cp313、cp314 分别表示 CPython 3.11、3.12、3.13、3.14。macOS 选择 arm64，Windows 选择 win_amd64，Linux 选择 manylinux x86_64。可用同一发布页的 SHA256SUMS 校验文件。

在下载目录中打开终端，先激活目标虚拟环境。pip 会在本地目录中选择兼容的 wheel。

```bash
python -V
python -m pip install --no-index --find-links=. liv8==1.1.0
```

检查实际加载的安装包：

```python
import liv8

print(liv8.__file__)
print(liv8.__version__)
print(liv8._v8_linked)
print(liv8._v8_version)
assert liv8._v8_linked, "请安装链接 V8 的构建"
```

不同源码修订必须使用不同包版本；历史 `iv8 0.0.1` 曾重复使用版本号，排查这些旧产物时还需核对日期和 SHA-256。V8-free 构建可以导入模块，但创建 `Page` 或 `JSContext` 会报运行时不可用。

### 从源码构建

源码构建需要 C++20 编译工具链、Python 开发环境，以及匹配当前平台和固定版本的 V8 SDK。V8 SDK 通常位于 `data/v8/`；构建和环境准备详见 [开发环境说明](dev_setup.md)。

已有 V8 SDK 和构建依赖时，macOS Python 3.11 可显式构建 V8 版 wheel：

```bash
MACOSX_DEPLOYMENT_TARGET=11.0 python -m pip wheel . \
  --no-build-isolation --no-deps \
  --config-settings=cmake.define.IV8_LINK_V8=ON \
  --wheel-dir dist
```

## 快速开始

以下 Python 示例均可独立运行，前提是已安装 V8 版 liv8。

```python
import liv8

html = '<html><body><div id="message">你好 liv8</div></body></html>'

with liv8.Page(mode="debug") as page:
    page.load(html, "https://example.test/")
    text = page.eval("document.querySelector('#message').textContent")
    print(text)  # 你好 liv8
    page.eval("document.cookie")
```

`load()` 接收 HTML 文本和基础 URL。基础 URL 用于设置 `location`、解析相对资源地址等，不会发起网络请求。

`with` 结束时自动释放 Page。不要在退出之后继续使用它，或使用从该 Page 返回的旧 `JSValue`。

## API 日志模式

```python
import liv8

page = liv8.Page(mode="debug")  # 记录并输出 API 日志
page.dispose()

page = liv8.Page()              # 默认 mode="prod"
page.dispose()
```

仅接受 `"debug"` 和 `"prod"`，模式在构造时确定，并跨多次 `load()` 保持。`mode` 是关键字参数；`None` 不是有效模式。

debug 在每次 `load()`、`eval()` 和事件循环执行方法结束后输出日志；脚本失败时，已捕获的访问记录仍会输出，原异常继续传播。首次 `load()` 之前的 `eval()` 也受该模式控制。

1.2.0 起，debug 每批最多收集 16,384 条同步记录，同步和异步日志的载荷预算各为 8 MiB。超限时整条舍弃并提示丢弃数量，已保留记录继续显示完整值。日志预算不限制 JavaScript 堆和进程总内存。

例如，执行 `page.eval("document.cookie")` 读取空 Cookie 时会得到以下两行日志。

```text
[<eval>:1:1] GET window.document -> <HTMLDocument>
[<eval>:1:10] GET document.cookie -> ""
```

从 1.0.8 开始，debug 日志在操作前显示 `[脚本名:行号:列号]`。行号和列号都从 1 开始，列号按 UTF-16 码元计算。建议调用 `page.eval()` 时传入 `name="main.js"`。V8 无法提供可靠位置时显示 `[unknown]`。

普通访问保持单行。确认缺失的读取、只读或被拒绝的写入、同步调用异常、Promise 拒绝和异步回调异常，最多展示 5 层用户调用栈。值为 `undefined` 本身不会触发展开。同批次重复访问保留每条操作，只折叠相同的调用栈。以下示例连续两次读取同一个缺失字段。

```python
import liv8

with liv8.Page(mode="debug") as page:
    page.eval(
        "function read() { return navigator.missing; }\nfor(let i=0;i<2;++i) read();",
        name="main.js",
    )
```

```text
[main.js:1:19] GET window.navigator -> <Navigator>
[main.js:1:36] GET navigator.missing -> undefined
    at read (main.js:1:36)
    at <anonymous> (main.js:2:22)
[main.js:1:19] GET window.navigator -> <Navigator>
[main.js:1:36] GET navigator.missing -> undefined
```

调用位置来自实际执行的脚本。压缩后的脚本显示压缩后的列号，不会自动解析 source map。内联脚本使用页面 URL 和内联序号。日志可能包含完整脚本 URL，分享前请检查敏感信息。详见 [MON-A5 调用位置与性能验证](mon_a5_access_locations.md)。

日志显示 liv8 当前给出的值。读取不存在的属性返回 `undefined`；调用一个不存在的方法仍按 JavaScript 规则抛错。对象使用安全的类型摘要，字符串、数字等按值输出，不会为了展开对象而额外执行用户 getter。

从 1.0.6 开始，调试日志可区分内置符号、自定义符号和同名字符串。以下示例展示在已缓存对象上读取符号和尝试修改只读属性的输出。

```text
[setup.js:1:13] GET window.navigator -> <Navigator>
[symbols.js:1:4] GET navigator[Symbol.iterator] -> undefined
    at <anonymous> (symbols.js:1:4)
[symbols.js:2:4] GET navigator[Symbol("Symbol.iterator")] -> undefined
    at <anonymous> (symbols.js:2:4)
[symbols.js:3:4] GET navigator["Symbol.iterator"] -> undefined
    at <anonymous> (symbols.js:3:4)
[symbols.js:4:15] SET_ATTEMPT navigator.userAgent = "new" [read-only]
    at <anonymous> (symbols.js:4:15)
```

`SET_ATTEMPT` 表示捕获到写入尝试。严格模式下原有异常仍会抛出，普通模式下原有只读值保持不变。代理转发赋值返回 `false` 时可能显示 `[rejected]`。对未安装拦截器的普通原型和用户对象的直接写入仍可能无法观测。参见 [MON-A3 验证报告](mon_a3_protocols_and_attempts.md)。

prod 关闭 API 日志，但不会禁用独立的 `console`、watch 或异步错误收集。API 日志写入标准输出；`console.log()` 等走 Python 的 `iv8.console` logger，两者不是同一通道。
需要显示 `console.log()` 的 INFO 级消息时，可在宿主程序中通过 Python 的 `logging.basicConfig(level=logging.INFO)` 等方式配置日志。

仅 debug 为 `Function.prototype.toString`、`Object.prototype.toString` 和 `Object.prototype.hasOwnProperty` 安装监控 Proxy。prod 保留原始 V8 函数；debug 的 Proxy 可被 Inspector 识别。

`load(mode=...)` 已移除。旧的 `start_access_trace`、`stop_access_trace`、`read_access_trace`、`access_trace_report` 也不再提供。

## 执行纯 JavaScript

不需要浏览器对象时使用 `JSContext`：

```python
import liv8

with liv8.JSContext() as context:
    context.eval("globalThis.count = 40")
    print(context.eval("count + 2"))           # 42
    print(context.eval("typeof document"))    # undefined
    print(context.eval("[1, 2, 3]", to_py=True))  # [1, 2, 3]
```

同一上下文中的多次 `eval()` 共享 JS 状态；不同上下文相互隔离。同一 `Page` 或 `JSContext` 的重叠执行会被拒绝，调用者会收到 `JSContextBusyError`。

## 加载网页脚本和资源

`Page.load()` 的签名是：

```text
load(html, base_url, scripts=None, resources=None)
```

HTML 中的内联和外部经典脚本按文档顺序执行，之后执行 `scripts` 提供的脚本。`resources` 是绝对 URL 到 JS 源码的映射，`scripts` 是包含 `name`、`code` 的字典列表。

```python
import liv8

html = (
    '<script>globalThis.order = ["inline"]</script>'
    '<script src="/main.js"></script>'
)

with liv8.Page() as page:
    page.load(
        html,
        "https://example.test/base/",
        resources={
            "https://example.test/main.js": 'order.push("resource")',
        },
        scripts=[{"name": "host.js", "code": 'order.push("host")'}],
    )
    print(page.eval("order", to_py=True))  # ['inline', 'resource', 'host']
```

外部脚本缺少对应资源时会抛出错误，不会自动下载。当前加载器不执行 module、importmap 等非经典脚本；动态插入 `<script>` 也不会自动启动脚本加载。

自 1.2.0 起，原生环境安装失败会释放当前 Page，需要重新创建。环境安装完成后发生的脚本错误仍保留页面，便于继续排查。

再次 `load()` 会创建新的页面执行状态，清除原 JS 全局变量、重置虚拟时钟和 History，并使旧 `JSValue` 失效。Cookie、Web Storage 等 Page 级内存状态可保留；不要把 `load()` 当作清空整个 Page 的方法，需要彻底隔离时创建新的 Page。

## 读取结果与处理 JSValue

基本类型直接转换到 Python：

| JavaScript 值 | Python 值 |
|---|---|
| `undefined` | `liv8.JSUndefined` 单例 |
| `null` | `None` |
| boolean、number、string | `bool`、`int/float`、`str` |
| BigInt | Python `int` |
| 数组、对象、函数等复杂值，默认模式 | 上下文绑定的 `JSValue` |

```python
import liv8

with liv8.JSContext() as context:
    assert context.eval("undefined") is liv8.JSUndefined
    assert context.eval("null") is None

    value = context.eval("({items: [1, 2], ok: true})")
    print(value.type_name)      # Object
    print(value.context_alive)  # True
    print(value.to_py())        # {'items': [1, 2], 'ok': True}
```

`to_py=True` 或 `JSValue.to_py()` 适合把普通数据结构递归转换为 `list/dict`。转换会读取属性，可能执行 getter；函数、Promise 等不支持的值、循环引用或过深结构会导致 `JSConversionError`。对 DOM、插件集合等对象，先在 JS 中选择需要的字段，再转换为 Python 数据。

直接执行 `print(page.eval("Function.prototype.toString"))` 打印的是 Python `JSValue` 包装对象，当前不会显示 Chrome 控制台的函数预览。查看源码字符串应在 JS 中完成转换：

```python
import liv8

with liv8.Page() as page:
    print(page.eval("Function.prototype.toString.toString()"))
    print(page.eval("Object.prototype.toString.toString()"))
    # 两行均为 function toString() { [native code] }
```

## 配置环境与插件集合

`environment` 可以只提供需要修改的字段，其余使用默认值。可采用平铺键，或 `navigator/screen/window` 三个嵌套分组，但不能混用两种格式。未知字段或类型错误会在创建原生 Page 前失败。

```python
import liv8

environment = {
    "navigator": {
        "language": "zh-CN",
        "languages": ["zh-CN", "en-US"],
        "pdfViewerEnabled": True,
    },
    "screen": {"width": 1512, "height": 982},
}

with liv8.Page(environment=environment) as page:
    print(page.eval("navigator.language"))    # zh-CN
    print(page.eval("screen.width"))          # 1512
    print(page.eval("navigator.plugins.length"))    # 5
    print(page.eval("navigator.mimeTypes.length"))  # 2
```

`Page.get_default_environment()` 返回平铺配置的新副本，`Page.get_defaults()` 返回嵌套配置的新副本。环境值不会自动读取当前电脑或 Chrome 的信息；默认 UA 与 platform 仍包含 `iv8`；Python 包名迁移不改变浏览器环境身份字段。

默认 `pdfViewerEnabled=False` 时，`navigator.plugins` 和 `navigator.mimeTypes` 是空的原生集合。设置为 True 后，提供浏览器参考中的五个 PDF 插件和两个 MIME 类型：

```python
import liv8

with liv8.Page(environment={"pdfViewerEnabled": True}) as page:
    plugins = page.eval("""
        Array.from(navigator.plugins, plugin => ({
            name: plugin.name,
            mimeTypes: Array.from(plugin, mime => mime.type)
        }))
    """, to_py=True)
    print(plugins[0])
    # {'name': 'PDF Viewer', 'mimeTypes': ['application/pdf', 'text/pdf']}
```

集合支持索引、`item()`、`namedItem()` 和迭代。`Plugin` 等接口不能通过 `new Plugin()` 直接创建实例，这与浏览器一致。`refresh(true)` 返回 `undefined` 并记录重载意图，不实际重载页面。

## 推进 Promise 和定时器

任务不会在后台自动执行。选择合适的推进方法：

| 方法 | 行为 |
|---|---|
| `run_jobs()` | 排空微任务，包括 Promise 回调、queueMicrotask、MutationObserver 和 FileReader 完成回调 |
| `run_timers()` | 按顺序执行当前定时器，每个执行一次；不真实等待 delay，也不自动排空微任务 |
| `run_animation_frame()` | 执行一轮动画帧回调 |
| `run_idle_callbacks()` | 执行一轮 idle 回调 |
| `tick()` | 先处理微任务，再执行至多一个到期定时器任务，或一轮可运行的动画帧／idle 回调；不推进虚拟时钟 |
| `advance(ms, max_steps=...)` | 推进指定虚拟时间，处理该窗口内任务及其微任务 |
| `run_until_idle(max_steps=...)` | 自动推进虚拟时钟，直到队列空或达到步数预算 |

`max_steps` 是关键字参数。`tick()` 的布尔值表示是否推进了一个定时器任务或一轮 frame/idle 回调，返回 False 时仍可能已处理微任务。`advance()` 和 `run_until_idle()` 返回 False 表示预算内未完成目标，循环定时器可能一直使队列非空。

```python
import liv8

with liv8.Page() as page:
    page.eval("""
        globalThis.results = [];
        Promise.resolve().then(() => results.push("job"));
        setTimeout(() => results.push("timer"), 10);
    """)
    page.run_jobs()
    print(page.eval("results", to_py=True))  # ['job']
    assert page.advance(10, max_steps=100)
    print(page.eval("results", to_py=True))  # ['job', 'timer']
    assert page.run_until_idle(max_steps=100)
```

`max_steps` 限制的是调度轮次，不是 JS 执行超时，不能中断单个死循环或无限微任务链。处理未知脚本时，应使用独立进程及外部超时／资源控制；Isolate 隔离不等于操作系统进程隔离，liv8 不提供硬 CPU、内存配额。

## 使用 Cookie 和本地存储

```python
import liv8

with liv8.Page() as page:
    page.load("<html></html>", "https://example.test/")
    page.eval("document.cookie = 'session=demo'; localStorage.setItem('theme', 'dark')")
    print(page.eval("document.cookie"))               # session=demo
    print(page.eval("localStorage.getItem('theme')"))  # dark
```

这些数据存放在 Page 的内存中，没有磁盘持久化，也不与其他 Page 共享。当前 Web Storage 没有完整的 origin 隔离；Cookie 的 domain、path、secure、SameSite 等也不具备完整浏览器过滤语义，不会自动加入 HTTP 请求。

## 使用摘要计算

在安全上下文中可以使用 `crypto.subtle.digest()`。该方法返回 Promise，仍需推进微任务取得结果：

```python
import liv8

with liv8.Page() as page:
    page.load("<html></html>", "https://example.test/")
    page.eval("""
        globalThis.digestHex = null;
        crypto.subtle.digest("SHA-256", new TextEncoder().encode("abc"))
          .then(buffer => {
            digestHex = Array.from(new Uint8Array(buffer),
              byte => byte.toString(16).padStart(2, "0")).join("");
          });
    """)
    page.run_jobs()
    print(page.eval("digestHex"))
    # ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad
```

当前支持 SHA-1、SHA-256、SHA-384、SHA-512。其他 SubtleCrypto 操作虽有接口形态，但执行仍明确不支持，不能用来生成真实密钥、签名或密文。

## 异常与调试

同步编译和执行错误通过 `liv8.JSError` 返回，保留错误名、消息、脚本来源以及可用的位置和堆栈信息：

```python
import liv8

with liv8.Page(mode="debug") as page:
    try:
        page.eval("throw new TypeError('demo error')", name="example.js")
    except liv8.JSError as error:
        print(error.name, error.message)
        print(error.resource_name, error.line, error.column)
        print(error.stack)
```

从 1.0.7 开始，`mode="debug"` 会显示宿主调用或属性读取返回的 Promise 状态。下面的 `#6` 是原始访问序号，用来关联跨批次的结果。实际序号随脚本变化。

```text
[tasks.js:1:1] GET window.scheduler -> <Scheduler>
[tasks.js:1:11] CALL scheduler.postTask(<Function>, <Object>) -> <Promise #6 pending>
[tasks.js:1:11] PROMISE #6 scheduler.postTask fulfilled -> 17
[timer.js:1:1] GET window.setTimeout -> <Function>
[timer.js:1:1] CALL window.setTimeout(<Function>, 0) -> 2
[timer.js:1:20] ASYNC_ERROR timer !! TypeError: boom
    at <anonymous> (timer.js:1:26)
```

Promise 结果行保留原始 API 调用位置，拒绝时尽量展示实际错误栈。定时器异常行显示抛出位置，其下的栈帧可指向创建错误对象的位置。仍需显式调用 `advance()`、`run_jobs()` 等方法推进任务。调试日志在每批输出时检查状态，不记录精确的结算时间。`[unhandled]` 表示当时尚无处理器，后续添加处理器不会撤回已经打印的日志。跨批次仅保留弱引用，回收或容量限制导致的观测丢失会显示警告。详细范围见 [MON-A4 验证报告](mon_a4_async_monitoring.md)。

如果需要在 Python 中读取异步异常，可以单独启用错误收集。这个缓冲区与调试日志分开管理。

```python
import liv8

with liv8.Page() as page:
    page.capture_async_errors()
    page.eval(
        'setTimeout(() => { throw new Error("timer failed"); }, 0)',
        name="async-demo.js",
    )
    page.advance(0)
    report = page.read_async_errors()
    print(report["errors"][0]["message"])  # timer failed
```

高级调试可以在存活的 Page 上调用 `page.devtools_url()`，取得连接 V8 Inspector 的本地 WebSocket 地址。它提供基础 CDP 接入，未调用时不会启动本地调试服务；调试期间需要保持 Page 存活。独立 watch 通道和离线场景回放工具见 [运行时能力索引](runtime_surface.md) 与 [离线场景说明](offline_scenarios.md)。

## 当前能力边界

XHR 已具备原生接口、参数日志和占位返回值：`open()`、`setRequestHeader()`、`send()`、`abort()` 返回 `undefined`，不会发送 HTTP 请求，`readyState`、`status` 保持 0，也不会自动生成传输事件。`getResponseHeader()` 返回 `null`，`getAllResponseHeaders()` 返回空字符串。

`fetch`、Worker、窗口打开和样式计算等部分入口虽存在，但相关执行能力尚不支持。HTTP／WebSocket 传输、完整 Canvas／WebGL、布局、跨文档导航和 JS→Python 回调尚未提供。`Headers`、`Request`、`Response`、`FormData`、`XMLSerializer` 等接口也仍有缺口。

DOM 查询、HTML 解析、Cookie、URL、表单等都有各自的实现范围。例如选择器不支持完整的伪类／伪元素语义，`DOMParser` 当前只处理 HTML。遇到行为差异时，应按对应功能文档核对，而不是仅凭 `typeof` 判断功能是否完整。

## 进一步阅读

- [当前状态](current_status.md)：最新实现、本地验证与跨平台发布状态。
- [运行时能力索引](runtime_surface.md)：Python 和 JS 两侧接口及边界。
- [日志使用流程](host_access_trace_workflow.md)：API 操作、返回值与输出规则。
- [构造时设置日志模式](page_constructor_mode.md) 与 [仅 debug 安装 toString 监控](debug_only_to_string.md)。
- [原生插件集合](plugin_collections.md)：PDF 开关、对象关系、查找和生命周期。
- [Crypto 摘要](bom_10_digest.md) 与 [虚拟文件系统](bom_10_storage.md)。
- [架构说明](architecture.md) 与 [JSContext API 契约](api_contract.md)。
