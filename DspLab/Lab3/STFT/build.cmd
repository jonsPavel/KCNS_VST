@echo off
setlocal
cd /d "%~dp0"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo || exit /b 1
set "P=%CD%\..\..\Lab2\FFT\build"
if not exist build mkdir build
if not exist build\cargo\registry if exist "%P%\cargo\registry" xcopy "%P%\cargo\registry" "build\cargo\registry\" /q /e /i >nul
set "CARGO_HOME=%CD%\build\cargo"
set "RUSTFLAGS=-C target-cpu=x86-64-v3"
cargo build --frozen --release || exit /b 1
copy /Y "%P%\libfftw3f-3.dll" build\ >nul || exit /b 1
cl /nologo /O2 /std:c++20 /fp:precise /arch:AVX2 /MD /EHsc /I"%P%" stft.cpp /Fobuild\stft.obj /Febuild\stft.exe /link target\release\fftbench.lib "%P%\fftw.lib" userenv.lib ws2_32.lib ntdll.lib bcrypt.lib advapi32.lib kernel32.lib synchronization.lib || exit /b 1
