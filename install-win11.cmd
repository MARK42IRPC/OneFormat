@echo off
setlocal
cd /d "%~dp0"
for %%F in (OneFormat.exe OneFormatModern.dll OneFormatMenu.exe package\AppxManifest.xml) do if not exist "%%F" goto fail
powershell.exe -NoProfile -Command "$ErrorActionPreference='Stop'; $d=(Get-Location).Path; Add-AppxPackage -Register (Join-Path $d 'package\AppxManifest.xml') -ExternalLocation $d; $p=Get-AppxPackage -Name OneFormat.ExplorerPreview; if(!$p -or $p.Status -ne 'Ok'){exit 1}"
if errorlevel 1 goto fail
call "%~dp0uninstall.cmd"
if errorlevel 1 echo Classic extension cleanup incomplete.
echo Windows 11 menu registered. Sign out and back in if needed.
pause
exit /b 0
:fail
echo Registration failed. Check Developer Mode and required files. Classic menu unchanged.
pause
exit /b 1
