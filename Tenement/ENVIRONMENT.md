# Восстановление

Для сборки используй отдельную рабочую папку. На одном уровне должны лежать Tenement, Shared и DspLab. Нужны Shared/Trace.h и отдельная копия JUCE 8.0.6.

## Windows x64

Visual Studio 2022 с C++ Desktop и Windows SDK, CMake от 3.22. Из корня проекта в PowerShell выполни команды ниже, заменив путь к JUCE на папку с CMakeLists.txt.

```powershell
$juce = 'C:/SDK/JUCE-8.0.6'
if (!(Test-Path "$juce/CMakeLists.txt")) { throw 'Check JUCE path' }
cmake -S Tenement -B build-tenement-0310 -G "Visual Studio 17 2022" -A x64 "-DJUCE_PATH=$juce"
if ($LASTEXITCODE) { throw 'Configure failed' }
cmake --build build-tenement-0310 --config Release --target Tenement_VST3
if ($LASTEXITCODE) { throw 'Build failed' }
Get-ChildItem build-tenement-0310 -Recurse -Directory -Filter '*.vst3'
```

Существующий build.cmd ожидает редакцию Community и стандартный путь JUCE из CMakeLists.txt. Кеш CMake со старого ПК может содержать абсолютные пути.

## DSP без JUCE

Из Tenement под Linux с Bash и g++ C++20 выполни `bash QA/Relay/run.sh`. Под Windows из Tenement запусти QA/run-win.cmd в среде Visual Studio 2022 Community. Оба сценария проверяют 16 наборов, включая QA/Opt/Precision.cpp. Исторические Regression.log относятся к более ранним версиям. Числа времени зависят от машины. В DAW используй копию проекта, назначь один House, выбери роли, включи Vocal Auto на Breath и Ensemble на Desk, запусти Listen, затем останови воспроизведение и нажми Build.

## Интеграционные проверки 0.31.0

Для QA/check.cmd нужны JUCE 8.0.6 в каталоге DspLab/Lab2/deps/juce/JUCE-8.0.6 и сборка через Tenement/build.cmd с выходом в Tenement/release. Для нестандартных путей измени параметры компиляции в QA/check.cmd. Скрипт QA/Phrase.ps1 генерирует тестовую речь с помощью Microsoft Zira Desktop. Для QA/voice.py нужны Python, NumPy, SciPy и SoundFile. Из папки Tenement выполни в PowerShell

    powershell.exe -NoProfile -File .\QA\Phrase.ps1
    python .\QA\voice.py
    .\QA\check.cmd
    .\QA\check.cmd --bass

Офлайн-проверки хоста используют DawDreamer. Для полного QA/Phrases/Host.py требуются также сборки из списка previous в этом скрипте. Старые бинарники, кеши сборки, локальные логи и аудио в Git не включены.
