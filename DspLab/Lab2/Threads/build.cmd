@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo || exit /b 1
cl /nologo /O2 /EHsc /std:c++20 /arch:AVX2 /fp:precise /MD /Fo:build\bench.obj /Fe:build\bench.exe bench.cpp || exit /b 1
