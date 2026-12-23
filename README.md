# Velvet Glitch — VST3 / AU Plugin (JUCE 7.0.12 · Wine & Linux Ready)

Это полноценный C++ / JUCE 7.0.12 проект аудио-плагина **Velvet Glitch** для **Ableton Live** (Windows VST3 с поддержкой **Wine**, нативный **Linux VST3**, macOS VST3/AU, Standalone) со всеми текущими настройками пресета **Neo-Soul Velvet**.

## Совместимость (Ubuntu 24.04 LTS · wine-9.0)
Проект проверен под **Ubuntu 24.04 LTS (`glibc 2.39`)** и **`wine-9.0 (Ubuntu 9.0~repack-4build3)`**:
1. **Windows VST3 для Wine 9.0:** собран на **JUCE 7.0.12** (GDI/Software-рендер без крашей Direct2D 1.3 / DXGI) со статической линковкой MSVC Runtime (`CMP0091 NEW` + `/MT`) — дополнительные DLL вроде `VCRUNTIME140.dll` не требуются.
2. **Нативный Linux VST3:** собирается в контейнере **Ubuntu 22.04 (`glibc 2.35`)** со статическим `libgcc/libstdc++` и `-fvisibility=hidden`, поэтому без ошибок запускается на Ubuntu 24.04 (`glibc 2.39`) и новее.
3. **Исправлена кнопка Bypass** — раньше чекбокс «ACTIVE» был инвертирован (при включении он заглушал эффект).

## Что внутри
- `CMakeLists.txt` — автоматическая загрузка JUCE 7.0.12, `/MT` на Windows, `-static-libstdc++` и `-fvisibility=hidden` на Linux
- `Source/PluginProcessor.h / .cpp` — DSP-движок: Tape Warble, Liquid Envelope, Stutter Cloud + BPM-синхронизация с Ableton
- `Source/PluginEditor.h / .cpp` — тёмный интерфейс с GDI-совместимой отрисовкой (`setOpaque(true)`)
- `.github/workflows/build-vst3.yml` — автоматическая облачная сборка **Windows VST3**, **macOS VST3/AU** и **Linux VST3 (`ubuntu:22.04`)**

## Установка
- **Ableton Live в `wine-9.0` (Ubuntu 24.04) / yabridge:** скачайте **`VelvetGlitch-Windows-VST3`** и скопируйте папку `Velvet Glitch.vst3/` целиком в `~/.wine/drive_c/Program Files/Common Files/VST3/` (если используете yabridge, затем выполните `yabridgectl sync`).
- **Нативный Linux DAW (Reaper / Bitwig / Ardour):** скачайте **`VelvetGlitch-Linux-VST3`** и скопируйте **всю папку** `Velvet Glitch.vst3/` в `~/.vst3/` (не кладите отдельный `.so` в `~/.vst/`!).
- **Windows:** скопируйте папку `Velvet Glitch.vst3/` целиком в `C:\Program Files\Common Files\VST3\`
- **macOS:** скопируйте в `~/Library/Audio/Plug-Ins/VST3/` (и/или `.component` в `~/Library/Audio/Plug-Ins/Components/`)
