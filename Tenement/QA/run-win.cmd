@echo off
setlocal
cd /d "%~dp0.."
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo || exit /b 1
if not exist qa-win mkdir qa-win
for %%f in (Forecast\Test Search\Test BusReview\Test Phrases\Test Ensemble\Test Vocal\Test Long\Test Controls\Test Relay\Test Voice\Test DrumKey\Test Opt\Test Opt\Precision Temporal Balance\Stability Core\Check) do (
  echo %%f
  cl /nologo /utf-8 /O2 /EHsc /std:c++20 /bigobj /DSTABLE /DUPDATED /ISource QA\%%f.cpp /Foqa-win\test.obj /Feqa-win\test.exe /link /STACK:16777216 || exit /b 1
  qa-win\test.exe qa-win\result.raw || exit /b 1
)
echo ALL PASSED
