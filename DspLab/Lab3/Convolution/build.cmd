@echo off
setlocal
cd /d "%~dp0"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo || exit /b 1
if not exist build mkdir build
set "D=..\..\Lab2\FFT\build"
if not exist "%D%\fftw3.h" exit /b 2
cl /nologo /std:c++20 /O2 /arch:AVX2 /fp:precise /EHsc /MD /D_CRT_SECURE_NO_WARNINGS /I"%D%" /Fo:build\bench.obj bench.cpp "%D%\fftw.lib" /Fe:build\bench.exe || exit /b 1
copy /y "%D%\libfftw3f-3.dll" build\ >nul || exit /b 1
