#!/usr/bin/env bash
set -e
echo "=== Building Velvet Glitch VST3 (Native Linux) ==="
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
echo ""
echo "Done! Copy the VST3 bundle into ~/.vst3/:"
echo "  mkdir -p ~/.vst3 && cp -r 'build/VelvetGlitch_artefacts/Release/VST3/Velvet Glitch.vst3' ~/.vst3/"
