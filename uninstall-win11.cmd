@echo off
powershell.exe -NoProfile -Command "$ErrorActionPreference='Stop'; Get-AppxPackage -Name OneFormat.ExplorerPreview | Remove-AppxPackage"
if errorlevel 1 exit /b 1
echo Windows 11 menu removed. Run install.cmd to restore the classic menu if desired.
pause
