#!/usr/bin/env bash
export PATH="/opt/homebrew/bin:/usr/local/bin:/usr/bin:/bin:/usr/sbin:/sbin:$PATH"
cd "$(dirname "$0")"
xattr -dr com.apple.quarantine . 2>/dev/null || true
find . \( -name "*.command" -o -name "*.sh" -o -path "*/Contents/MacOS/OmniRecomp" \) -exec chmod +x {} + 2>/dev/null || true
open "$PWD/OmniRecomp.app"