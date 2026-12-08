@echo off
powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%~dp0audit-xdk.ps1"
echo.
echo The audit is complete. You can close this window.
pause
