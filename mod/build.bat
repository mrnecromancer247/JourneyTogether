@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0"
if not exist build mkdir build
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /LD src\dllmain.cpp src\local_steam.cpp src\party.cpp src\multi.cpp src\guard.cpp src\console.cpp /Fobuild\ /Fe:build\libScePad.dll user32.lib shell32.lib || exit /b 1
if not exist ..\test\libScePad_orig.dll copy /y ..\Journey\libScePad.dll ..\test\libScePad_orig.dll >nul
echo test copies only> ..\test\JT_TEST_ONLY
copy /y build\libScePad.dll ..\test\libScePad.dll >nul && echo deployed
