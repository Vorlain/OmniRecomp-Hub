# SegaRecomp-AutoToolkits (Master System • Game Gear • Genesis • Sega CD • 32X • Saturn • Dreamcast)

A cross-platform (**Windows • Linux • macOS Intel & Apple Silicon**) C++20 and Python static recompilation monorepo covering **all Sega consoles & handhelds** under one universal auto-detect launcher (`SegaStudio`).

## Supported Sega Platforms

| Platform | Toolkit Folder | Architecture | Key Features |
| :--- | :--- | :--- | :--- |
| **Master System & Game Gear** | `sega-8bit-autotoolkit/` | Zilog `Z80` + `YM2413` FM | 16:9 widescreen borderless expansion, FM synth audio, GGPO UDP netplay |
| **Genesis, Sega CD & 32X** | `sega-16bit-32x-autotoolkit/` | `68000` + `Z80` + Dual `SH-2` (32X) + `RF5C164` | 32X Dual SH-2 lifter, Sega CD PCM/CDDA extractor, 16:9 widescreen, GGPO netplay |
| **Sega Saturn** | `sega-saturn-autotoolkit/` | Dual Hitachi `SH-2` + `VDP1`/`VDP2` + `SCU DSP` | Multi-threaded Dual SH-2 lifter, **4K (`1x`–`4x`) VDP1 quad scaling**, **NetLink / XBand UDP tunnel** |
| **Sega Dreamcast** | `sega-dreamcast-autotoolkit/` | Hitachi `SH-4` (128-bit Vector FPU) + `PowerVR2` + `AICA` | **SH-4 `ftrv` 4x4 matrix SIMD -> AVX2 / Apple Silicon NEON**, **4K + 16:9 widescreen**, VMU LCD & Save-States, **Dreamcast Live (BBA HIT-0400 + 56k Modem ATDT) Netplay** |

## Cross-Platform Launchers
* **Windows:** Double-click `Launch_SegaStudio.bat`
* **macOS (Finder):** Double-click `Launch_SegaStudio.command`
* **Linux / Terminal:** Run `chmod +x launch_sega_studio.sh && ./launch_sega_studio.sh`

## Native Sega Controllers, VMU LCD & Save States (`common/`)
* **6-Button Genesis, Saturn 3D Pad & Dreamcast Controller (`sega_hid_controllers.hpp`):** Native USB/Bluetooth HID detection + XInput/DualSense 6-button layout mapping & Puru-Puru / Jump Pack rumble.
* **Dreamcast 128KB VMU & 48×32 LCD (`sega_vmu_display.hpp`):** Persistent `.vms`/`.bin` flash storage and live VMU screen icon rendering.
* **Save States & Rewind (`sega_core.hpp`):** Instant RAM snapshots and 60-second rolling rewind buffer across all 6 Sega platforms.
