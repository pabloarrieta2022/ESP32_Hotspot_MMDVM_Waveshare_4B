@echo off
setlocal
cd /d "%~dp0"
py --version
if errorlevel 1 goto error
py -m pip install "esptool==5.2.0"
if errorlevel 1 goto error
py recuperar_ota.py
set RESULT=%ERRORLEVEL%
echo.
pause
exit /b %RESULT%
:error
echo No se pudo iniciar Python/esptool. Instala Python 3 y vuelve a intentar.
pause
exit /b 1
