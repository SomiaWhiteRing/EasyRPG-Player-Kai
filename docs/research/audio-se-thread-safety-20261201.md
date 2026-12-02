# SE 声道复用线程安全审查与修复

日期：2026-12-01。基线：`my-feature-stable` 的 `b6befc8f8e8416dfd5a84e102f55cf071bce5adf`。

## 结论

PR #13 的 Sourcery 意见所指的数据竞争真实存在。ThreadSanitizer 在未修复的实际 Player 源码中直接捕获 `PlayOnChannel` 写 `balance_gains` 与 `Decode` 读同一字段的冲突，同时捕获 decoder 发布、查询、回收和 stopped/paused 的竞争。

修复只改生产文件 `src/audio_generic.cpp`（27 行新增、11 行删除）。新增测试文件 `tests/audio_generic.cpp`，并在 CMake/Autotools 中接入。没有删除或修改既有测试用例。

## 真实同步机制

| 路径 | 实际同步 |
| --- | --- |
| SDL1 / SDL2 | SDL 在调用音频回调前取得设备锁；后端 LockMutex 对应 SDL_LockAudio / SDL_LockAudioDevice |
| SDL3 | 音频流回调持流锁；LockMutex 对应 SDL_LockAudioStream |
| libretro / Switch / Vita / Wii | 后端显式 LockMutex → Decode → UnlockMutex |
| Web | 当前音频 worker 中，命令入口和渲染入口同步串行执行；GenericAudio 的派生 mixer 空锁依赖此执行模型 |
| 3DS | 使用独立音频实现，不经过此次 GenericAudio 修复 |

`GenericAudio::Decode` 的合同是由调用者持锁。直接在 Decode 内重复加锁可能使使用非递归锁的后端死锁。上层 `Game_System::OnSeReady` 和 `OnSeInelukiReady` 直接调用 `Audio().SE_Play`，没有外层设备锁。

修复前只有回调一侧持锁。`paused` 和 `stopped` 是普通 bool，不能建立跨线程同步；共享的 unique_ptr 也不能无锁读写。即使仅把两个 gain 变为原子量，decoder 生命周期竞争仍然存在。

## decoder 和缓存生命周期

- `AudioSeCache::CreateSeDecoder` 在冷缓存时调用 DecodeAll，解码整份音效；热缓存创建独立播放 decoder。
- 每个播放实例拥有自己的 AudioSeDecoder（必要时包 AudioResampler）、播放位置和声像增益；PCM 缓存由 shared_ptr 持有。
- 缓存 map 和 last_access 仍由单一游戏线程操作。回调只读取已发布 PCM，推进自己的播放位置并释放自己的引用。
- 清缓存不会立即销毁正在播放的 PCM；自然 EOF 或停止后的回调释放最后一个播放引用，测试用 weak_ptr 核实该边界。
- Decode 在释放已完成 decoder 前，已将增益复制到局部，后续混音只使用局部增益与 scratch PCM。因此本次确认的是 C++ 数据竞争；没有把“实际听见声像撕裂”作为已经验证的事实。

## 最小修复与理由

1. SE_Play 短暂持后端锁，检查空闲 decoder 并保存固定数组中的声道指针。
2. 释放锁后，完整创建局部 decoder 并设置 pitch、format、volume，预先计算声像增益。
3. 再持同一后端锁，一并写入 stopped、balance_gains、decoder 和 paused。
4. SE_Stop 使用同一把锁设置 stopped，继续由原音频回调完成释放。

两阶段处理依赖已有的单游戏线程 producer 合同：只有游戏线程会占用空槽，回调只能释放槽；空槽在局部 decoder 准备期间保持为空。没有新增任意多 producer 线程安全的承诺。

这样保留了 31 个声道饱和时直接丢弃音效的行为，避免对播不出的冷缓存音效执行整文件解码；也避免将耗时、分配内存的 DecodeAll 放进设备锁而造成回调停顿。共享 PCM、声像曲线、音量和停止语义不变。

## 修复前后实测

测试直接编译并调用仓库中的 GenericAudio、AudioSeCache、AudioSeDecoder、AudioResampler 和内置 dr_wav；使用真实 SpeexDSP。后端测试替身用 std::mutex 实现 GenericAudio 的平台锁合同，由另一个线程持锁调用实际 Decode，未复制生产函数或使用简化声道模型。

