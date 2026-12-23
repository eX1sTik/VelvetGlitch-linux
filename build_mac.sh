#!/usr/bin/env bash
set -e
echo "=== Building Velvet Glitch VST3 & AU (macOS) ==="
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
echo ""
echo "Done! Copy plugins into:"
echo "  VST3: ~/Library/Audio/Plug-Ins/VST3/"
echo "  AU:   ~/Library/Audio/Plug-Ins/Components/"
echo "Then click 'Rescan' in Ableton Live Settings -> Plug-Ins."
