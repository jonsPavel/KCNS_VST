@echo off
setlocal
cd /d "%~dp0"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo || exit /b 1
set "PATH=%cd%\..\..\Lab2\deps\tools\cmake\data\bin;%cd%\..\..\Lab2\deps\tools\bin;%PATH%"
set CMAKE_BUILD_PARALLEL_LEVEL=1
rustc --edition=2021 --crate-type=staticlib -C panic=abort -C opt-level=3 -C target-cpu=x86-64-v3 -C target-feature=-fma kernels.rs -o rustkernels.lib || exit /b 1
set "_CL_=/Z7"
set "_LINK_=/DEBUG:NONE"
cmake -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Release -B release -S . || exit /b 1
cmake --build release --config Release --target AiLab_VST3 -- /nr:false || exit /b 1




