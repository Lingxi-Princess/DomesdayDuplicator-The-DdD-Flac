# The DdD Flac 2.3 — Windows x64 GUI

本版本在 **DdD-Plus 2.3**（FFmpeg / fmedia 同步音频采集 + 中文 / English 界面）的基础上，
整合了 **On-the-fly 1.2.4** 源码（参考成品：`DomesdayDuplicator_Flac+DownSampling`）的
**FLAC 实时压缩 RF 采集**功能。应用内版本号为 `2.3-flac`，窗口标题为 “The DdD Flac 2.3”。

## 启动

直接运行 `DomesdayDuplicator.exe`。请保持整个文件夹结构（Qt 运行库、`tools\`、`translations\`
等必须在 exe 附近）；无需安装 Qt、FFmpeg、FLAC 或 fmedia，也无需配置 PATH。

- `tools\ffmpeg.exe`：随附 FFmpeg（用于 8-bit FLAC 重采样以及音频同步采集）
- `tools\flac.exe` + `libFLAC.dll` + `libogg-0.dll` + `libwinpthread-1.dll`：随附 FLAC 编码器 1.5.0
- `tools\fmedia\`：随附 fmedia 1.23（音频同步采集可选后端）
- 根目录的 `swresample-7.dll`、`avutil-61.dll`：供程序自身的实时降采样（libswresample）使用

## 新增：FLAC 实时压缩 RF 采集（8-bit / 16-bit）

`编辑 → 首选项 → 采集`（Preferences → Capture）的“采集格式 / Capture format”下拉框新增：

| 采集格式 | 说明 |
| --- | --- |
| **8-bit FLAC (on-the-fly compressed RF)** | USB 10-bit RF 数据实时送入 `ffmpeg`（s16le 40 MSPS → `aresample` soxr → u8），再通过管道送入 `flac --bps=8 --sign=unsigned`，边采集边压缩。 |
| **16-bit FLAC (on-the-fly compressed RF)** | USB 10-bit 数据转为 16-bit signed 后直接通过管道送入 `flac --bps=16 --sign=signed`。 |
| **16-bit Signed Scaled, 20 MSPS (1/2 rate downsampled)** | 16-bit signed 原始数据，用 libswresample 做实时 2:1 降采样。 |
| **16-bit Signed Scaled, 10 MSPS (1/4 rate downsampled)** | 16-bit signed 原始数据，用 libswresample 做实时 4:1 降采样。 |

原有格式（16-bit Signed Scaled `.raw`、10-bit Packed `.lds`、10-bit Packed 4:1 `.cds`）保持不变。

### .flac 与 .ldf 只是后缀不同

FLAC 采集格式新增 **“FLAC 输出后缀 / FLAC output suffix”** 选项：`.flac` 或 `.ldf`。
**两者本质上是同一份 FLAC 压缩 RF 数据，仅文件名后缀不同**（`.flac` 供 vhs-decode，
`.ldf` 与 ld-decode 的 ld-compress 输出同后缀）。采集管道与压缩数据完全一致，不会因为
选择 `.ldf` 而改用其它编码方案。

`8-bit FLAC` 和 `16-bit FLAC` 都可以选择 `.flac` 或 `.ldf` 后缀。

### FLAC 压缩级别

`FLAC compression level`：0–8（默认 5）。对应 `flac -<level>` 的压缩级别
（0 = 最快、文件最大；8 = 最小、最慢）。

### 采样率 / 实时降采样

- 8-bit FLAC：40 / 28 / 24 / 20 (VHS PAL) / 18 / 16 / 10 MSPS（由 FFmpeg soxr 重采样）。
- 16-bit FLAC：40 MSPS 直通；20 MSPS、10 MSPS 采用简单抽取降采样（不做抗混叠滤波，由解码器处理）。
- FLAC 头中的采样率沿用 vhs-decode / ld-decode 的 kHz 约定：40000 = 40 MSPS、20000 = 20 MSPS、10000 = 10 MSPS。

### 文件命名与元数据

- FLAC 输出与 RF 采集同名，后缀按上面选择（如 `RF-Sample_2026-12-26_10-00-00.flac` 或 `.ldf`）。
- 若启用高级命名里的“追加采集时长”，停止采集后 FLAC 文件同样会被重命名以追加时长。
- 同名 `.json` 元数据照常生成（包含 audioInfo 等原有字段）。
- 采集过程中“已采集数据量”显示的是实际写入的 FLAC 压缩后字节数（实时更新）。

### 使用注意

- FLAC 实时压缩会额外占用 CPU；如遇 USB 缓冲不足（buffer underflow），请降低采样率、
  降低压缩级别（如 0–3）或检查磁盘 / USB 设置。
- 8-bit FLAC 依赖随附的 `tools\ffmpeg.exe`（含 libsoxr）与 `tools\flac.exe`；
  16-bit FLAC 仅依赖 `tools\flac.exe`。缺失时程序会启动失败并在 `--debug` 日志中提示。

## 保留的 DdD-Plus 2.3 功能

### 音频同步采集（FFmpeg / fmedia）

`编辑 → 首选项 → 音频`：可启用同步音频采集，选择后端（FFmpeg DirectShow / fmedia）、
设备、FLAC/WAV、采样率、位深、声道，以及音频启动时机（±偏移秒）。
采集时自动启动所选后端，输出 `<RF 文件名>_audio.flac/.wav`，并在 JSON 的 `audioInfo`
中记录对齐时间等详细信息（与 DdD-Plus 2.3 一致）。点击“停止采集”后音频会继续录音，
直到 RF 采集真正停止（挂起的 USB 传输与磁盘缓冲写完）之后才停止音频录音。

### 中文 / English 界面

`编辑 → 首选项 → 用户界面 → 界面语言（需重启）`：English / 简体中文；也可命令行
`--lang zh_CN` 或 `--lang en`。主窗口、首选项、消息框、新增的 FLAC 选项均已翻译。

### 其它保留项

- 采集格式带扩展名的标签、最高 2GB 磁盘缓冲选项、随附 DdD 图标、Qt 运行库随包部署；
- `--debug` 调试控制台、`--version`（DomesdayDuplicator 2.3-flac）等。

## 验证状态

- Windows x64 Release 构建通过（Qt 6.12.1 MinGW 64 + MinGW 15.1.0 + CMake/Ninja）。
- CTest 单元测试通过（音频同步参数/设备解析等原有测试 + 新增的 FLAC 配置读写/格式枚举往返测试）。
- 已实际启动 GUI 验证（英文 / 中文均可正常启动，窗口标题 “The DdD Flac 2.3”）。
- 用合成的 40 MSPS s16le 数据对 FLAC 管道做了实测：
  - 8-bit FLAC（`ffmpeg aresample 20 MSPS → u8 → flac --bps=8`）输出经 ffprobe 确认为
    `codec_name=flac, sample_rate=20000, bits_per_raw_sample=8, channels=1`；
  - 16-bit FLAC（`flac --bps=16`）输出确认为 `sample_rate=40000, bits_per_raw_sample=16`；
  - 与程序相同的 `cmd.exe /c` 管道命令也验证通过。
- 测试机没有 Domesday Duplicator USB 采集硬件，因此“USB 硬件 → FLAC 文件”的完整采集
  未在本机端到端实测；连接硬件后建议先用短采集确认。

## 来源与许可

- 原始项目：Simon Inns, Domesday Duplicator（GitHub）；bundle `master` 提交 `0a42005`。
- DdD-Plus 2.3（音频同步采集 + 中英文界面）为本项目上一版本。
- FLAC 实时压缩 RF 采集 / 实时降采样来自 On-the-fly 1.2.4 源码，并参考
  `DomesdayDuplicator_Flac+DownSampling` 成品。
- GPLv3；许可证见 `LICENSE-DomesdayDuplicator.txt`、`LICENSE-ffmpeg.txt`、`LICENSE-fmedia.txt`；
  FLAC 编码器来自 Xiph.Org（GPL/LGPL），Qt 运行库按其 LGPLv3/GPLv3 条款提供。

## 从源码重建（本次工具链）

- Qt 6.12.1 MinGW 64-bit（含 Qt SerialPort、Qt LinguistTools），MinGW 15.1.0，
  CMake 3.30.5，Ninja 1.12.1，libusb 1.0.x，FFmpeg shared（libavutil + libswresample）。

```powershell
$qt = 'F:\Qt\6.12.1\mingw_64'
$tools = 'F:\Qt\Tools'
$env:PATH = "$qt\bin;$tools\mingw1510_64\bin;$tools\CMake_64\bin;$tools\Ninja;$env:PATH"
cmake -S .\TheDdDFlac\Linux-Application -B .\build-flac -G Ninja `
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=$qt `
  -DCMAKE_C_COMPILER=$tools\mingw1510_64\bin\gcc.exe `
  -DCMAKE_CXX_COMPILER=$tools\mingw1510_64\bin\g++.exe `
  -DLibUSB_INCLUDE_DIRS=<libusb>\include -DLibUSB_LIBRARIES=<libusb>\libusb-1.0.lib `
  -DFFMPEG_ROOT=<ffmpeg-shared> -DFFMPEG_INCLUDE_DIR=<ffmpeg-shared>\include
cmake --build .\build-flac --parallel 6
ctest --test-dir .\build-flac --output-on-failure
```

`FFMPEG_ROOT` 指向 FFmpeg shared 开发包（包含 `include/libavutil`、`lib/libswresample.dll.a`、
`lib/libavutil.dll.a`）；运行时的 `swresample-7.dll` / `avutil-61.dll` 放在 exe 同目录。
