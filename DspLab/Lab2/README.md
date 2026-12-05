# DspLab · серия 2

Начни с [блокнота](NOTEBOOK.md). Результаты в runs каждого стенда. lab2.sqlite объединяет сводки, таблица sources хранит относительный путь и SHA-256. Команда python collect.py добавляет новые серии, оставляя прежние записи. Первая серия ../measurements.sqlite не изменена.

## Воспроизведение

Windows 11 x64, AVX2, Visual Studio Community 2022 с MSVC x64 и Windows SDK, Rust MSVC, CPython 3.11. Внешние инструменты расположены в deps. В переносном архиве только исходники, методики, база и результаты. Команда prepare.py подготавливает локальные CMake, JUCE 8.0.6, pluginval 1.0.4 и DawDreamer 0.9.0. SDK и FFT берут свои версии автоматически при сборке. Сеть нужна для первой сборки. Окружение ClipMontage использовано для NumPy, SciPy и PyTorch без установки в него пакетов.

Пример полного повторения на данном ПК из папки Lab2. Выполнять при небольшой фоновой нагрузке. Каждая новая серия получает отдельное время UTC. GUI и проверки плагина выводят результаты в консоль.

~~~powershell
$ErrorActionPreference = 'Stop'
$py = 'E:\ClipMontage\.venv\Scripts\python.exe'
function RunLab {
    $exe = $args[0]
    $params = @($args | Select-Object -Skip 1)
    & $exe @params
    if ($LASTEXITCODE -ne 0) { throw "Lab failed $args" }
}
RunLab python prepare.py
RunLab python FFT\run.py --build
RunLab python FFT\run.py --build --classic
RunLab $py -B Drive\study.py
RunLab python Threads\run.py
RunLab $py -B Neural\neural.py
RunLab .\Validator\build.cmd
RunLab .\Host\make.cmd
$vst = (Resolve-Path .\Host\release\AiLab_artefacts\Release\VST3\AiLab.vst3).Path
RunLab .\Validator\validator.exe $vst
RunLab .\deps\pluginval\pluginval.exe --strictness-level 5 --validate $vst
RunLab .\Native\build.cmd
RunLab python Native\run.py
RunLab .\Host\gui.cmd
RunLab $py -B Graph\run.py
RunLab python collect.py
~~~

Для эксперимента с длиной фильтра запусти Drive/filter_study.py с путём свежего запуска относительно папки Drive, например runs/20261204T182704Z. Не указывай каталог уже сохранённых эталонов. Полный профиль каждого измерения описан в локальных README. У GUI в общей базе зафиксирован первый прогон Host/gui.csv, отдельный запуск gui.cmd только печатает значения.

## Что проверяет каждый стенд

- [FFT](FFT/README.md) сравнивает только прямую вещественную FFT, включая необходимое преобразование представлений. Для итогов использованы серии 182959Z и 183001Z_classic. В базе сохранён и предварительный прогон.
- [Drive](Drive/README.md) оценивает спектральный остаток, задержку и время нелинейной обработки. [Threads](Threads/README.md) исследует потоки и размер банков. [Neural](Neural/README.md) сравнивает CPU и CUDA с обменом данными.
- Host содержит JUCE-оболочку, вычислительные ядра C++ и Rust из первой серии и логи двух валидаторов. Единственный проверенный сценарий сборки в этой папке — make.cmd. Только для локальных экспериментов. Не копирует плагин в папку DAW. В тестовой сборке зарезервированы 32 768 строк под телеметрию на экземпляр, примерно 512 КиБ. Их нужно убрать из релизного плагина. Сборка под конкретный CPU, загрузка вне AVX2 не проверялась.
- [Native](Native/README.md) загружает бинарник VST3 и проверяет выбранный режим по внутреннему журналу. Время включает обвязку, счётчик и сам DSP. Журнал записывается при уничтожении экземпляра. Тестовые буферы и сбор статистики не входят в модель состояния алгоритма первой серии.
- Graph использует DawDreamer 0.9.0. В каждом из 81 испытания создаётся новый граф, прогрев 0,1 с, затем измеряется только render(4). Один и тот же псевдослучайный стереосигнал, в варианте общей шины каналы сдвинуты и суммируются с коэффициентом 1/16. SHA-256 рассчитан по всему выходному массиву. Режимы one, serial и bus представляют разную работу.
- Host/gui.cpp измеряет отдельно программную отрисовку JUCE в изображение ARGB, 30 прогревочных и 500 измеряемых кадров. Полосы за границей clip не изменяются. Одинаковые хэши последнего кадра подтверждают результат в каждом размере и плотности. Столбец ms_per_sec_60fps рассчитан из медианы. Это оценка вычислительной стоимости, без оконного менеджера и монитора.

## Официальная документация и исходники

[FFTW Windows](https://www.fftw.org/install/windows.html) · [RustFFT](https://docs.rs/rustfft/latest/rustfft/) · [RealFFT](https://docs.rs/realfft/latest/realfft/) · [KFR](https://github.com/kfrlib/kfr) · [JUCE](https://github.com/juce-framework/JUCE/tree/8.0.6) · [Передискретизация JUCE](https://docs.juce.com/master/classjuce_1_1dsp_1_1Oversampling.html) · [VST3 SDK](https://github.com/steinbergmedia/vst3sdk) · [pluginval](https://github.com/Tracktion/pluginval) · [DawDreamer](https://dirt.design/DawDreamer/user_guide/plugin_processor.html) · [CUDA synchronize](https://docs.pytorch.org/docs/stable/generated/torch.cuda.synchronize.html)
