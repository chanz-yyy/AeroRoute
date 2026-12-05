@echo off
cd /d "%~dp0"
where python >nul 2>nul
if errorlevel 1 (
    py tools\serve.py
) else (
    python tools\serve.py
)
if errorlevel 1 pause
