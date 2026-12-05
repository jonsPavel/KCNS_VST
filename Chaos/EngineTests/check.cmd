@echo off
setlocal
cd /d "%~dp0"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo || exit /b 1
cl /std:c++20 /EHsc /O2 /fp:precise /MD /W4 /nologo check.cpp /Fe:check.exe || exit /b 1
check.exe
