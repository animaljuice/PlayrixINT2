@echo off
rem Configure + build. Использование: build.bat [debug^|release]  (по умолчанию debug)
rem Работает из обычного cmd: если окружение MSVC не настроено, настраивает его через vswhere.
setlocal
set "PRESET=%~1"
if "%PRESET%"=="" set "PRESET=debug"
pushd "%~dp0"

if defined VSCMD_VER goto :build
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto :no_vs
set "VSPATH="
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -version [17.0^,19.0^) -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSPATH=%%i"
if not defined VSPATH goto :no_vs
call "%VSPATH%\Common7\Tools\VsDevCmd.bat" -arch=amd64 -host_arch=amd64 >nul || goto :do_exit

:build
cmake --preset %PRESET% || goto :do_exit
cmake --build --preset %PRESET% || goto :do_exit
echo Built: build\%PRESET%\bin\match3.exe
goto :do_exit

:no_vs
echo Visual Studio / Build Tools with C++ workload not found. Run setup.bat first.
cmd /c exit 1

:do_exit
popd
exit /b %ERRORLEVEL%