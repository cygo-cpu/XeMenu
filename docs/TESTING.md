# XeMenu 0.7.0-rc.1 · Verification

[中文说明](../README.md) · [English guide](../README.en.md)

## 游戏内验证范围

两次本机离线游玩均未报告异常。第二轮的 me3 原生模块识别到游戏目录版后主动让出处理权。两轮均由游戏目录版执行修复。同一进程的两条初始化记录只计一次。me3 独立运行仍需移出游戏目录版再验证。

两轮都成功处理一个不受支持的网格命令签名，修改光照表 23 个字节并逐行回读五个档位。三种普通命令签名均登记成功。计数器只在少数里程碑写入日志，不能用来计算整局命中率、平均 FPS 或 1% low。

## In-game runs

Windows 11, Iris Xe `8086:46A6`, Intel driver `32.0.101.7092`, game `1.3.3.0`. The table is a redacted summary. Raw logs, process IDs and save files are excluded.

| Evidence | Standalone session | Mixed-loader session |
| --- | --- | --- |
| Graphics and lighting owner | Standalone | Standalone after `STANDALONE_PRESENT` |
| Mesh capability query | Tier 0 | Tier 0 |
| Placeholder creation | 1 success, stride 12 | 1 success, stride 12 |
| Normal signatures marked `fast=1` | DRAW, DRAW_INDEXED, DISPATCH | DRAW, DRAW_INDEXED, DISPATCH |
| Lighting update | 23 bytes, 5/5 rows verified | 23 bytes, 5/5 rows verified |
| Last recorded ordinary submission milestone | 10,000 | 1 |
| Placeholder skips at that milestone | 0 | 0 |

The player reported no problems during either session. The second session verifies duplicate handling only for the me3 entry. For an independent me3 check, remove the standalone copy, load the early profile, and confirm the me3 header, `MESH_GUARDED` and the lighting readback share a run with no duplicate or legacy loader message. Check character lighting, bright doorways, sunlight and shadows, then exit normally.

## Isolated checks

| Check | Result |
| --- | --- |
| Compile-time fixtures | 34 checks for input bounds, layout, complete decode phases, page conditions and the five lighting rows |
| Synthetic lighting callback | 23 modified bytes and all five readbacks. Short, partial, malformed and premodified data preserved. A valid later container was handled after unrelated decodes |
| D3D12 loaders | Standalone and me3 test hosts passed separately. Duplicate loading passed in both orders. Ordinary commands were recorded, marked placeholders were blocked, and no GPU queue submission was performed |
| Ordinary signature cache | Hit, alias, overflow, release, revocation, 256 reuse attempts and 2,048 concurrent iterations passed |
| Build and packaging | Both production DLLs and both me3 profiles matched the tested files byte for byte. Test-only entry points and test executables are excluded from distribution |

## Performance scope

An isolated benchmark measured a cached ordinary call at 7.42 ns in 0.7 and 24.57 ns in 0.6. The uncached medians were 24.41 ns and 24.38 ns, respectively. A lightweight post-decode check on non-container data fell from 10.17 ns to 3.99 ns. The harness uses a counting sink and stub decoder. These numbers describe individual CPU callbacks. In-game cache hit rate, FPS, total loading time, long sessions and other GPU models remain unmeasured.

[Benchmark data](timings.csv) · [中文性能报告](PERFORMANCE.zh-CN.md) · [Build and tests](../BUILD.md)
