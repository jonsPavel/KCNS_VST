# KillingCNS · Afterlight Night HQ 1.0.0

[Скачать VST3 для Windows x64](https://github.com/jonsPavel/KCNS_VST/raw/refs/heads/afterlight-hq-1.0.0/Downloads/Afterlight-HQ-1.0.0-Win64.zip) · [Демо WAV](https://github.com/jonsPavel/KCNS_VST/raw/refs/heads/afterlight-hq-1.0.0/Downloads/Night-HQ-Final.wav) · [Полные исходники и тесты](https://github.com/jonsPavel/KCNS_VST/raw/refs/heads/afterlight-hq-1.0.0/Downloads/Afterlight-Night-HQ-100-Source.zip)

![Окно Afterlight Night HQ](View0.png)

Оптический компрессор с памятью фразы, раздельной окраской входа и выхода и переключаемой нагрузкой выходного каскада. Начни с пресета «Голос / Тихая строка». Выровняй громкость и сравни в A/B, как «Контур» меняет окончание слова.

## Установка

Закрой DAW, распакуй весь ZIP и запусти Install.cmd от имени администратора. Установщик принимает чистую установку или известную 0.9.9 HQ с резервной копией. В FL Studio запусти поиск плагинов и добавь эффект в слот микшера. Перед пересохранением старой сессии сделай копию.

Компактный ZIP содержит плагин, установщик, документацию и лицензию JUCE. Аудиопример скачивается отдельно. Архивные демо предыдущих версий, упомянутые в руководстве, сюда не включены.

## Что слушать

В демо каждые четыре секунды повторяется синтетическая партия с одинаковым RMS. Сначала звучит исходник, с 4 с включена компрессия с окраской, с 8 с добавлен «Контур», с 12 с добавлена «Нагрузка».

[Измерения и методика](Night-HQ-100.md) · [English guide](README-EN.txt)

Steinberg Validator 47/47, pluginval 5 с GUI и 10 без GUI, DawDreamer 27/27. Задержка 56 отсчётов. Живой мониторинг и FL Studio пока не проверены. Для записи начни с 4×.

## Сборка

Из корня проекта в Developer PowerShell для Visual Studio 2022 с Desktop C++, CMake 3.22+ и JUCE 8.0.6 выполни команды, подставив путь к JUCE.

```powershell
cmake -S AfterlightHQ -B AfterlightHQ/release -G "Visual Studio 17 2022" -A x64 -DJUCE_PATH=C:/SDK/JUCE
cmake --build AfterlightHQ/release --config Release --target Afterlight_VST3
```

В основной ветке лежат код плагина и выбранные проверки. Для воспроизведения лабораторных тестов скачай полный архив исходников с ReferenceHost и BUILD.md. Сторонние SDK и старые бинарные сборки предоставляются отдельно от кода.

SHA-256 компактного ZIP · `9612eef145229cd526e03b3195688fd2c0c8b4e02ca9fc9b68a256b734d73cee`
