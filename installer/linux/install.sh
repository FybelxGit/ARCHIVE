#!/usr/bin/env bash
# Installs ARCHIVE (VST3 + CLAP) for the current user, or for everyone with --system.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
VST3="$HOME/.vst3"; CLAP="$HOME/.clap"
if [ "${1:-}" = "--system" ]; then VST3="/usr/lib/vst3"; CLAP="/usr/lib/clap"; fi
mkdir -p "$VST3" "$CLAP"
cp -R "$HERE/VST3/ARCHIVE.vst3" "$VST3/"; cp "$HERE/CLAP/ARCHIVE.clap" "$CLAP/"
echo "Installed VST3 to $VST3 and CLAP to $CLAP"
