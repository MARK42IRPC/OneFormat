@echo off
setlocal
cd /d "%~dp0"
call "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" || exit /b 1
rc /nologo app.rc || exit /b 1
cl /nologo /std:c++20 /utf-8 /O2 /MT /EHsc /DUNICODE /D_UNICODE /c main.cpp
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /utf-8 /O2 /MT /EHsc /DUNICODE /D_UNICODE engine.cpp main.obj app.res /Fe:OneFormat.exe /link /manifest:no /subsystem:windows user32.lib comdlg32.lib shell32.lib comctl32.lib || exit /b 1
cl /nologo /std:c++20 /utf-8 /EHsc /O2 /MT /W4 /WX /LD shell.cpp /Fe:OneFormatShell.dll /link /WX /NOIMPLIB
