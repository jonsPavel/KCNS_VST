@echo off
setlocal
cd /d "%~dp0"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo || exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /D_CRT_SECURE_NO_WARNINGS probe.cpp || exit /b 1
probe.exe
