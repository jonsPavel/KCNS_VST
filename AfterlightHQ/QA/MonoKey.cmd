@echo off
setlocal
cd /d "%~dp0"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo || exit /b 1
cl /nologo /std:c++20 /O2 /bigobj /MD /EHsc /utf-8 /DJUCE_MODAL_LOOPS_PERMITTED=1 /DNDEBUG /DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 /DJUCE_USE_CURL=0 /DJUCE_WEB_BROWSER=0 /DJUCE_VST3_CAN_REPLACE_VST2=0 /DJUCE_STANDALONE_APPLICATION=0 /I"..\..\DspLab\Lab2\deps\juce\JUCE-8.0.6\modules" MonoKey.cpp "..\release\Afterlight_artefacts\Release\Afterlight Night HQ_SharedCode.lib" /Fe:MonoKey.exe /Fo:MonoKey.obj /link user32.lib gdi32.lib ole32.lib shell32.lib advapi32.lib comdlg32.lib oleaut32.lib uuid.lib winmm.lib || exit /b 1
MonoKey.exe
exit /b %errorlevel%
