@echo off
setlocal
cd /d "%~dp0.."
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo || exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /utf-8 Tests\Influence.cpp /Fe:build\Influence.exe /Fo:build\Influence.obj || exit /b 1
build\Influence.exe
