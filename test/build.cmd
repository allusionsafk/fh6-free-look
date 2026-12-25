@echo off
setlocal
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath`) do call "%%i\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0"
if not exist ..\obj mkdir ..\obj
lib /nologo /def:xinput1_3.def /machine:x64 /out:..\obj\xi13.lib >nul || exit /b 1
cl /nologo /O2 /MT /EHsc /W3 /std:c++20 /utf-8 fakegame.cpp /Fo:..\obj\ /Fe:..\obj\fakegame.exe /link ..\obj\xi13.lib || exit /b 1
cl /nologo /O2 /MT /EHsc /W1 /std:c++20 /utf-8 realexe.cpp /Fo:..\obj\ /Fe:..\obj\realexe.exe /link /BASE:0x7ff600000000 /DYNAMICBASE:NO user32.lib runtimeobject.lib ole32.lib || exit /b 1
