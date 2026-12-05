@echo off
setlocal
cd /d "%~dp0"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo || exit /b 1
set "VALIDATOR=..\..\..\DspLab\Lab2\Validator"
if not "%CHAOS_SDK_ROOT%"=="" set "VALIDATOR=%CHAOS_SDK_ROOT%"
set "SDK=%VALIDATOR%\sdk"
set "H=%SDK%\public.sdk\source\vst\hosting"
if not exist bin mkdir bin
cl /nologo /std:c++17 /O2 /MD /EHsc /DNDEBUG /DRELEASE=1 /DSMTG_RENAME_ASSERT=1 /D_UNICODE /D_CRT_SECURE_NO_WARNINGS /I"%SDK%" host.cpp "%H%\module_win32.cpp" "%H%\plugprovider.cpp" "%SDK%\public.sdk\source\common\memorystream.cpp" /Fo:bin\ /Fe:bin\check.exe /link /libpath:"%VALIDATOR%\vs64\lib\Release" sdk_hosting.lib sdk_common.lib base.lib pluginterfaces.lib kernel32.lib user32.lib gdi32.lib winspool.lib shell32.lib ole32.lib oleaut32.lib uuid.lib comdlg32.lib advapi32.lib || exit /b 1

