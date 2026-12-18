@echo off
setlocal DisableDelayedExpansion
set "reg=%SystemRoot%\System32\reg.exe"
set "failed=0"
for %%K in ("HKCU\Software\Classes\*\shellex\ContextMenuHandlers\OneFormat" "HKCU\Software\Classes\CLSID\{88165993-9D64-4788-9C8E-AF29316E02C3}") do (
    "%reg%" query "%%~K" /reg:64 >nul 2>&1
    if not errorlevel 1 "%reg%" delete "%%~K" /f /reg:64 || set "failed=1"
)
if "%failed%"=="1" exit /b 1
echo Unregistered for current user. Sign out if Explorer still holds the DLL.
exit /b 0
