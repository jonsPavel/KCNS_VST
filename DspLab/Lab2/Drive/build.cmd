@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo || exit /b 1
cl /std:c++20 /O2 /fp:precise /arch:AVX2 /EHsc /MD /Fo:build\drive.obj /Fe:build\drive.exe drive.cpp || exit /b 1
