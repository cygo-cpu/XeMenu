# XeMenu · Technical checks

[中文说明](../README.md) · [English guide](../README.en.md)

## 0.7.1 · 独立验证 / Isolated checks

0.7.1 通过了 34 项编译期检查和 14 项独立运行测试。本次没有启动游戏。下方 0.7 的游戏日志与性能数据仅供参考。

Version 0.7.1 passed 34 compile-time checks and 14 isolated runs. The game was not launched for this release. All in-game logs and timings below refer to earlier versions.

| Runs | Coverage |
| --- | --- |
| 2 | Independent decisions for all four combinations of the startup and lighting fixes. A synthetic executable and stub decoder exercised import validation. Synthetic lighting data passed the callback and five-row readback checks. |
| 4 | Standalone and me3 individually, then both initialization orders. Ordinary calls passed through and the marked placeholder was blocked. No work was submitted to a GPU queue. |
| 1 | Signature cache stress, including object lifetime and concurrent creation. |
| 7 | File identification with two matching synthetic builds, altered contents, different lengths, an empty file, a missing sibling and a read-only comparison of the local game copy. |

Independent production builds produced byte-identical DLLs and ZIP files. The package includes production DLLs only.

## 0.7 · 游戏运行记录

直放版和 me3 版使用相同的图形与光照代码。两种入口同时存在时，me3 会记录 `STANDALONE_PRESENT`，将控制权交给游戏目录里的插件。下面按进程汇总两轮发布前的日志，同一轮出现两个入口时只计算一次。

| 日志指标 | 仅直放版 | 两个入口同时存在 |
| --- | --- | --- |
| 实际执行修复的入口 | Standalone | Standalone |
| Mesh Shader Tier | 0 | 0 |
| 占位命令签名 | 创建 1 个，步长 12 字节 | 创建 1 个，步长 12 字节 |
| `fast=1` | DRAW、DRAW_INDEXED、DISPATCH | DRAW、DRAW_INDEXED、DISPATCH |
| 光照参数 | 23 字节改变，5/5 行回读一致 | 23 字节改变，5/5 行回读一致 |
| 最后一次记录的普通命令计数 | 10,000 | 1 |
| 该记录时的占位命令拦截数 | 0 | 0 |

日志中的计数只在规定的里程碑写入。`fast=1` 说明签名已登记，无法据此计算整局缓存命中率、平均帧率或最低帧率。

## In-game log scope

The two sessions above were recorded during development of 0.7. One used the standalone loader. The other recorded both loader headers for a single process and `STANDALONE_PRESENT`. Standalone handled both sets of lighting and command signature events. No raw logs, process IDs, private paths or saves are included.

## 0.7 isolated checks

| Exercise | Observed result |
| --- | --- |
| Compile-time fixtures | 34 checks cover bounds, row layout, decode phases, page conditions and the five lighting rows |
| Synthetic lighting callback | 23 modified bytes and five matching readbacks. Short, partial, malformed and premodified data were preserved. A valid later container was processed after unrelated decodes |
| Graphics loaders | Standalone and me3 test hosts ran independently and in both initialization orders. Ordinary indirect commands were recorded while the marked placeholder was blocked. No GPU queue submission |
| Signature cache | Hit, alias, overflow, release, revocation, 256 reuse attempts and 2,048 concurrent iterations |
| Packaging | Two clean production builds produced identical DLLs. The two archives matched byte for byte. The packager rejected test builds and mismatched versions |

## Performance scope

An isolated CPU benchmark measured a cached ordinary call at 7.42 ns in 0.7 and 24.57 ns in 0.6. The uncached medians were 24.41 ns and 24.38 ns. A post-decode check on non-container data fell from 10.17 ns to 3.99 ns. The harness uses a counting sink and stub decoder. These results do not measure in-game FPS or loading time.

[CSV data](timings.csv) · [中文性能报告](PERFORMANCE.zh-CN.md) · [Build and test commands](../BUILD.md)

## 0.7 test environment

Windows 11, Intel Iris Xe `8086:46A6`, Intel driver `32.0.101.7092`, ELDEN RING NIGHTREIGN `1.3.3.0`.
