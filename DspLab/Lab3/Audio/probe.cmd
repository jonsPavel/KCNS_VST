@echo off
setlocal
cd /d "%~dp0"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo || exit /b 1
cl /nologo /O2 /EHsc /std:c++20 /I"sdk\ASIOSDK\common" probe.cpp ole32.lib advapi32.lib user32.lib || exit /b 1
probe.exe "Audient USB Audio ASIO Driver"
