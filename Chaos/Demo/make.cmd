@echo off
setlocal
cd /d "%~dp0"
if not exist work mkdir work
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo || exit /b 1
cl /nologo /O2 /fp:precise /EHsc /utf-8 /std:c++20 /MD /Fowork\render.obj /Fework\render.exe render.cpp || exit /b 1
if "%~1"=="build" exit /b 0
set "PY=E:\ClipMontage\.venv\Scripts\python.exe"
if not exist "%PY%" set "PY=python"
"%PY%" -B demo.py || exit /b 1
