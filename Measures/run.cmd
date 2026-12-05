@echo off
cd /d "%~dp0"
if not defined ANALYSIS_PYTHON set "ANALYSIS_PYTHON=python"
if exist E:\ClipMontage\.venv\Scripts\python.exe set "ANALYSIS_PYTHON=E:\ClipMontage\.venv\Scripts\python.exe"
if not exist Chaos\Source\Engine.h python prep.py
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo
cl /O2 /nologo /utf-8 /EHsc /std:c++20 main.cpp && main.exe && "%ANALYSIS_PYTHON%" measure.py

