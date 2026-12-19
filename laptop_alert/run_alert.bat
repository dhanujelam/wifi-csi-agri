@echo off
set PORT=%1
if "%PORT%"=="" set PORT=COM9
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0alert_listener.ps1" %PORT%
pause
