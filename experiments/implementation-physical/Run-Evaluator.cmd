@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Run-Evaluator.ps1" %*
exit /b %ERRORLEVEL%
