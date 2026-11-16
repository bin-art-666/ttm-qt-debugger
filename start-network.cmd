@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\start-ttm.ps1" -Transport tcp
if errorlevel 1 pause
