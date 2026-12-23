@echo off
echo === Building Velvet Glitch VST3 (Windows, static /MT for Wine compatibility) ===
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
echo.
echo Done! Copy "build\VelvetGlitch_artefacts\Release\VST3\Velvet Glitch.vst3"
echo into "C:\Program Files\Common Files\VST3\" and rescan plugins in Ableton Live.
pause
