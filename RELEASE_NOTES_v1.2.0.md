## OmniRecomp-Hub v1.2.0 — Full Execution Runtimes Across All 35+ Platforms

### What's New in v1.2.0
* **Guest Execution Runtimes (`GuestMemoryBus`, Entry-Point Invocation & HLE Frame Loops):**
  * **PlayStation (`recomp_execution_engine.hpp`):** Virtual segment mapping, HLE syscall/VBlank frame loop, and R3000A/ARM/PPC/x86-64 entry-point execution.
  * **Nintendo (`nintendo_execution_engine.hpp`):** Unified guest RAM, VBlank controller pump, Amiibo NFC, Save-State/Rewind, and `Wiimmfi`/`Pretendo` netplay across NES through Switch 2.
  * **Xbox (`xbox_execution_engine.hpp`):** Guest RAM, Present/Impulse Trigger loop, and `Insignia`/`XNet` netplay across Original Xbox through Series X|S.
  * **Sega (`sega_execution_engine.hpp`):** Guest RAM, VBlank/VMU/Sega HID loop, and `Dreamcast Live`/`GGPO` netplay across Master System through Dreamcast.
  * **Arcade & Win95/98/DOS (`win9x_dos_autotoolkit.py`):** DirectDraw/DirectInput/CD-ROM virtualization with live **XInput + DualSense controller translation** for Windows 11.
* **Auto-Generated `HOW_TO_PLAY.txt` & `Build_And_Run.bat` / `.sh`:** Every recompiled game output folder now includes controls/hotkeys documentation and one-click build-and-run scripts.
* **Standalone Cross-Platform Launchers:**
  * **Windows:** `OmniRecompLauncher.exe` (self-contained single-file GUI with all 5 suites embedded) or `Launch_OmniRecomp.bat`
  * **macOS:** `OmniRecomp.app` & `Setup_Mac.command` (UNIX `0755` permissions preserved in release ZIP)
  * **Linux:** `launch_omni_recomp.sh`
