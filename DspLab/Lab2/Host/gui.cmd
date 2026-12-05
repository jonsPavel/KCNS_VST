@echo off
setlocal
cd /d "%~dp0"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo || exit /b 1
cl /nologo /O2 /std:c++20 /EHsc /MD /bigobj /DNDEBUG /DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 /DJUCE_USE_CURL=0 /DJUCE_WEB_BROWSER=0 /I"..\deps\juce\JUCE-8.0.6\modules" gui.cpp release\AiLab_artefacts\Release\AiLab_SharedCode.lib /Fe:release\gui.exe /link user32.lib gdi32.lib ole32.lib shell32.lib advapi32.lib comdlg32.lib oleaut32.lib uuid.lib || exit /b 1
release\gui.exe
