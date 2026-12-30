@echo off
rem Установка тулчейна (MSVC Build Tools, CMake, Ninja, Git) и первая сборка.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0setup.ps1" %*
if %ERRORLEVEL% neq 0 pause
exit /b %ERRORLEVEL%