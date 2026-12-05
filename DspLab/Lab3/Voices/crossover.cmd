@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo || exit /b 1
cl /nologo /EHsc /O2 /std:c++20 /arch:AVX2 /fp:precise /MD /Fo:build\crossover.obj /Fe:build\crossover.exe crossover.cpp || exit /b 1
build\crossover.exe > build\crossover.csv || exit /b 1
type build\crossover.csv
