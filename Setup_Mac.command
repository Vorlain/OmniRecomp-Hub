#!/usr/bin/env bash
set -e
cd "$(dirname "$0")"
echo "============================================================"
echo "  OmniRecomp Studio — macOS One-Click Setup & Launcher"
echo "============================================================"
xattr -dr com.apple.quarantine . 2>/dev/null || true
find . \( -name "*.command" -o -name "*.sh" -o -path "*/Contents/MacOS/OmniRecomp" \) -exec chmod +x {} +

if ! command -v python3 >/dev/null 2>&1; then
    echo "[!] Python 3 not found. Install via Homebrew: brew install python python-tk cmake"
    exit 1
fi
if ! command -v cmake >/dev/null 2>&1; then
    echo "[!] CMake not found (needed for C++20 builds). Install via: brew install cmake"
fi

echo "[OK] Permissions fixed & Gatekeeper cleared! Launching OmniRecomp..."
python3 omni_recomp.py