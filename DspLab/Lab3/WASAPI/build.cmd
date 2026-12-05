@echo off
setlocal
cd /d "%~dp0"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo || exit /b 1
cl /std:c++20 /EHsc /O2 /fp:precise /arch:AVX2 /MD /nologo silent.cpp ..\..\Lab2\Host\kernels.cpp /Fe:silent.exe /link ole32.lib uuid.lib propsys.lib || exit /b 1
silent.exe
