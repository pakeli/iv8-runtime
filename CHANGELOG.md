# 版本变更记录

按版本记录用户可见的修改、验证结果和对应产物，最新版本在前。

从 2026-12-02 起，修改 iv8 代码后重新编译，必须先递增
`pyproject.toml` 中的包版本号，再更新本文件（历史增量演进为 `0.0.1 → 0.0.2 → 0.0.3`；
2026-12-11 起将提交基线升级为 `1.0.0`，后续主线 A 改动从 `1.0.1` 起递增）。构建前标明待验证，测试和安装后补齐实际结果。
包版本与 V8 引擎版本独立。详细执行规则见 [AGENTS.md](AGENTS.md#package-versions-and-changelog)。

## 1.2.1 — 2026-12-13 稳定版

[下载与校验文件](https://github.com/pakeli/iv8-runtime/releases/tag/v1.2.1) · [发布说明](docs/release_notes_v1.2.1.md) · [12 组构建、运行编号、文件名和 SHA-256](docs/release_1_2_1.md)

- 包含 1.2.0 的 Page 初始化检查、原生构造器分派、调试日志预算和独立事件循环。修复初始化失败时 Python RuntimeError 丢失具体原因的问题。原有 JavaScript 异常保留名称、消息和堆栈。
- 调试日志每批最多保留 16,384 条同步记录，同步和异步文本载荷各限 8 MiB。超限会报告丢弃数量，进程总内存仍取决于工作负载。
- 构建提交 `64a061ac2258da0d443558b2e855d8ca0bad5ed3`，树 `829acfd1d34ad327a78bb6885aaf789a8a05d557`。[源码清单](data/release-1.2.1-2026-12-13/1.2.1/source-manifest.json)包含 210 项构建输入。V8 仍为 15.0.245.19。
- 12 组专项各通过 1,583 项。macOS arm64 和 Linux x86-64 全量各通过 3,958 项、跳过 2 项，Windows x64 各通过 3,956 项、跳过 4 项。原失败用例、16 组常规 CI 和 Linux V8 检查通过。
- 在 macOS CPython 3.11–3.14 独立虚拟环境和 Linux、Windows CI 临时环境安装验证，未覆盖原有安装。见[本地验证清单](data/release-1.2.1-2026-12-13/1.2.1/verification.json)和[3.11 安装收据](data/release-1.2.1-2026-12-13/1.2.1/macos/cp311/pip-install.json)。

## 1.2.0 — 2026-12-13 Page 初始化、调试日志和事件循环

本地构建一次。macOS arm64 CPython 3.11.18 原有专项 1,523 项通过，全量 3,957 项通过、2 项跳过、1 项失败。新增故障用例发现私有调试初始化拒绝缺少必需方法的环境时，Python RuntimeError 丢失具体消息。保留 1.1.0 稳定版，其他平台和 ABI 未验证。

- 基线提交 `b4909d6658364365ae7552a7b55bbc4e4d39fc15` 加[本地源码清单](data/local-1.2.0-2026-12-13/source-manifest.json)。`liv8-1.2.0-cp311-cp311-macosx_11_0_arm64.whl` 的 SHA-256 为 `8e4139d93061643a17b2a3987ab04934db35cd0a3ef3b3e3a97ec727d1c974df`。
- 仅安装到 `data/local-1.2.0-2026-12-13/venv`，核对了元数据、安装版本和 RECORD。见[独立环境安装收据](data/local-1.2.0-2026-12-13/installation.json)。原有环境未替换。

- 初始化按阶段检查返回值，传播 V8 异常并在失败时清理新上下文。集中维护原生构造器策略，避免未知分派回退成 DocumentFragment。
- debug 每批最多 16,384 条同步记录，同步与异步文本载荷各有 8 MiB 预算。超限时报告丢弃数，不改脚本返回值、异常和常规输出。此限制只针对日志。
- 将计时器、动画帧和空闲回调调度移入 Page 专用事件循环，按依赖顺序拆分环境安装。保留显式推进、重载规则和现有 Python 接口。
- [变更范围](docs/runtime_1_2_0.md) · [本地验证记录](docs/runtime_1_2_0_report.md)

## 1.1.0 — 2026-12-12 稳定版

状态：稳定版 12 组构建与验证通过。[正式发布及下载](https://github.com/pakeli/iv8-runtime/releases/tag/v1.1.0) · [发布说明](docs/release_notes_v1.1.0.md) · [各平台完整文件名、SHA-256 和验证记录](docs/release_1_1_0.md)。

- 将冻结的 V8 15.0.245.19 运行时及 MON-A1 至 MON-A5 监控功能提升为稳定版。更新包描述和稳定状态，保留 Python、C++ 和 V8 源码版本。
- 支持 CPython 3.11–3.14 的 macOS arm64、Windows x64 和 Linux x86-64。Page 是离线浏览器环境子集，网络传输、完整渲染和完整异步父栈不在范围内。
- 固定 5 个 Chrome 对照脚本的 LF 换行。正式发布从同一构建提交收集全部验收过的 wheel，避免标签触发重复上传。
- 构建提交 `d1470923e5ecca4beae6d43d7459ebca89341483`，树 `7baf5da605e071c64e8a8a7b15e2db55891a17db`。207 项构建输入中只有包元数据与冻结候选版不同。V8 版本固定为 15.0.245.19。
- 每组专项均通过 1523 项。macOS arm64 与 Linux x86-64 各组全量 3898 通过、2 跳过，Windows x64 各组全量 3896 通过、4 跳过。16 组常规 CI 和 Linux V8 检查通过。审计了所有 wheel 的 RECORD、许可证、ABI 和原生架构。
- macOS 安装在独立的 CPython 3.11–3.14 环境，未覆盖现有安装。Linux、Windows 在 CI 临时环境中分别安装验证。本地[源码清单](data/release-1.1.0-2026-12-12/1.1.0/source-manifest.json)和[验证清单](data/release-1.1.0-2026-12-12/1.1.0/verification.json)关联各平台安装收据、运行及产物编号。

## 1.0.8 — 2026-12-12 MON-A5 源码定位和重点操作调用栈

状态：2026-12-12 功能冻结候选版 12 组验证通过。macOS 本地和 Linux 使用 17d8422，Windows 使用仅修正检出换行的 b3595be。207 项构建输入完全相同。各组发布专项 1523 通过，macOS 和 Linux 各组全量 3898 通过、2 跳过，Windows 各组 3896 通过、4 跳过。详见[候选版审查及产物记录](docs/release_1_0_8_freeze.md)。

- 调试日志前置脚本名、行号和列号。通过 V8 原生帧识别用户代码，过滤运行时脚本，无法可靠定位时显示 `[unknown]`。
- 确认缺失的读取、写入尝试、同步调用异常、Promise 拒绝和异步异常最多展开 5 层用户帧。同批次仅折叠重复栈，保留操作及其原始顺序。
- Promise 结算沿用发起位置，失败时优先显示可用的错误栈。没有新增配置、Inspector 依赖或完整异步父链追踪。
- Chrome 158 对照中的三个列号和用户调用链一致。专项 **25 passed**，聚焦 **1630 passed, 1 skipped**，移动审计 **83 passed**，全量离线 **3898 passed, 2 skipped**。两个跳过项仅适用于未链接 V8 的构建。每 1 万次重复读取，debug 普通访问中位耗时增加 6.676 毫秒，缺失读取增加 11.060 毫秒。详见[验证报告](docs/mon_a5_access_locations.md)。
- 基于提交 `9ce7b954c814b8199fee1e64d664a9e0fe893962` 和[源码清单](data/mon-a5-2026-12-12/source-manifest.json)。207 项构建输入中 10 项变更。已安装到 `data/mon-a5-2026-12-12/venv` 并逐文件核对 14 个包内文件。[安装收据](data/mon-a5-2026-12-12/installation.json)和[验证清单](data/mon-a5-2026-12-12/verification-manifest.json)均保留。
- [`liv8-1.0.8-cp311-cp311-macosx_11_0_arm64.whl`](data/mon-a5-2026-12-12/dist/liv8-1.0.8-cp311-cp311-macosx_11_0_arm64.whl)，SHA-256 `ac0fb6a49555f110284841123693cf3088892d5b158a68f96586f3d8fad649f8`。

## 1.0.7 — 2026-12-12 MON-A4 异步异常和 Promise 结果监控

状态：macOS arm64 / CPython 3.11.18 构建及独立安装验证通过。其他平台及 ABI 的发布验证待完成。

- 在调试模式记录宿主 API 返回的 Promise 初始状态，用原访问序号关联后续成功或拒绝结果。只观察已有执行批次，不注册 Promise 处理器，不主动推动任务队列。
- 记录异步回调失败和批次结束时仍未处理的拒绝。保留现有 `capture_async_errors()` 开关及读取语义，独立限制诊断队列，页面重载和销毁时释放句柄。
- 跨批次只保留弱引用。已回收的 Promise 无法补记，未观测任意用户 Promise 链或精确结算时刻。
- MON-A4 专项 **32 passed**，聚焦 **1158 passed, 1 skipped**，移动审计 **83 passed**，全量离线 **3873 passed, 2 skipped**。两个跳过项仅适用于未链接 V8 的构建。详见[边界与验证报告](docs/mon_a4_async_monitoring.md)。
- 基于 MON-A3 提交 `217d26e70d2de7a8c78b70c3517a9dac71bfa909` 和[源码清单](data/mon-a4-2026-12-12/source-manifest.json)。206 项构建输入中 15 项变更。安装在独立环境 `data/mon-a4-2026-12-12/venv`，已核对 14 个包内文件，保留[安装收据](data/mon-a4-2026-12-12/installation.json)及[验证清单](data/mon-a4-2026-12-12/verification-manifest.json)。
- [`liv8-1.0.7-cp311-cp311-macosx_11_0_arm64.whl`](data/mon-a4-2026-12-12/dist/liv8-1.0.7-cp311-cp311-macosx_11_0_arm64.whl)，SHA-256 `17252ee8f0fa07441c819b3003fdce01301a12d9046284e299cfb3622c47aef6`。

## 1.0.6 — 2026-12-12 MON-A3 符号协议、非法接收者和只读写入监控

状态：macOS arm64 / CPython 3.11.18 独立安装验证通过。其他平台及 ABI 的发布验证待完成。

- 继承 1.0.5 的调试监控改动。两个集合接口的 6 个原生绑定在 prod 和 debug 均按 Chrome 158 校正。新增符号协议、独立回调非法接收者和只读写入尝试的监控。
- 依据实际属性描述符识别无 setter 的访问器，补齐 NamedNodeMap 和被拒绝的代理赋值记录。区分只读写入尝试、赋值返回 false 和成功写入。
- 修正自定义 Symbol 名的重复转义，补齐 Symbol.species 和 Symbol.matchAll 身份识别。更新离线回归和三端发布聚焦列表。
- 普通对象和未安装拦截器的直接操作仍有观测边界，异步结算留给 MON-A4。
- 专项 **48 passed**，聚焦 **947 passed, 1 skipped**，移动审计 **83 passed**，全量离线 **3841 passed, 2 skipped**。两个跳过项仅适用于未链接 V8 的构建。详见 [MON-A3 边界与验证报告](docs/mon_a3_protocols_and_attempts.md)。
- 以本地标签 `v1.0.4`（`626f3fa787abd5a49989f2588107820a69b38a4c`）及[工作树源码清单](data/mon-a3-1.0.6-2026-12-12/source-manifest.json)为构建输入。205 项输入中 23 项变更。已核对独立环境 `data/mon-a3-1.0.6-2026-12-12/venv` 的 14 个安装文件，保留[安装收据](data/mon-a3-1.0.6-2026-12-12/installation.json)和[验证清单](data/mon-a3-1.0.6-2026-12-12/verification-manifest.json)。
- [`liv8-1.0.6-cp311-cp311-macosx_11_0_arm64.whl`](data/mon-a3-1.0.6-2026-12-12/dist/liv8-1.0.6-cp311-cp311-macosx_11_0_arm64.whl)，SHA-256 `abf02ef2fbf0c736fe63534e8e3332bcfb69a72307d0c9dcd21b1b8f1f37edda`。

## 1.0.5 — 2026-12-12 MON-A3 符号协议、非法接收者和只读写入尝试

状态：初版验证未通过，保留作对照，后续修复使用 1.0.6。回退基线为本地标签 v1.0.4，对应提交 626f3fa787abd5a49989f2588107820a69b38a4c。

- 为原生迭代协议、宿主返回值和缺失 Symbol 属性增加调试记录。区分内置符号、同名自定义符号及字符串。
- 补充独立回调拒绝非法接收者时的异常记录。根据 Chrome 158 对照校正 HTMLCollection 和 HTMLAllCollection 的 length getter、item 和 namedItem 函数形态及接收者检查。
- 新增只读写入尝试记录，由 V8 继续决定实际赋值结果。普通 JS 对象、未安装拦截器的直接写入以及异步结算不在本阶段范围内。
- 首轮聚焦 **884 passed, 15 failed, 1 skipped**，首轮全量 **3778 passed, 15 failed, 2 skipped**，新增监控用例另测 **30 passed, 10 failed**。失败涉及私有构造器测试替身、旧覆盖预期、只读访问器漏记和符号格式。未进行跨平台发布。
- macOS arm64 / CPython 3.11.18，liv8-1.0.5-cp311-cp311-macosx_11_0_arm64.whl，SHA-256 420a336943970b71fdf911ee7a65106737c1dcd6cb7b2fcc5c3c11dc831e1b0d。独立安装到 data/mon-a3-2026-12-12/venv。[源码清单](data/mon-a3-2026-12-12/source-manifest.json)、[安装收据](data/mon-a3-2026-12-12/installation.json)、[验证清单](data/mon-a3-2026-12-12/verification-manifest.json)。

## 1.0.4 — 2026-12-12 History 深层对象、错误原因和缓冲区

状态：macOS arm64 / CPython 3.11.18 独立安装验证通过。已固化为本地回退标签 `v1.0.4`，提交 `626f3fa787abd5a49989f2588107820a69b38a4c`，205 项输入与构建时一致。跨平台发布验证待完成。

- 使用显式栈遍历容器，保留结构化克隆原有的 512 层限制。History 的 debug 预处理独立执行，支持深层共享引用和循环的 `Error.cause`，并由 V8 校验最终的序列化结果。
- 保留 History 中可调整大小的缓冲区、视图的动态长度和共享关系。已分离的缓冲区按 V8 规则抛出 `DataCloneError`。
- debug 预处理设有 8192 层保护，以限制不断返回新对象的 getter。没有新增传输列表支持。
- 新增测试 **34 passed**，聚焦 **509 passed, 1 skipped**，移动审计 **83 passed**，全量 **3793 passed, 2 skipped**。120 万次读取，12 次强制回收后临时结构计数均为零。详见[修复范围和验证报告](docs/mon_a2_review_repairs.md)。
- 基于 `595171d072cc91b52b0a2043b9a705b74d4772ce` 和[工作树源码清单](data/review-repair-1.0.4-2026-12-12/source-manifest.json)。安装到独立环境 `data/review-repair-1.0.4-2026-12-12/venv`，已核对[安装收据](data/review-repair-1.0.4-2026-12-12/installation.json)和[验证清单](data/review-repair-1.0.4-2026-12-12/verification-manifest.json)。未覆盖既有环境。
- [`liv8-1.0.4-cp311-cp311-macosx_11_0_arm64.whl`](data/review-repair-1.0.4-2026-12-12/dist/liv8-1.0.4-cp311-cp311-macosx_11_0_arm64.whl)，SHA-256 `39ac6aa7a4507c189adeed3c375ec1bf957cff64023ea4391a24e0ca7bd09e0d`。

## 1.0.3 — 2026-12-12 MON-A2 审查修复与 M1 值转换

状态：macOS arm64 / CPython 3.11.18 本地验证通过。随后新增的 History 测试发现剩余差异，已转入 1.0.4。未进行跨平台发布验证。

- 修复 debug 下 History 序列化的字段选择、共享引用、访问器、Map / Set 和不可克隆对象处理。结构化克隆与 Python 转换保留访问器接收者，克隆使用自有数据属性，避免触发原型 setter。
- 修复 `navigator.vibrate` 数组重载和 `hasOwnProperty` 空接收者行为。临时结构的跟踪标记随 V8 弱引用回收。
- 保留 JS 字符串与键中的未配对代理码元。完整转换大整数和 BigInt，保持负零及非有限数语义。
- 保留现有单页面、无传输列表和有界克隆范围。未扩展浏览器 API 或 M1 公开接口。

- 新增测试 **26 passed**，聚焦 **501 passed, 1 skipped**，移动审计 **83 passed**，全量 **3785 passed, 2 skipped**。后续补充的 8 个 History 用例在本版 **3 failed, 5 passed**。
- Git 基线 `595171d072cc91b52b0a2043b9a705b74d4772ce`，另含[工作树源码清单](data/review-repair-2026-12-12/source-manifest.json)中的改动。独立环境 `data/review-repair-2026-12-12/venv`，[安装收据](data/review-repair-2026-12-12/installation.json)和[验证清单](data/review-repair-2026-12-12/verification-manifest.json)均保留。
- `liv8-1.0.3-cp311-cp311-macosx_11_0_arm64.whl`，SHA-256 `a6d30b4ac02ab4480f1c4c1d51a9fa655dcbd12457b4aa781e1588608aaa9cf6`。

## 1.0.2 — 2026-12-11 MON-A2 宿主返回数组与字典二次字段读取监控

状态：macOS arm64 / CPython 3.11.18 本地构建及独立安装验证通过（工作树候选）；跨平台发布验证待完成。

- 主线 A 第二阶段（`MON-A2`）：在 `Page(mode="debug")` 下补齐宿主 API 返回数组与纯字典结构（`navigator.languages`、`navigator.userAgentData.brands` / `toJSON()` / `getHighEntropyValues()`、`navigator.storage.estimate()`、`StorageBucket.prototype.estimate()`、`performance.toJSON()` / `timing.toJSON()` / `navigation.toJSON()` / `PerformanceEntry.prototype.toJSON()`、`performance.getEntries*()`、`PerformanceObserver.supportedEntryTypes` / `takeRecords()` / `PerformanceObserverEntryList.prototype.getEntries*()` / 回调选项、`navigator.getGamepads()`、`navigator.getInstalledRelatedApps()`、`MediaDevices.enumerateDevices()` / `getSupportedConstraints()`、`DOMRectReadOnly.prototype.toJSON()`、`MediaDeviceInfo.prototype.toJSON()`、`InputDeviceInfo.prototype.getCapabilities()`、`MediaKeySystemAccess.prototype.getConfiguration()`、`MediaCapabilities` 结果、`LockManager.query()` 快照、`HTMLInputElement.validity` 及 DOM 快照 `NodeList` 数组）的二次字段/索引读取、缺失子属性 `undefined` 探测及存在性/结构查询追踪（`MutationObserver` 的 `records` 列表与 `MutationRecord.addedNodes` / `removedNodes` 保留既有静默普通数组契约）。
- `Page()` / `Page(mode="prod")` 保持直接返回 100% 原始 V8 `Array` 与 `Object`，零代理、零开销（经 V8 Inspector 校验无 `[[Handler]]` / `[[Target]]` 内部属性）；`mode="debug"` 下保留 `Array.isArray`、`Object.getPrototypeOf`、`Object.isFrozen` / `Object.freeze`、数据描述符、`===` 单例身份、`JSON.stringify`、`to_py=True` 转换、`structuredClone` / `postMessage` / `history.pushState` / `Blob` / `MutationObserver` 参数兼容性，并抑制宿主 C++ `Promise::Resolver::Resolve` 内部首次外层 `.then` 探测噪声（同时保留 `Object.prototype.then` / `Array.prototype.then` 用户 getter 归因）。详细边界见 [MON-A2 边界与验证记录](docs/mon_a2_returned_structure_tracing.md)。
- 针对性检查（16 模块）**318 passed**；`audit_move` 回归 **83 passed**；全量离线回归 **3759 passed, 2 skipped**。
- wheel：`liv8-1.0.2-cp311-cp311-macosx_11_0_arm64.whl`（位于 `data/mon-a2-2026-12-11/dist/`，`11,679,054` 字节），SHA-256：`94fc157545dda5fefdcaeb489623c2c62b439f4684c09d4e195cd3b05309d985`。
- [源码清单](data/mon-a2-2026-12-11/source-manifest.json)绑定已提交 Git 基线 `595171d072cc91b52b0a2043b9a705b74d4772ce`（`liv8 1.0.1`）及全部 205 个构建输入（其中 26 个构建输入相对 `1.0.1` 变更）；[独立安装收据](data/mon-a2-2026-12-11/installation.json)与[验证清单](data/mon-a2-2026-12-11/verification-manifest.json)记录独立环境 `/Users/lil/Desktop/iv8-runtime/data/mon-a2-2026-12-11/venv` 及 14 个包内文件逐字节校验。保留 `1.0.1`、`1.0.0`、`0.0.3`、`0.0.2`、`0.0.1` 历史产物，不修改用户既有 `iv8-test` 环境。

## 1.0.1 — 2026-12-11 MON-A1 存在性与结构查询监控补齐

状态：macOS arm64 / CPython 3.11.18 本地构建及独立安装验证通过（提交 `595171d072cc91b52b0a2043b9a705b74d4772ce`）；跨平台发布验证待完成。

- 主线 A 第一阶段（`MON-A1`）：在 `Page(mode="debug")` 下补齐实例级 `'prop' in target` 存在性检查追踪（输出 `HAS <target>.<prop> -> true/false`），覆盖 `HostObject`、`PluginArray` / `MimeTypeArray` / `Plugin`、`NamedNodeMap` / `DOMStringMap`、`HTMLCollection` / `HTMLAllCollection`、`Storage`（`localStorage` / `sessionStorage`）及 `CSSStyleDeclaration`，不额外触发用户 getter，并通过同指令位点透传标记消除属性赋值（`instance.x = 1`）触发的伪阳性 `has` 事件。
- 将显式属性存在性、描述符、枚举与属性定义/删除查询目标从单一 `HostObject` 扩展至 `window`、WebIDL `Interface.prototype` 与接口构造器、`Storage`、`HTMLCollection` / `HTMLAllCollection` 及已登记的原生返回对象（如 `MutationRecord`、`FileReader`）；纯用户普通 JS 对象与语言内置原型保持静默，用户 `Proxy` 不提前解包，且未命中直接原生对象（`seq == 0`）时不压入 `kRuntime` 作用域以免吞没下游 `Proxy` 陷阱事件。
- 在 `Page(mode="debug")` 初始化阶段统一安装显式结构查询与属性定义包装（新增 `Object.getOwnPropertyDescriptors`、`Object.getOwnPropertyNames`、`Object.getOwnPropertySymbols`、`Object.keys`、`Reflect.ownKeys`、`Object.defineProperty`、`Reflect.defineProperty`、`Reflect.deleteProperty` 接入 `AccessTrace`），确保用户首行缓存引用亦可被观测；`Page()` / `Page(mode="prod")` 保持原始 V8 内置函数零侵入（经 V8 Inspector 校验）。
- 修复 `CSSStyleDeclaration` 脚本监控钩子 `script_call_end` 中 `has` / `own_keys` / `get_own_property_descriptor` / `delete` 返回值摘要未写入 `return_summary` 的问题，并清理 `window_metadata_value` 中已不再调用的 `frameElement` 遗留分支。不改变浏览器运行时能力边界；原始 `'prop' in window` 与 `'prop' in Interface.prototype` 因 V8 15.0 `NamedPropertyQueryCallback` 无法区分顶层 `var`/`function` 声明与原型链只读检查而保持不挂载底层拦截器（详见 [MON-A1 边界与验证记录](docs/mon_a1_existence_and_structural_queries.md)）。
- 针对性检查（22 模块）**278 passed**；`audit_move` 回归 **83 passed**；全量离线回归 **3756 passed, 2 skipped**。
- wheel：`liv8-1.0.1-cp311-cp311-macosx_11_0_arm64.whl`（位于 `data/mon-a1-2026-12-11/dist/`，`11,670,664` 字节），SHA-256：`050d4ae9c9b055ff7a997df093c16baaaa5fa464ec44d3a7f1265ce2abaaef5e`。
- [源码清单](data/mon-a1-2026-12-11/source-manifest.json)绑定已提交 Git 基线 `d98974fbb6007b59104c4dbb780f5e5513b67cb0`（`liv8 1.0.0`）及全部 205 个构建输入（其中 15 个构建输入相对 `1.0.0` 变更）；[独立安装收据](data/mon-a1-2026-12-11/installation.json)与[验证清单](data/mon-a1-2026-12-11/verification-manifest.json)记录独立环境 `/Users/lil/Desktop/iv8-runtime/data/mon-a1-2026-12-11/venv` 及 14 个包内文件逐字节校验。保留 `1.0.0`、`0.0.3`、`0.0.2`、`0.0.1` 历史产物，不修改用户既有 `iv8-test` 环境。

## 1.0.0 — 2026-12-11 版本基线升级至 1.0.0

状态：macOS arm64 / CPython 3.11.18 本地构建及独立安装验证通过；其他平台/ABI 发布验证待完成。

- 按用户要求将当前提交源码的包版本基线升级为 `1.0.0`，并约定后续主线 A（监控显微镜优化）改动版本号为 `1.0.1`。
- 包含 `2026-12-06` `window.frameElement` 可配置原生 getter 修复及既有 `0.0.2`/`0.0.3` 运行时能力；除 `pyproject.toml` 版本元数据外，全部 204 个 C++/CMake/Python 运行时构建输入与 `0.0.3` 保持一致。不扩展子上下文或网络能力。
- 同步三端发布门禁聚焦测试列表（补入 `test_frame_element_descriptor.py`）、`.gitattributes` fixture 换行规则，以及 `README.md`、`docs/project_guide_zh.md`、`docs/runtime_surface.md` 当前版本与属性说明。
- 针对性检查 **97 passed**；`audit_move` 回归 **83 passed**；全量离线回归 **3751 passed, 2 skipped**。详细证据见 [修复与基线升级记录](docs/frame_element_descriptor.md#100-baseline-promotion--2026-12-11)。
- wheel：`liv8-1.0.0-cp311-cp311-macosx_11_0_arm64.whl`（位于 `data/liv8-1.0.0-2026-12-11/dist/`），
  SHA-256：`309d83c48387e1fbd00a5fb54e5009be7c8f79f83a66fd48e98e5f77c68f289a`。
- [源码清单](data/liv8-1.0.0-2026-12-11/source-manifest.json)绑定 Git 基线 `ccaa4ecc260ea9023f61f8ad429618a146ee8c05` 及全部 205 个构建输入；
  [独立安装收据](data/liv8-1.0.0-2026-12-11/installation.json)记录独立环境 `/Users/lil/Desktop/iv8-runtime/data/liv8-1.0.0-2026-12-11/venv` 与 14 个包内文件逐字节校验。
- 保留 `0.0.3`、`0.0.2`、`0.0.1` 历史 wheel 与验证记录，不覆盖既有用户环境。

## 0.0.3 — 2026-12-06 Window.frameElement 属性描述符修复

状态：macOS arm64 / CPython 3.11.18 独立安装验证通过；其他平台/ABI 发布验证待完成。

- 将已有的 `window.frameElement` 改为可配置、可枚举的原生 getter，
  匹配 Chrome 158 的属性描述符、函数形状及接收者检查。
- 保留单顶层上下文返回 `null` 的边界；不新增 iframe 上下文或网络能力。
- 修正普通脚本 `Object.defineProperty(window, 'frameElement', ...)` 意外抛错的问题。
- 详细参照、测试、构建与独立安装证据见
  [修复记录](docs/frame_element_descriptor.md)。本次不覆盖既有测试环境。
- 针对性 **26 passed**；全量 **3751 passed, 2 skipped**。修复前同一新增检查为
  **3 failed, 1 passed**。初次使用外部测试解释器的完整运行有一项隔离子进程导入失败，
  已改用候选环境自身解释器复验；无需修改测试或重新构建。
- wheel：`liv8-0.0.3-cp311-cp311-macosx_11_0_arm64.whl`，
  SHA-256：`6628f5a2542051df4a5189eb9dc28a2bdb773e3ea8308a6418acdbc3de2dbd4d`。
- [源码清单](data/frame-element-2026-12-06/source-manifest.json)绑定 Git 基线及全部 205 个构建输入；
  [独立安装收据](data/frame-element-2026-12-06/installation.json)核对 14 个包内文件。

## 0.0.2 — 2026-12-03 Python 包名迁移为 liv8

2026-12-08 原版 Windows x64 / CPython 3.11、3.12 wheel **构建、安装与产物核验通过**。
运行时使用已提交的 `ccaa4ecc260ea9023f61f8ad429618a146ee8c05`；205 个构建输入
与既有 0.0.2 清单一致，保持版本 0.0.2，未包含 0.0.3 frameElement 修复。
两个 ABI 各自：针对性 **52 passed, 1 skipped**，发布检查 **1372 passed**，
全量 **3745 passed, 4 skipped**。run [47974681734](https://github.com/pakeli/iv8-runtime/actions/runs/47974681734)，
独立构建驱动提交 `469374e1a55c53280f463c4774875a1e529a899a`。

- cp311 wheel SHA-256：`9ee21774facb40690670a0342953ebef35b88722a75cabafe0a25ab2f72cd373`。
- cp312 wheel SHA-256：`1e47d9e7b6d188ad67fb83f3950daac0f7848a7cc35446756fa9f3874611e555`。
- 产物：`data/windows-cp311-cp312-2026-12-08/dist/`；旧 wheel 保留。
- [源码/提交清单](data/windows-cp311-cp312-2026-12-08/build-source.json)、
  [安装收据](data/windows-cp311-cp312-2026-12-08/installation.json)、
  [详细报告](docs/liv8_windows_cp311.md#2026-12-08--windows-python-311312-重建)。
  安装仅发生在临时 Windows runner，无用户环境替换；其他发布矩阵不在本次范围内。

状态：macOS arm64 / CPython 3.11.18 本地构建及独立安装验证通过；跨平台发布验证待完成。

2026-12-05 提交前复核：205 个构建输入仍与本版源码清单一致，复用既有 wheel，
没有重新编译或安装。针对性 **250 passed**；全量 **3747 passed, 2 skipped**；
move audit **83 passed**。详见[复核记录](docs/liv8_package_rename.md#提交-master-前复核--2026-12-05)。

2026-12-03 追加 Windows x64 / CPython 3.11.9 构建：**构建、安装和产物核验通过**。
全部 205 个构建输入与本版 macOS 产物的源码清单一致，沿用 `0.0.2`。
针对性检查 **52 passed, 1 skipped**；发布检查 **1372 passed**；全量 **3745 passed, 4 skipped**。

- Windows wheel：`liv8-0.0.2-cp311-cp311-win_amd64.whl`，位于 `data/windows-cp311-2026-12-03/dist/`。
- SHA-256：`78ff3f57516b00876c922b541bcc09d3ce637f04b4cc8b57936c4bbb69b1a992`。
- 固定源码提交：`a36893f3165951b47b90da13c664d282da9a760a`；[源码/提交清单](data/windows-cp311-2026-12-03/build-source.json)。
- Actions run：[47080405918](https://github.com/pakeli/iv8-runtime/actions/runs/47080405918)；artifact `15706621536`。
- 安装目标：GitHub Windows runner 的 `C:\hostedtoolcache\windows\Python\3.11.9\x64`；
  [安装收据](data/windows-cp311-2026-12-03/installation.json)，临时 CI 环境无需旧包备份。
- 完整证据见 [Windows 构建报告](docs/liv8_windows_cp311.md)；其他 ABI/Linux 验证仍待完成。

- 发布包名和 Python 导入入口由 `iv8` 改为 `liv8`；调用方改用
  `import liv8` / `from liv8 import Page, JSContext`，不提供旧名兼容别名。
- 原生扩展及 V8/加密依赖许可证安装到 `liv8/`；异常翻译和 `JSUndefined`
  转换通过新包名解析，版本从 `liv8` 分发元数据读取。
- 同步测试、开发工具、CI 导入检查及当前使用文档；保留现有浏览器环境默认值、
  `iv8.console` logger、C++ 命名空间及历史构建证据。
- 运行时能力和未实现边界不变。本版包含工作区已有功能变更，源于历史
  `0.0.1` 当前安装基线；不会覆盖旧 wheel 或替换用户既有环境中的 `iv8`。
- 本地针对性检查：**52 passed, 1 skipped**；全量离线回归：**3747 passed, 2 skipped**。
- wheel：`liv8-0.0.2-cp311-cp311-macosx_11_0_arm64.whl`，位于 `data/liv8-rename-2026-12-03/dist/`；
  SHA-256：`c37845826abb23b28abe26fabdb24f15e62d8fd4ec7641acf52b1b815142dbb6`。
- Git 基线：`c1a2ec89fbae47f8b8aff194b9f9fc4976275e72`，含未提交变更；
  [源码/工作树清单](data/liv8-rename-2026-12-03/source-manifest.json) 和
  [最终验证清单](data/liv8-rename-2026-12-03/verification-manifest.json) 区分构建输入与验证记录。
- macOS 产物仅安装至新建测试环境 `data/liv8-rename-2026-12-03/venv`，无需旧包备份；
  [安装收据](data/liv8-rename-2026-12-03/installation.json) 记录版本、V8 和 14 个包内文件逐字节校验。
- 源码、产物、安装和验证详情见 [迁移报告](docs/liv8_package_rename.md)。

## 0.0.1 — 2026-12-02 当前安装基线

状态：macOS arm64 / Python 3.11.18 本地验证并安装；本次变更的跨平台发布验证待完成。

### 本次新增与修复

- 新增原生 `PerformanceObserver` 和 `PerformanceObserverEntryList`，修复 ISBNdb
  父页面、验证 iframe 初始化时因缺少构造器而中断的问题。
- 接入既有 `performance.mark/measure` 时间线，支持异步批次回调、buffered、
  takeRecords、disconnect、条目筛选与排序、回调异常记录、Page/代际隔离和 GC。
- 支持类型明确为 `mark/measure`。同一脚本回放已越过原中断点；验证 iframe
  随后停在缺少 `body.attachShadow`，父页面进入浏览器不支持分支。
- 详细范围与证据：[PerformanceObserver 修复记录](docs/performance_observer.md)。

### 已包含的近期变化

以下为本次构建继承的既有实现，并非本次新增：

- [原生 Plugin/MimeType 集合](docs/plugin_collections.md)：由 PDF 配置选择空集合或 PDF 插件集合。
- [仅 debug 模式安装 toString 监控](docs/debug_only_to_string.md)。
- [XHR NewTarget.prototype 重复读取修复](docs/xhr_new_target.md)。
- [日志显示实际返回值](docs/mode_output_values.md)，包括缺失属性的 undefined 和方法引用。
- 更早的能力及验证历史见 [当前状态](docs/current_status.md)；原始 M1 发布说明保留在
  [release_notes_v0.0.1.md](docs/release_notes_v0.0.1.md)。

### 验证与限制

- 本地针对性回归：**46 passed**。
- 本地全量回归：**3744 passed, 2 skipped**。
- 安装后：17 个 wheel 文件逐字节匹配；观察器回调、原有插件集合和 46 项针对性检查通过。
- iv8 尚未完成 Cloudflare 验证；Shadow DOM、iframe 子环境、Blob URL/Worker 和网络生命周期仍有缺口。

### 源码与构建

| 项目 | 记录 |
|---|---|
| Git 基线 | `c1a2ec89fbae47f8b8aff194b9f9fc4976275e72`，含未提交变更，不能仅用该提交标识本次实现 |
| 源码及验证清单 | `/Users/lil/Desktop/iv8-test/isbndb/reverse-records/verification-manifest.json` |
| V8 | `15.0.245.19` |
| wheel | `iv8-0.0.1-cp311-cp311-macosx_11_0_arm64.whl` |
| wheel 目录 | `data/isbndb-performance-observer-2026-12-02/dist/` |
| SHA-256 | `67b800cf3b08a10a58a655ec4a94192404aca2b234dc80ca8e02047668ad4ebd` |
| 安装时间 | `2026-12-02 23:35`，Asia/Shanghai |
| 安装环境 | `/Users/lil/miniconda3/envs/iv8-test` |
| 安装记录 | `/Users/lil/Desktop/iv8-test/isbndb/reverse-records/installation.json` |
| 旧版备份 | `/Users/lil/Desktop/iv8-test/isbndb/reverse-records/install-backup-20261202-233518` |

历史上多个不同构建共用了 `0.0.1`，所以旧包还需要用日期和 SHA-256 区分。
本条只确认上述哈希对应的当前安装基线；保留旧产物的原始版本号和各自记录。
