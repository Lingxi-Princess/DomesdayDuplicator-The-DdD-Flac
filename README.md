<div align="center">

# The DdD Flac 2.3

**Domesday Duplicator · Windows x64 增强版 GUI · FLAC 实时压缩 RF 采集**

8-bit / 16-bit FLAC on-the-fly · `.flac` / `.ldf` 后缀 · 同步音频采集 · 中文 / English

[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)
![Platform: Windows x64](https://img.shields.io/badge/platform-Windows%20x64-lightgrey)
![Qt 6.12](https://img.shields.io/badge/Qt-6.12-brightgreen)

[简体中文](#简体中文) · [English](#english) · [详细文档](README_THE_DDDFLAC.zh-CN.md)

</div>

---

## 简体中文

**The DdD Flac 2.3** 在 **DdD-Plus 2.3** 的基础上，整合了 **On-the-fly 1.2.4** 的
FLAC 实时压缩 RF 采集实现（参考成品 `DomesdayDuplicator_Flac+DownSampling`）。
采集过程中通过管道把 RF 数据实时送进随附的 `ffmpeg.exe` / `flac.exe`，**边采集边压缩**。

应用版本 `DomesdayDuplicator 2.3-flac`，窗口标题 “The DdD Flac 2.3”。

### 新增功能

- **8-bit FLAC 实时压缩 RF 采集** — ffmpeg `aresample`（soxr）重采样 → u8 → `flac --bps=8 --sign=unsigned`
- **16-bit FLAC 实时压缩 RF 采集** — 10-bit USB 数据 → 16-bit signed → `flac --bps=16 --sign=signed`
- **FLAC 输出后缀可选 `.flac` / `.ldf`**（8-bit / 16-bit FLAC 均可）
  — 两者是同一份 FLAC 压缩 RF 数据，仅文件名后缀不同
  （`.flac` 供 vhs-decode，`.ldf` 与 ld-decode 的 ld-compress 输出同后缀）
- **FLAC 压缩级别 0–8**（默认 5）
- **采样率 / 实时降采样**
  - 8-bit FLAC：40 / 28 / 24 / 20 (VHS PAL) / 18 / 16 / 10 MSPS
  - 16-bit FLAC：40 / 20 / 10 MSPS（20 / 10 为简单抽取降采样）
  - 另有 **16-bit Signed Scaled 20 MSPS（1/2）、10 MSPS（1/4）** 实时降采样格式（libswresample）
- **保留 DdD-Plus 2.3 全部功能**：FFmpeg / fmedia 同步音频采集、音频启动偏移、
  中文 / English 界面、停止顺序修正（RF 真正停止后才停止音频）

### 目录结构

| 路径 | 说明 |
| --- | --- |
| `Linux-Application/DomesdayDuplicator/` | GUI 主程序（Qt 6 Widgets，FLAC 管道、音频同步、中文翻译） |
| `Linux-Application/DomesdayDuplicator/AudioResampler.*` | 基于 libswresample 的实时降采样 |
| `Linux-Application/dddconv/` · `dddutil/` | `.lds` 转换与采集数据工具 |
| `Linux-Application/tests/` | CTest 单元测试 |
| `KiCAD/` `DE0-NANO/` `FX3-Firmware/` `Documentation/` `Graphics/` | 上游硬件资料（未改动） |

### 构建（Windows x64）

需求：Qt 6.12.1（MinGW 64-bit，含 Qt SerialPort）· MinGW 15.1.0 · CMake 3.30+ · Ninja ·
libusb 1.0.x · **FFmpeg shared 开发包**（`libavutil` + `libswresample` 的头文件与 import lib）

```powershell
$qt = 'F:\Qt\6.12.1\mingw_64'
$tools = 'F:\Qt\Tools'
$env:PATH = "$qt\bin;$tools\mingw1510_64\bin;$tools\CMake_64\bin;$tools\Ninja;$env:PATH"

cmake -S .\Linux-Application -B .\build-flac -G Ninja `
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=$qt `
  -DCMAKE_C_COMPILER=$tools\mingw1510_64\bin\gcc.exe `
  -DCMAKE_CXX_COMPILER=$tools\mingw1510_64\bin\g++.exe `
  -DLibUSB_INCLUDE_DIRS=<libusb>\include `
  -DLibUSB_LIBRARIES=<libusb>\libusb-1.0.lib `
  -DFFMPEG_ROOT=<ffmpeg-shared> `
  -DFFMPEG_INCLUDE_DIR=<ffmpeg-shared>\include

cmake --build .\build-flac --parallel 6
ctest --test-dir .\build-flac --output-on-failure
```

产物：`build-flac\DomesdayDuplicator\DomesdayDuplicator.exe`。
运行需要 Qt6 运行库、`libusb-1.0.dll`、`swresample-7.dll` + `avutil-61.dll`（放在 exe 同级），
以及 `tools\ffmpeg.exe`、`tools\flac.exe`（`+ libFLAC.dll / libogg-0.dll / libwinpthread-1.dll`）。

### 下载

**Releases** 页面提供 Windows x64 便携版 `TheDdDFlac-2.3-portable.7z`
（内置 Qt 运行库、FFmpeg、FLAC、fmedia 与中文翻译，解压即用）及源码快照。

→ 完整说明：[README_THE_DDDFLAC.zh-CN.md](README_THE_DDDFLAC.zh-CN.md)

---

## English

**The DdD Flac 2.3** builds on **DdD-Plus 2.3** and adds the **FLAC on-the-fly RF capture**
from the **On-the-fly 1.2.4** source (reference build: `DomesdayDuplicator_Flac+DownSampling`).
RF data is piped through the bundled `ffmpeg.exe` / `flac.exe` and **compressed while capturing**.

Application version `DomesdayDuplicator 2.3-flac`, window title “The DdD Flac 2.3”.

### New features

- **8-bit FLAC on-the-fly RF capture** — ffmpeg `aresample` (soxr) → u8 → `flac --bps=8 --sign=unsigned`
- **16-bit FLAC on-the-fly RF capture** — 10-bit USB data → 16-bit signed → `flac --bps=16 --sign=signed`
- **Selectable FLAC output suffix: `.flac` or `.ldf`** (both 8-bit and 16-bit FLAC)
  — the same FLAC-compressed RF data, only the file suffix differs
  (`.flac` for vhs-decode, `.ldf` matching ld-decode's ld-compress naming)
- **FLAC compression level 0–8** (default 5)
- **Sample rate / real-time downsampling**
  - 8-bit FLAC: 40 / 28 / 24 / 20 (VHS PAL) / 18 / 16 / 10 MSPS
  - 16-bit FLAC: 40 / 20 / 10 MSPS (20 / 10 use simple decimation)
  - **16-bit Signed Scaled 20 MSPS (1/2) / 10 MSPS (1/4)** real-time downsampled formats (libswresample)
- **All DdD-Plus 2.3 features retained**: FFmpeg / fmedia synchronised audio capture,
  audio start offset, Chinese / English UI, stop ordering fix (audio stops only after the RF capture really stops)

### Build (Windows x64)

Requirements: Qt 6.12.1 (MinGW 64-bit, including Qt SerialPort) · MinGW 15.1.0 · CMake 3.30+ · Ninja ·
libusb 1.0.x · **FFmpeg shared development package** (`libavutil` + `libswresample` headers and import libs)

```powershell
$qt = 'F:\Qt\6.12.1\mingw_64'
$tools = 'F:\Qt\Tools'
$env:PATH = "$qt\bin;$tools\mingw1510_64\bin;$tools\CMake_64\bin;$tools\Ninja;$env:PATH"

cmake -S .\Linux-Application -B .\build-flac -G Ninja `
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=$qt `
  -DCMAKE_C_COMPILER=$tools\mingw1510_64\bin\gcc.exe `
  -DCMAKE_CXX_COMPILER=$tools\mingw1510_64\bin\g++.exe `
  -DLibUSB_INCLUDE_DIRS=<libusb>\include `
  -DLibUSB_LIBRARIES=<libusb>\libusb-1.0.lib `
  -DFFMPEG_ROOT=<ffmpeg-shared> `
  -DFFMPEG_INCLUDE_DIR=<ffmpeg-shared>\include

cmake --build .\build-flac --parallel 6
ctest --test-dir .\build-flac --output-on-failure
```

Output: `build-flac\DomesdayDuplicator\DomesdayDuplicator.exe`.
Runtime needs the Qt6 runtimes, `libusb-1.0.dll`, `swresample-7.dll` + `avutil-61.dll` (next to the exe),
and `tools\ffmpeg.exe`, `tools\flac.exe` (`+ libFLAC.dll / libogg-0.dll / libwinpthread-1.dll`).

### Download

The **Releases** page provides the Windows x64 portable build `TheDdDFlac-2.3-portable.7z`
(Qt runtimes, FFmpeg, FLAC, fmedia and Chinese translations included — unzip and run) and source snapshots.

→ Full guide: [README_THE_DDDFLAC.en.md](README_THE_DDDFLAC.en.md)

---

## 许可 / License

GPLv3 — see [LICENSE](LICENSE). Based on Domesday Duplicator © Simon Inns (GPLv3).
FLAC on-the-fly capture / real-time downsampling from the On-the-fly 1.2.4 source.
FLAC (Xiph.Org), FFmpeg (GPL), fmedia (BSD-2-Clause) and Qt (LGPLv3 / GPLv3) licences are included
in the release package (`LICENSE-*`, `licenses\`).

---

<details>
<summary><b>上游原版 README / Upstream README — Domesday Duplicator (DdD)</b></summary>

# Domesday Duplicator (DdD)

Please see the [Project Wiki](https://github.com/simoninns/DomesdayDuplicator/wiki) for details of the project and for access to the project documentation.

<img src="https://user-images.githubusercontent.com/56382624/183899501-a1914f3f-0710-4095-8f0e-b84e6d266d1c.png" width="400" height="">

The Domesday Duplicator is a LaserDisc capture focused, USB 3.0 based DAQ capable of 40 million samples per second acquisition of analogue RF data at 10-bits resolution, the data being in generic PCM style stream format is ready for [FLAC compression](https://github.com/oyvindln/vhs-decode/wiki/RF-Compression-&-Decompression-Guide) or direct use with a wide range of decoders.

Capture is via a easy to use GUI capture application.

<img src="https://user-images.githubusercontent.com/56382624/219953404-2ad85772-7fe3-40e8-a4b3-9ea61443736d.gif" width="350" height="">

# The Decode Family 

The samples the DdD capture can be used with the family of decoders that make the FM RF Archival workflow ready to use today.

[LaserDisc Decode](https://github.com/happycube/ld-decode) / [VHS-Decode (Videotape)](https://github.com/oyvindln/vhs-decode/wiki/) / [CVBS (Composite) Decode](CVBS-Composite-Decode) / [HiFi Decode](HiFi-Decode) / [RTLSDR HiFi Decode](RTLSDR) / [MUSE-Decode](https://bitbucket.org/staffanulfberg/ldaudio/src/master/musecpp/) / [CD-Decode](https://github.com/happycube/cd-decode) / [FL2K TBC Player](TBC-To-Analogue)

# 3D Printed Case 

The DomesDay Duplicator also has a [3D models](https://github.com/simoninns/DomesdayDuplicator-Case) and ready to use data for producing 3D printed cases, to protect from dust or line with copper tape for affordable EMI shielding for example.

<img src="Graphics/DdD-case1.png" width="400" height="">

## Authors

Domesday Duplicator was written & designed by [Simon Inns](https://github.com/simoninns).

Current documentation & fabrication is maintained by [Harry Munday](https://github.com/harrypm). 


## Licences


- [Software License - (Creative Commons BY-SA 4.0)](https://github.com/simoninns/DomesdayDuplicator/blob/master/LICENSE)
- [Hardware License - (GPLv3)](https://creativecommons.org/licenses/by-sa/4.0/)

</details>
