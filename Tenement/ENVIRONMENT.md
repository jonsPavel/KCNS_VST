# Восстановление

Оставь исходную копию на SSD неизменной. Для сборки используй отдельную рабочую папку. На одном уровне должны лежать Tenement, Shared и DspLab. Нужны Shared/Trace.h и отдельная копия JUCE 8.0.6.

## Windows x64

Visual Studio 2022 с C++ Desktop и Windows SDK, CMake от 3.22. Из корня проекта в PowerShell выполни команды ниже, заменив путь к JUCE на папку с CMakeLists.txt.

```powershell
$juce = 'C:/SDK/JUCE-8.0.6'
if (!(Test-Path "$juce/CMakeLists.txt")) { throw 'Check JUCE path' }
cmake -S Tenement -B build-tenement-0129 -G "Visual Studio 17 2022" -A x64 "-DJUCE_PATH=$juce"
if ($LASTEXITCODE) { throw 'Configure failed' }
cmake --build build-tenement-0129 --config Release --target Tenement_VST3
if ($LASTEXITCODE) { throw 'Build failed' }
Get-ChildItem build-tenement-0129 -Recurse -Directory -Filter '*.vst3'
```

Существующий build.cmd ожидает редакцию Community и стандартный путь JUCE из CMakeLists.txt. Кеш CMake со старого ПК может содержать абсолютные пути.

## DSP без JUCE

Из Tenement под Linux с Bash и g++ C++20 выполни `bash QA/Relay/run.sh`. Сверь результат с QA/Ensemble/Regression.log. Числа времени зависят от машины. В DAW используй копию проекта, назначь один House, выбери роли, включи Vocal Auto на Breath и Ensemble на Desk, запусти Listen, затем останови воспроизведение и нажми Build.
