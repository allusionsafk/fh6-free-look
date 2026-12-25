@echo off
rem Needs the free Visual Studio Build Tools (C++). Makes dist\FreeLook.addon64
setlocal
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath`) do call "%%i\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0"
if not exist dist mkdir dist
if not exist obj mkdir obj
rc /nologo /fo obj\version.res src\version.rc || exit /b 1
cl /nologo /LD /O2 /MT /EHsc /W4 /wd4127 /wd4201 /wd4459 /std:c++20 /utf-8 /guard:cf src\freelook.cpp /Fo:obj\ obj\version.res /link /OUT:dist\FreeLook.addon64 /IMPLIB:obj\freelook.lib /DYNAMICBASE /NXCOMPAT kernel32.lib user32.lib runtimeobject.lib ole32.lib || exit /b 1
