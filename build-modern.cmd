@echo off
setlocal
cd /d "%~dp0"
call "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" || exit /b 1
cl /nologo /std:c++20 /utf-8 /EHsc /O2 /MT /DMODERN /LD shell.cpp /Fo:modern.obj /Fe:OneFormatModern.dll /link /NOIMPLIB shlwapi.lib || exit /b 1
cl /nologo /std:c++20 /utf-8 /EHsc /O2 /MT popup.cpp /Fe:OneFormatMenu.exe /link /subsystem:windows || exit /b 1
echo Use install-win11.cmd with Developer Mode enabled.
