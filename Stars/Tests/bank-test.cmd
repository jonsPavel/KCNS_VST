@echo off
setlocal
cd /d "%~dp0"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo || exit /b 1
cl /nologo /O2 /MD /EHsc /std:c++20 /utf-8 /W4 BankTest.cpp /Fo:..\build\BankTest.obj /Fe:..\build\BankTest.exe || exit /b 1
..\build\BankTest.exe > bank-results.txt || exit /b 1
type bank-results.txt

