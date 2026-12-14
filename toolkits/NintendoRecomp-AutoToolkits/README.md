# NintendoRecomp-AutoToolkits (NES • SNES • GB/GBC • GBA • N64 • DS • 3DS • GameCube • Wii • Wii U • Switch • Switch 2)

A cross-platform (**Windows • Linux • macOS Intel & Apple Silicon**) C++20 and Python static recompilation monorepo covering **all 12 Nintendo home consoles and handhelds** under one universal auto-detect launcher (`NintendoStudio`).

## Supported Nintendo Platforms

| Platform | Toolkit Folder | Architecture | Key Features |
| :--- | :--- | :--- | :--- |
| **NES & SNES** | `nintendo-8-16bit-autotoolkit/` | `6502` & `65C816` (+ SuperFX/SA-1) | **16:9 HD Mode 7** perspective scaling, **MSU-1 CD-quality streaming audio**, GGPO rollback netplay hooks |
| **GB / GBC & GBA** | `nintendo-gameboy-autotoolkit/` | Sharp `SM83` & `ARM7TDMI` | `1x`–`6x` pixel & RCAS edge-adaptive upscaler, **UDP Link-Cable multiplayer** |
| **Nintendo 64** | `n64-autotoolkit/` | `VR4300` (MIPS III) + RSP/RDP | Native C++20 `N64AutoRecomp` lifter, `libultra` & overlay scanner, **60 FPS unlock**, **16:9 widescreen**, HD texture pack overrides |
| **Nintendo DS & 3DS** | `nintendo-ds-3ds-autotoolkit/` | `ARM9`/`ARM7` & `ARM11` + PICA200 | Customizable **Dual-Screen layouts** (`Side-by-Side`, `Top-Focus`, `Vertical`, `Dual-Window`), **Right-Stick / Mouse touch**, **4K 3D scaling** |
| **GameCube & Wii** | `nintendo-gc-wii-autotoolkit/` | Gekko & Broadway (`PPC 750CL` + Paired Singles) | Paired-Singles -> AVX2 / Apple Silicon NEON SIMD, AOT GX TEV -> SPIR-V, **4K (`1x`–`4x`) resolution**, Wiimote IR/Gyro mapping |
| **Wii U** | `nintendo-wiiu-autotoolkit/` | Espresso (`PPC 750`) + AMD Latte GX2 | `.rpx`/`.wud`/`.wux` ingest, `coreinit`/`gx2` HLE, **Dual-Window / DualSense Touchpad GamePad DRC** |
| **Nintendo Switch** | `nintendo-switch-autotoolkit/` | NVIDIA Tegra X1 (`ARMv8-A`) + Maxwell NVN | `.nsp`/`.xci`/`NSO0` ARM64 lifter, `nn::*` HLE SDK, **4K Docked scaler & 60/120 FPS unlock** |
| **Nintendo Switch 2** | `nintendo-switch2-autotoolkit/` | NVIDIA Tegra T239 (`ARMv8.2-A`) + Ampere NVN2 | ARMv8.2-A lifter, **NVN2 Mesh Shaders & Ray Tracing -> Vulkan 1.3 / Metal**, **DLSS -> FSR 3 / MetalFX**, **Joy-Con 2 Optical Mouse-Mode**, **120 Hz VRR** |

## Cross-Platform Launchers
* **Windows:** Double-click `Launch_NintendoStudio.bat`
* **macOS (Finder):** Double-click `Launch_NintendoStudio.command`
* **Linux / Terminal:** Run `chmod +x launch_nintendo_studio.sh && ./launch_nintendo_studio.sh`

## Native Nintendo Controller & HID Bridge (`common/`)
Every generated Nintendo executable includes `nintendo_input.hpp`, `nintendo_hid_controllers.hpp`, `nintendo_amiibo.hpp`, and `nintendo_netplay.hpp`:
* **Switch Pro Controller & Dual Joy-Con (`0x057E:0x2009` / `0x2006` / `0x2007`):** Direct HID polling, **HD Rumble**, and **6-axis Gyro/Accel** (for Wiimote IR pointer, 3DS/Wii U/Switch motion aiming).
* **Switch 2 Pro & Joy-Con 2 (`0x057E:0x2066`–`0x2069`):** Supports **Joy-Con 2 Optical Mouse-Mode** and **HD Rumble 2**.
* **GameCube USB Adapter (`0x057E:0x0337`):** Native 4-port polling, octagonal analog gate calibration, analog L/R triggers, and GameCube Rumble.
* **XInput & DualSense Compatible:** Seamless fallback with automatic Nintendo `A`/`B`/`X`/`Y` layout mapping.

## Save States, Rewind & Memory-Card Manager (`common/nintendo_save_manager.hpp`)
* **Checksummed Save States (`F5` / `F9`):** Instant FNV-1a verified RAM + SRAM/Flash/EEPROM snapshots across all 12 Nintendo systems.
* **Rolling Rewind Buffer:** Real-time ring-buffer snapshots for instant gameplay rewind.

## Netplay Across GameCube, DS, Wii, Wii U, 3DS & Switch (`common/nintendo_netplay.hpp`)
* **GameCube (`DEV-BBA` Broadband Adapter):** Non-blocking UDP LAN tunnel (`port 11453`) for *Mario Kart: Double Dash!!*, *Kirby Air Ride*, and PSO.
* **Nintendo DS (`NiFi` Wireless + `Wiimmfi`):** Raw 802.11 frame tunneling over UDP (`port 11454`) plus `naswii.wiimmfi.de` WFC redirection.
* **Nintendo Wii (`WiiConnect24` + `Wiimmfi`):** Automatic `NWC24`/`NEX` redirect and virtual MAC provisioning (`port 11455`).
* **Wii U, 3DS & Switch / Switch 2:** **Pretendo** (`account.pretendo.cc`) and **LDN** local wireless UDP bridge (`port 11452`).
