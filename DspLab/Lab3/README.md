# AiVST · третья серия

Начать с [рекомендаций](GUIDE.md) и [результатов](RESULTS.md). В lab3.sqlite отдельная таблица на каждый стенд и sources с SHA-256 исходных CSV. Архив включает обе серии Lab2 и Lab3 с исходниками и контрольными результатами. Для восстановления распаковать в отдельный каталог, сохранив соседство Lab2 и Lab3. Внешние SDK и бинарники исключены. Тесты рассчитаны на Windows x64, AVX2/FMA, VS 2022 Community с C++, Rust MSVC и Python 3.11. Скрипты используют стандартный путь VS. Нужны указанные в Lab2 зависимости, включая Python с NumPy и SciPy.

## Последовательность повторения

- Сначала см. ../Lab2/README.md. Для Lab3 нужны подготовка инструментов, FFT, Drive, Validator, Host и Native. В STFT используется Cargo-кэш Lab2/FFT. Прежде чем делать повторные запуски в распакованной копии, сохранить оригинальные сводки. Часть скриптов оставляет первый summary.csv, часть перезаписывает сводку. Данные контрольной серии уже лежат в архиве.
- Сравнения описаны в [Band](Band/README.md), [Voices](Voices/README.md), [Convolution](Convolution/README.md), [STFT](STFT/README.md), [Stress](Stress/README.md) и [Memory](Memory/README.md). Измерения запускать поочерёдно на свободном ПК. Не объединять серии с разными бинарниками или настройками.
- В Lean выполнить make.cmd, затем python compare.py при уже собранных Memory/probe.exe и Lab2/Native/native.exe. Сценарий в новых процессах чередует исходную и облегчённую сборки, журнал отключён. Отличается отсутствие массива и кода телеметрии. Проверка звука в подпапке runs/*/equivalence.csv. Повторная сборка может поменять SHA-256 файла.
- Проверки аудио выполняются только с выходом, синтетический сигнал в буфер устройства не попадает. Перед тестом закрыть приложения, занимающие драйвер, если это удобно пользователю. При повторении LiveVST и WASAPI в новой копии каталога прежние CSV останутся в оригинале. В WASAPI используется цепочка C++, в LiveVST — настоящие экземпляры Lean VST3. Выполнить из соответствующего каталога WASAPI/build.cmd либо LiveVST/build.cmd и затем LiveVST/host.exe из LiveVST. Последний тест длится около 30 секунд и использует активный выход iD14. Не путать время DSP с длительностью выхода из режима ожидания.
- Audio/retest.ps1 по умолчанию повторяет проверку Audient USB Audio ASIO Driver с нативным хостом и исходным AiLab из Lab2. Поддерживает также параметр -Driver 'FL Studio ASIO'. При отсутствии заголовков загрузит архив Steinberg ASIO 2.3.4 с проверкой хэша. Запрашивает только два выходных канала, не меняет частоту и буфер. Пример для уже подготовленной папки проекта ниже. Архив содержит исходники, для них нужна предварительная сборка Lab2. При успехе появятся новые CSV с UTC-меткой. Не применять этот сценарий для тестирования круглой задержки.

~~~powershell
Set-Location E:\AiVST\DspLab\Lab3\Audio
.\retest.ps1
~~~

## Источники

[VST3, параметры и автоматизация](https://steinbergmedia.github.io/vst3_dev_portal/pages/Technical+Documentation/Parameters+Automation/Index.html) · [SDK VST3](https://github.com/steinbergmedia/vst3sdk) · [ASIO SDK](https://www.steinberg.net/developers/asiosdk-open/) · [JUCE](https://juce.com/get-juce/) · [FFTW](https://www.fftw.org/faq/section1.html) · [RealFFT](https://github.com/HEnquist/realfft) · [RustFFT](https://github.com/ejmahler/RustFFT). Локальная проверка пути автоматизации относится к juce_audio_plugin_client_VST3.cpp версии JUCE 8.0.6. Ограничения других сборок нужно проверять отдельно.
