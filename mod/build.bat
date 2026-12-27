@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0"
if not exist build mkdir build
fxc /nologo /T vs_4_0 /E vs /Vn g_vs /Fh build\menu_vs.h src\menu.hlsl >nul || exit /b 1
fxc /nologo /T ps_4_0 /E ps /Vn g_ps /Fh build\menu_ps.h src\menu.hlsl >nul || exit /b 1
rem "build.bat two": the two-player build for dist, not copied anywhere
if not exist build\two mkdir build\two
if "%1"=="two" (cl /nologo /MP /std:c++17 /O2 /MT /EHsc /W3 /LD /DJT_TWO src\dllmain.cpp src\local_steam.cpp src\party.cpp src\menu.cpp src\multi.cpp src\guard.cpp src\console.cpp /Fobuild\two\ /Fe:build\two\libScePad.dll user32.lib gdi32.lib shell32.lib
  exit /b)
cl /nologo /MP /std:c++17 /O2 /MT /EHsc /W3 /LD src\dllmain.cpp src\local_steam.cpp src\party.cpp src\menu.cpp src\multi.cpp src\guard.cpp src\console.cpp /Fobuild\ /Fe:build\libScePad.dll user32.lib gdi32.lib shell32.lib || exit /b 1
if not exist ..\test\libScePad_orig.dll copy /y ..\Journey\libScePad.dll ..\test\libScePad_orig.dll >nul
echo test copies only> ..\test\JT_TEST_ONLY
copy /y build\libScePad.dll ..\test\libScePad.dll >nul && echo deployed
