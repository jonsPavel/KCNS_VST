@echo off
setlocal
cd /d "%~dp0"
set "CARGO_HOME=%CD%\build\cargo"
set "RUSTFLAGS=-C target-cpu=x86-64-v3"
set "PATH=%CD%\..\deps\tools\cmake\data\bin;%PATH%"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo || exit /b 1
python prepare.py || exit /b 1
cargo fetch --locked || exit /b 1
cargo build --frozen --release || exit /b 1
lib /nologo /machine:x64 /def:build\libfftw3f-3.def /out:build\fftw.lib || exit /b 1
set "VARIANT=cmake"
set "CLASSIC=OFF"
if "%1"=="classic" set "VARIANT=classic"
if "%1"=="classic" set "CLASSIC=ON"
set "CL=/MP3"
cmake -S . -B build\%VARIANT% -G "Visual Studio 17 2022" -A x64 -DKFR_CLASSIC_FFT=%CLASSIC% || exit /b 1
cmake --build build\%VARIANT% --config Release --target fft_lab --parallel 3 || exit /b 1
