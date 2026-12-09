@echo off
setlocal
set "CLI=C:\Users\ASUS\AppData\Local\stm32cube\bundles\programmer\2.23.0\bin\STM32_Programmer_CLI.exe"
cd /d "%~dp0"
"%CLI%" -c port=SWD -w ".\Objects\Project.hex" -v -rst
exit /b %ERRORLEVEL%
