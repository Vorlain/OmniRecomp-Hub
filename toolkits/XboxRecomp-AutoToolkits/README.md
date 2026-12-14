# XboxRecomp-AutoToolkits (Original Xbox • Xbox 360 • Xbox One Fat/S/X • Xbox Series X|S)

A cross-platform (**Windows • Linux • macOS Intel & Apple Silicon**) C++20 and Python static recompilation and PE/XBE/XEX binary re-linking monorepo covering **all Xbox console generations** under one universal auto-detect launcher (`XboxRecompStudio`).

## Supported Xbox Platforms

| Console | Toolkit Folder | Architecture | Key Features |
| :--- | :--- | :--- | :--- |
| **Original Xbox** | `xbox-og-autotoolkit/` | Intel Pentium III (`x86`) + NV2A | `.xbe`/XISO ingest, retail/debug OEP XOR unmasking, NV2A shader scanner, **4K (`1x`–`4x`) resolution scaler**, 16:9 widescreen patch |
| **Xbox 360** | `xbox360-autotoolkit/` | IBM Xenon (`PPC64` + 128-reg **VMX128**) + Xenos | XEX2 unpacker, recursive-descent PPC CFG, **VMX128 -> AVX2 / Apple Silicon NEON SIMD lifter**, **AOT Xenos -> SPIR-V shader compiler**, `XMA2` audio scanner |
| **Xbox One (Fat / One S / One X)** | `xboxone-autotoolkit/` | AMD Jaguar (`x86-64`) + `D3D11.X` / `D3D12.X` | Era PE import re-linker (`d3d11_x`/`d3d12_x`), **32 MB ESRAM committed heap remapper** (Fat/S), **One X Scorpio 4K asset selector**, 60/120 FPS Boost |
| **Xbox Series X\|S** | `xboxseries-autotoolkit/` | AMD Zen 2 (`x86-64`) + `D3D12.X` Ultimate | Scarlett GDK PE re-linker (`d3d12_xs`/`dstorage_xs`), DXIL shader carver, Mesh Shader & DXR scanner, **120 FPS VRR patcher** |

## Cross-Platform Launchers
* **Windows:** Double-click `Launch_XboxStudio.bat`
* **macOS (Finder):** Double-click `Launch_XboxStudio.command`
* **Linux / Terminal:** Run `chmod +x launch_xbox_studio.sh && ./launch_xbox_studio.sh`

## Shared Runtime Core (`common/`)
* **Impulse Trigger & Controller Bridge (`xbox_input_impulse.hpp`):** Windows XInput/WGI, Linux `evdev`/HID, and macOS `GameController.framework` with Xbox One/Series L2/R2 Impulse Trigger GIP packets.
* **Cross-Arch SIMD (`xbox_simd_compat.hpp`):** Unified 128-bit vector intrinsics compiling natively on both x86-64 AVX2/SSE and ARM64 Apple Silicon NEON.
* **Trace-Feedback & HTML Fault Dashboard (`xbox_trace.hpp` & `xbox_profiler.py`):** Logs missed opcodes/imports and generates `xbox_coverage_report.html`.

## Netplay Across Original Xbox, Xbox 360, Xbox One & Series X|S (`common/xbox_netplay.hpp`)
* **Original Xbox (`Insignia` + `System Link`):** Redirects Xbox Live 1.0 Kerberos/matchmaking to **Insignia** (`insignia.live`) and tunnels System Link Ethernet frames over UDP (`port 3075`).
* **Xbox 360 (`XNet` + `System Link`):** Non-blocking UDP P2P session & lobby bridge (`port 3076`) for `XNetStartup` / `XSessionCreate`.
* **Xbox One & Xbox Series X|S (`Era XSAPI` & `Scarlett GDK`):** Intercepts `MultiplayerSessionDirectory` / `XblMultiplayerManager` hooks for P2P matchmaking (`ports 3077 / 3078`).
