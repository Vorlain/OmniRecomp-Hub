# OmniRecomp-Hub — All-in-One Cross-Platform Static Recompilation Package (Windows • Linux • macOS)

Complete, self-contained package bundling **all five static recompilation suites** (35+ consoles, handhelds, arcade boards, and Win95/98/DOS) into one cross-platform repository with native **Windows**, **macOS**, and **Linux** launchers.

## Cross-Platform Launchers

* **Windows:** Double-click `Launch_OmniRecomp.bat`.
* **macOS (Finder):** Download the matching self-contained app archive below, unzip it, and double-click `OmniRecomp.app`.
* **Linux / Terminal:** Run `chmod +x launch_omni_recomp.sh && ./launch_omni_recomp.sh`.

### Self-contained macOS app

Download the **arm64** or **x86_64** ZIP from the latest successful [Build Self-Contained macOS App workflow](https://github.com/nvd123-YT/OmniRecomp-Hub/actions/workflows/macos-app.yml). The workflow builds a native app for each architecture and includes the Python interpreter, Tcl/Tk, and every toolkit inside `OmniRecomp.app`.

The packaged app does **not** require Homebrew, a separately installed Python/Tcl/Tk runtime, administrator access, or a first-launch runtime download. Releases created from `v*` tags also receive both macOS ZIPs as release assets. A source checkout contains the app launcher/template; use the packaged workflow artifact or tagged release for the ready-to-run app.

## Included Suites (`toolkits/`)

1. **`toolkits/PSRecomp-AutoToolkits/`** — PS1, PSP, PS Vita, PS2, PS3 (`RPCN` + `re-psn`), PS4, PS5
2. **`toolkits/XboxRecomp-AutoToolkits/`** — Original Xbox (`Insignia`), Xbox 360 (`Xenon` + `VMX128`), Xbox One (Fat/S/X), Xbox Series X|S
3. **`toolkits/NintendoRecomp-AutoToolkits/`** — NES, SNES, GB/GBC, GBA, N64, DS, 3DS, GameCube, Wii, Wii U, Switch, Switch 2 (`Amiibo NFC` + `Pretendo`/`Wiimmfi`)
4. **`toolkits/SegaRecomp-AutoToolkits/`** — Master System, Game Gear, Genesis, Sega CD, 32X, Saturn, Dreamcast (`Dreamcast Live` + `VMU`)
5. **`toolkits/Arcade-LegacyPC-AutoToolkits/`** — Win95/98/DOS (`DirectDraw`/`DirectInput` + `XInput`/`DualSense` bridge), CPS-1/2/3, Neo Geo, NAOMI, Model 2/3, 3DO, Atari Jaguar
