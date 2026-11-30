@echo off
cd /d "%~dp0"
powershell.exe -NoProfile -File "%~dp0Build.ps1"
if errorlevel 1 (echo Build failed. Do not install any incomplete files.)
pause
