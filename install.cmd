@echo off
setlocal DisableDelayedExpansion
set "id={88165993-9D64-4788-9C8E-AF29316E02C3}"
set "key=HKCU\Software\Classes\CLSID\%id%\InprocServer32"
set "menu=HKCU\Software\Classes\*\shellex\ContextMenuHandlers\OneFormat"
set "reg=%SystemRoot%\System32\reg.exe"
if not exist "%~dp0OneFormat.exe" goto missing
if not exist "%~dp0OneFormatShell.dll" goto missing
"%reg%" add "%key%" /ve /t REG_SZ /d "%~dp0OneFormatShell.dll" /f /reg:64 || exit /b 1
"%reg%" add "%key%" /v ThreadingModel /t REG_SZ /d Apartment /f /reg:64 || exit /b 1
"%reg%" add "%menu%" /ve /t REG_SZ /d "%id%" /f /reg:64 || exit /b 1
echo Installed for current user. Use Show more options on Windows 11. Sign out if needed.
exit /b 0
:missing
echo Place this script beside OneFormat.exe and OneFormatShell.dll.
exit /b 1
