@echo off
setlocal
cd /d "%~dp0"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo || exit /b 1
set "PATH=%cd%\..\DspLab\Lab2\deps\tools\cmake\data\bin;%PATH%"
set CMAKE_BUILD_PARALLEL_LEVEL=1
set "_CL_=/Z7"
set "_LINK_=/DEBUG:NONE"
if not exist build\Landing.sln cmake -G "Visual Studio 17 2022" -A x64 -B build -S . || exit /b 1
cmake --build build --config Release --target Landing_VST3 -- /nr:false || exit /b 1