环境：Linux x86_64，GCC 14.2.0，CMake 3.31.6。Player/liblcf/QuickJS 编译与链接均启用 ThreadSanitizer，`-O1 -g -fno-omit-frame-pointer`；没有 suppressions 或禁用音频检测的属性。

| 验证 | 未修复 | 修复后 |
| --- | --- | --- |
| 顺序 PCM 功能 | 5 个用例、80 断言通过 | 完整音频组 6 个用例、89 断言通过 |
| TSan 首错即停 | 0.165 秒捕获 decoder 指针竞争，退出 66 | 完整音频组退出 0，无 TSan 报告 |
| TSan 继续收集，3,000 轮 | 55 个运行时警告，包含 balance_gains、decoder、paused/stopped；退出 66 | 见下方更长压力运行 |
| TSan 三次压力 | — | 3 × 100,000 次，每次退出 0、0 警告 |
| 普通构建音频压力 | — | 100,000 次，6/6 用例与 89/89 断言通过 |
| 无线程宏编译检查 | — | 新测试文件关闭线程功能宏后 syntax-only 通过 |

55 是一次运行产生的警告数，不能解释为 55 个独立 bug。未修复版那次并发运行的 9 个功能断言仍通过，但 TSan 退出 66；功能断言不能替代并发检查。

基线中直接命中声像增益的 TSan 栈为：

```text
Write of size 4 by main thread:
  std::pair<float, float>::operator=(std::pair<float, float>&&)
  GenericAudio::PlayOnChannel(...) src/audio_generic.cpp:299
Previous read of size 4 by thread T1 (mutexes: write M0):
  std::pair<float, float>::operator=(std::pair<float, float> const&)
  GenericAudio::Decode(...) src/audio_generic.cpp:384
```

三次修复后 TSan 压力运行实际回调数分别为 367,182、300,497、340,784（合计 1,008,463）。对应非静音回调为 132,403、122,146、125,316。测试每 7 轮调用 SE_Stop，左右 balance 交替，音效自然结束，持续复用声道；没有逐轮测试屏障替生产代码补同步。

## 原有测试集核验

当前构建共列出 501 个测试用例，其中 495 个是仓库已有用例，6 个是此次新增。既有测试文件全部保持原样。

普通全套运行虽然返回 0，但没有 doctest 完成汇总；XML 在 `Maniac 250921 save resolves nonzero slot modes and invalid-slot results` 中提前结束。因此没有将该退出码当成全套通过。

随后按相同排序逐个独立进程执行 501 个用例并检查实际执行项、闭合 XML、退出码和断言结果：467 个通过（含新增 6 个，即既有 461 个通过），34 个既有 MoveRoute 用例发生 SIGSEGV。单独执行可以正常完成前述保存用例，说明全套存在状态或顺序依赖。

为排除此次修复引入回归，仅将生产音频对象替换为基线 `audio_generic.cpp`，复用相同的其余对象和测试，另行链接基线二进制；没有回退当前修复源码或替换修复后二进制。基线对照结果：34 个 MoveRoute 用例均出现相同的 SIGSEGV，34/34 失败集合一致；整套 XML 也在相同保存用例处提前结束。

这些是已复现的既有测试问题，本补丁没有修改它们。不能宣称全套 501 项全绿。逐项结果与窄基线对照见 `native-isolated-results.json`、`native-baseline-comparison.json` 及对应原始 XML。

## 新回归测试覆盖

1. mono/stereo 的 balance 0、50、100，逐帧核对左右 PCM 电平。
2. 同一缓存同时按不同声像播放，检查独立增益和 PCM 缓存不变。
3. 自然 EOF 当次输出、PCM 引用回收及声道复用。
4. 清缓存后继续播放，停止由回调释放最后引用，重复停止仍静音。
5. 31 声道饱和、丢弃第 32 个冷缓存音效而不解码、回收后正常播放。
6. 单 producer 与混音回调线程并发发布、停止、自然结束压力测试。

无线程配置保留前 5 个顺序用例；线程用例使用 EP_TEST_THREADS / HAVE_PTHREAD 编译保护。CMake 显式链接 Threads::Threads，Autotools 增加源文件清单。

