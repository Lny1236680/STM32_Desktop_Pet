@echo off
setlocal enabledelayedexpansion
set "MODE=%~1"
if "%MODE%"=="" set "MODE=build"
cd /d "%~dp0"

"C:\Keil_v5\UV4\UV4.exe" -b Project.uvprojx -j0 -o build_vscode.log
set "RC=!errorlevel!"
if exist build_vscode.log type build_vscode.log
if !RC! GEQ 2 (
  echo [ABORT] build failed - not flashing
  exit /b !RC!
)
if /i not "%MODE%"=="flash" exit /b 0

"C:\Keil_v5\UV4\UV4.exe" -f Project.uvprojx -o flash_vscode.log
set "RC=!errorlevel!"
if exist flash_vscode.log type flash_vscode.log
if exist Objects\Project.hex certutil -hashfile Objects\Project.hex MD5
if !RC! GEQ 2 exit /b !RC!
exit /b 0
