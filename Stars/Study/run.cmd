@echo off
setlocal
cd /d "%~dp0"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo || exit /b 1
cl /nologo /std:c++20 /O2 /fp:precise /EHsc /utf-8 /MD test.cpp /Feprobe.exe /Foprobe.obj || exit /b 1
probe.exe || exit /b 1
python -B report.py || exit /b 1