## 原“28 项”的保留状态

PR #13 原文是“full interpreter-to-mixer WAV/PCM fixture passed 28 assertions”。该 PR 只修改 10 个 src 文件，没有提交测试源码。检查当前树、PR 评论及附件、相关 Actions artifacts、测试历史和可访问的先前交付物后，未能恢复这份临时夹具。

本次保留仓库所有已有测试并新增上述独立回归。不能将新增的 89 个断言称作原 28 个断言，也不能声称原 28 个已重跑。原夹具仍是验证缺口，若后续恢复可直接在该修复上运行；本补丁没有改动 11550 的解码或异步 SE 参数传递。

## 复现命令

在已安装仓库正常 Linux 开发依赖的环境下，从仓库根目录执行：

```bash
cmake -S . -B build-tsan -G Ninja \
  -DPLAYER_BUILD_LIBLCF=ON -DPLAYER_ENABLE_TESTS=ON \
  -DCMAKE_BUILD_TYPE=Debug \
  '-DCMAKE_C_FLAGS=-fsanitize=thread -fno-omit-frame-pointer' \
  '-DCMAKE_CXX_FLAGS=-fsanitize=thread -fno-omit-frame-pointer' \
  '-DCMAKE_C_FLAGS_DEBUG=-O1 -g' \
  '-DCMAKE_CXX_FLAGS_DEBUG=-O1 -g' \
  '-DCMAKE_EXE_LINKER_FLAGS=-fsanitize=thread'
cmake --build build-tsan --target test_runner_player --parallel 4
TSAN_OPTIONS='halt_on_error=1:exitcode=66' \
EASYRPG_AUDIO_STRESS_ITERATIONS=100000 \
  ./build-tsan/test_runner --test-suite=GenericAudio
```

完整的实际配置参数、工具链与日志随交付包提供。本次为解决既有拼音字典超过 GCC 默认 constexpr 预算的构建问题，仅对 pinyin_input.cpp 使用 task-local CMake 设置 `-fconstexpr-loop-limit=10000000` 和 `-fconstexpr-ops-limit=100000000`，没有改动该源文件。最小音频依赖配置使用内置 dr_wav 和 SpeexDSP，关闭未安装的可选音频插件。

要对照未修复代码，可以在独立 worktree 中保留新增测试，仅将 `src/audio_generic.cpp` 替换为基线 `b6befc8f8e8416dfd5a84e102f55cf071bce5adf` 中的同名文件，重新构建后执行相同压力命令。

## 范围与证据

此次不是实际 SDL 设备或扬声器的端到端录音，也未运行 Windows、Android、Web 和掌机实机回归。后端同步契约通过源码与 SDL 官方文档核对；压力测试覆盖本次 SE 共享状态。BGM/MIDI 的其他既有无锁状态访问没有纳入修复，也不能用本次 SE TSan 结果宣称整个音频系统无竞争。

- [PR #13 与原验证声明](https://github.com/SomiaWhiteRing/EasyRPG-Player-Kai/pull/13)
- [未解决的 Sourcery 意见](https://github.com/SomiaWhiteRing/EasyRPG-Player-Kai/pull/13#discussion_r4729655734)
- [基线 audio_generic.cpp](https://github.com/SomiaWhiteRing/EasyRPG-Player-Kai/blob/b6befc8f8e8416dfd5a84e102f55cf071bce5adf/src/audio_generic.cpp)
- [基线 audio_secache.cpp](https://github.com/SomiaWhiteRing/EasyRPG-Player-Kai/blob/b6befc8f8e8416dfd5a84e102f55cf071bce5adf/src/audio_secache.cpp)
- [SDL2 设备锁与回调的官方合同](https://wiki.libsdl.org/SDL2/SDL_LockAudioDevice)
- [SDL3 流回调文档](https://wiki.libsdl.org/SDL3/SDL_SetAudioStreamGetCallback)
- [ThreadSanitizer 文档](https://clang.llvm.org/docs/ThreadSanitizer.html)

原始复现栈见交付包 logs/baseline-balance-race.log 与 logs/baseline-tsan-all.log；修复后各轮见 logs/fixed-tsan-*.log。源版本和命令记录在 provenance.json 及各 results.json 中。
