@echo off
setlocal
cd /d "%~dp0"
set "PATH=%~dp0..\DspLab\Lab2\deps\tools\cmake\data\bin;%PATH%"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo || exit /b 1
set _CL_=/Z7 /MP6
set _LINK_=/DEBUG:NONE
set CMAKE_BUILD_PARALLEL_LEVEL=1
cmake -S . -B release -G "Visual Studio 17 2022" -A x64 || exit /b 1
cmake --build release --config Release --target Tenement_VST3 -- /m:1 /nr:false || exit /b 1
if errorlevel 1 exit /b 1
xcopy /e /i /y "release\Tenement_artefacts\Release\VST3\Tenement.vst3" "Dist\Tenement.vst3" >nul




