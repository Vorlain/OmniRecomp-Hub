#!/usr/bin/env bash
export PATH="/opt/homebrew/bin:/usr/local/bin:/usr/bin:/bin:/usr/sbin:/sbin:$PATH"
cd "$(dirname "$0")"
echo "============================================================"
echo "  OmniRecomp Studio — macOS One-Click Setup & Launcher"
echo "============================================================"
xattr -dr com.apple.quarantine . 2>/dev/null || true
find . \( -name "*.command" -o -name "*.sh" -o -path "*/Contents/MacOS/OmniRecomp" \) -exec chmod +x {} + 2>/dev/null || true

if command -v brew >/dev/null 2>&1; then
    echo "[*] Ensuring Python 3, Tkinter (python-tk), and CMake are installed via Homebrew..."
    brew install python python-tk cmake || true
else
    echo "[!] Homebrew not found. Install Homebrew from https://brew.sh or Python 3 from https://python.org"
fi

echo "[OK] Launching OmniRecomp Studio..."
open "$PWD/OmniRecomp.app" || python3 omni_recomp.py