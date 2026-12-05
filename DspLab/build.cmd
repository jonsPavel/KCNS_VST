@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo || exit /b 1
rustc -Vv > build\versions.txt
rustc --edition=2021 --crate-type=staticlib -C panic=abort -C opt-level=3 -C target-cpu=x86-64-v3 -C target-feature=-fma kernels.rs -o build\rkernels.lib || exit /b 1
cl /c /O2 /EHsc /std:c++20 /arch:AVX2 /fp:precise /MD /Fo:build\ host.cpp kernels.cpp > build\compile.log 2>&1
if errorlevel 1 (type build\compile.log & exit /b 1)
type build\compile.log
if errorlevel 1 exit /b 1
findstr /C:"error " build\compile.log >nul && exit /b 1
link /nologo build\host.obj build\kernels.obj build\rkernels.lib userenv.lib ws2_32.lib ntdll.lib bcrypt.lib advapi32.lib kernel32.lib synchronization.lib psapi.lib /out:build\lab.exe || exit /b 1

