@echo off
setlocal
cd /d "%~dp0..\.."
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo || exit /b 1
if not exist qa-win mkdir qa-win
cl /nologo /utf-8 /O2 /EHsc /std:c++20 /ISource QA\Search\RangeBench.cpp /Foqa-win\RangeBench.obj /Feqa-win\RangeBench.exe || exit /b 1
qa-win\RangeBench.exe
