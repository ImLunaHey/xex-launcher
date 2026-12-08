@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0enable-ssh.ps1"
echo.
if errorlevel 1 echo SSH SETUP FAILED with exit code %errorlevel%
pause
