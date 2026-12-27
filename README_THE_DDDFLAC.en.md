# The DdD Flac 2.3 — Windows x64 GUI

This build starts from **DdD-Plus 2.3** (FFmpeg / fmedia synchronised audio capture + English / 简体中文 UI)
and integrates the **on-the-fly FLAC RF capture** implementation from **On-the-fly 1.2.4**
(reference build: `DomesdayDuplicator_Flac+DownSampling`). The application version is `2.3-flac`
and the window title is “The DdD Flac 2.3”.

## Run

Launch `DomesdayDuplicator.exe` and keep the whole folder together (Qt runtimes, `tools\`,
`translations\`, ...). No Qt installation, FFmpeg, FLAC or fmedia setup is required and no PATH
changes are needed.

- `tools\ffmpeg.exe` — bundled FFmpeg (used for 8-bit FLAC resampling and audio capture).
- `tools\flac.exe` + `libFLAC.dll` + `libogg-0.dll` + `libwinpthread-1.dll` — bundled FLAC 1.5.0 encoder.
- `tools\fmedia\` — bundled fmedia 1.23 (optional audio capture backend).
- `swresample-7.dll`, `avutil-61.dll` in the application folder — used by the app itself for
  real-time downsampling (libswresample).

## New: on-the-fly FLAC RF capture (8-bit / 16-bit)

The Capture format combo box in `Edit → Preferences → Capture` gains these formats:

| Capture format | Description |
| --- | --- |
| **8-bit FLAC (on-the-fly compressed RF)** | USB 10-bit RF data is piped through `ffmpeg` (s16le 40 MSPS → `aresample` soxr → u8) and then into `flac --bps=8 --sign=unsigned`, compressed while capturing. |
| **16-bit FLAC (on-the-fly compressed RF)** | USB 10-bit data is converted to signed 16-bit and piped directly into `flac --bps=16 --sign=signed`. |
| **16-bit Signed Scaled, 20 MSPS (1/2 rate downsampled)** | 16-bit signed raw data, real-time 2:1 downsampling via libswresample. |
| **16-bit Signed Scaled, 10 MSPS (1/4 rate downsampled)** | 16-bit signed raw data, real-time 4:1 downsampling via libswresample. |

The original formats (16-bit Signed Scaled `.raw`, 10-bit Packed `.lds`, 10-bit Packed 4:1 `.cds`) are unchanged.

### .flac and .ldf are only different suffixes

The FLAC capture formats add a **“FLAC output suffix”** selector: `.flac` or `.ldf`.
**Both hold exactly the same FLAC-compressed RF data — only the file suffix differs**
(`.flac` for vhs-decode, `.ldf` matching ld-decode's ld-compress naming). The capture
pipeline and compressed payload are identical; selecting `.ldf` does not switch to a
different encoding scheme.

Both 8-bit FLAC and 16-bit FLAC can use either suffix.

### FLAC compression level

`FLAC compression level`: 0–8 (default 5) → `flac -<level>` (0 = fastest / largest files,
8 = best compression / slowest).

### Sample rate / real-time downsampling

- 8-bit FLAC: 40 / 28 / 24 / 20 (VHS PAL) / 18 / 16 / 10 MSPS via FFmpeg soxr resampling.
- 16-bit FLAC: 40 MSPS direct; 20 / 10 MSPS use simple decimation (no anti-alias filter;
  left to the decoder).
- The FLAC header follows the vhs-decode / ld-decode kHz convention: 40000 = 40 MSPS,
  20000 = 20 MSPS, 10000 = 10 MSPS.

### Naming and metadata

- The FLAC file shares the RF capture name with the chosen suffix
  (e.g. `RF-Sample_2026-12-26_10-00-00.flac` or `.ldf`).
- With “Append capture duration” enabled the FLAC file is renamed after capture as before.
- The matching `.json` metadata is written as usual (including `audioInfo`).
- During capture the “data captured” display shows the actual compressed bytes written.

### Notes

- On-the-fly FLAC compression costs CPU; on USB buffer underflow lower the sample rate,
  lower the FLAC level (e.g. 0–3) or check USB / disk settings.
- 8-bit FLAC needs the bundled `tools\ffmpeg.exe` (with libsoxr) and `tools\flac.exe`;
  16-bit FLAC only needs `tools\flac.exe`. Missing tools make the capture start fail with a
  message in the `--debug` log.

## Retained DdD-Plus 2.3 features

### Synchronised audio capture (FFmpeg / fmedia)

`Edit → Preferences → Audio`: enable synchronised audio capture, pick the backend
(FFmpeg DirectShow / fmedia), device, FLAC/WAV, sample rate, bit depth, channels and the
audio start offset (± seconds). The recorder starts/stops with RF capture, writes
`<RF name>_audio.flac/.wav` and records timing / exit details in JSON `audioInfo`
(same as DdD-Plus 2.3). After Stop is clicked the audio keeps recording until the RF
capture has really stopped (pending USB transfers and disk buffers are flushed); only
then is the audio recorder stopped.

### Chinese / English UI

`Edit → Preferences → User Interface → Interface language (restart required)`:
English / 简体中文; or `--lang zh_CN` / `--lang en` on the command line. Main window,
preferences, message boxes and the new FLAC controls are all translated.

### Other retained items

- Capture format labels with extensions, disk buffer up to 2GB, bundled DdD icon,
  Qt runtimes shipped alongside; `--debug` console and `--version`
  (`DomesdayDuplicator 2.3-flac`).

## Verification

- Windows x64 Release build passed (Qt 6.12.1 MinGW 64 + MinGW 15.1.0 + CMake/Ninja).
- CTest passed (audio sync parameter / device parser tests plus a new FLAC configuration
  read/write and capture-format enum round-trip test).
- GUI launched successfully in English and Chinese (window title “The DdD Flac 2.3”).
- FLAC pipelines were exercised with synthetic 40 MSPS s16le data:
  - 8-bit FLAC (`ffmpeg aresample 20 MSPS → u8 → flac --bps=8`) → ffprobe reports
    `codec_name=flac, sample_rate=20000, bits_per_raw_sample=8, channels=1`;
  - 16-bit FLAC (`flac --bps=16`) → `sample_rate=40000, bits_per_raw_sample=16`;
  - the same `cmd.exe /c` pipe command used by the application also succeeded.
- No Domesday Duplicator USB capture hardware was present on the build machine, so the
  full “USB hardware → FLAC file” capture was not exercised end-to-end; do a short capture
  after connecting the hardware.

## Source and licenses

- Original project: Simon Inns, Domesday Duplicator (GitHub); bundle `master` commit `0a42005`.
- DdD-Plus 2.3 (synchronised audio capture + Chinese/English UI) is the previous build.
- On-the-fly FLAC RF capture / real-time downsampling from the On-the-fly 1.2.4 source and
  the `DomesdayDuplicator_Flac+DownSampling` reference build.
- GPLv3; see `LICENSE-DomesdayDuplicator.txt`, `LICENSE-ffmpeg.txt`, `LICENSE-fmedia.txt`.
  FLAC encoder from Xiph.Org (GPL/LGPL); Qt runtimes under their LGPLv3/GPLv3 terms.

## Rebuilding (toolchain used)

- Qt 6.12.1 MinGW 64-bit (with Qt SerialPort, Qt LinguistTools), MinGW 15.1.0,
  CMake 3.30.5, Ninja 1.12.1, libusb 1.0.x, FFmpeg shared (libavutil + libswresample).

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

`FFMPEG_ROOT` points at the FFmpeg shared development package (`include/libavutil`,
`lib/libswresample.dll.a`, `lib/libavutil.dll.a`); runtime `swresample-7.dll` / `avutil-61.dll`
sit next to the exe.
