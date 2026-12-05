@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo
cl /nologo /O2 /fp:precise /EHsc /std:c++20 /D_CRT_SECURE_NO_WARNINGS probe.cpp /Fe:cpp.exe || exit /b 1
rustc --edition=2021 -O probe.rs -o rs.exe || exit /b 1
cl /nologo /O2 /fp:precise /std:c17 /D_CRT_SECURE_NO_WARNINGS cprobe.c /Fe:c.exe || exit /b 1
