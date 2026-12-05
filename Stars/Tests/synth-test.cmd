@echo off
setlocal
cd /d "%~dp0"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo || exit /b 1
cl /nologo /O2 /MD /EHsc /std:c++20 /W4 SynthTest.cpp /Fo:..\build\SynthTest.obj /Fe:..\build\SynthTest.exe || exit /b 1
..\build\SynthTest.exe > synth-results.txt || exit /b 1
type synth-results.txt
