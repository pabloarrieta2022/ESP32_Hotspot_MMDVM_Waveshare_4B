@echo off
setlocal
cd /d "%~dp0"
set "PORT="
:menu
cls
echo ESP32 MMDVM - WAVESHARE 4B N16R8
echo Puerto: %PORT%
echo.
echo 1. Instalar PlatformIO
echo 2. Listar puertos COM / elegir
echo 3. Compilar
echo 4. Cargar por USB-to-UART
echo 5. Monitor serie 115200
echo 6. Borrar toda la flash (solo migracion o recuperacion)
echo 7. Compilar y generar registro build.log (diagnostico)
echo 0. Salir
set "OPT="
set /p "OPT=Opcion: "
if "%OPT%"=="1" (py -m pip install -U platformio & pause & goto menu)
if "%OPT%"=="2" (py -m platformio device list & set /p "PORT=Puerto COM, ejemplo COM38: " & goto menu)
if "%OPT%"=="3" (py -m platformio run -e waveshare-4b & pause & goto menu)
if "%OPT%"=="4" goto flash
if "%OPT%"=="5" goto monitor
if "%OPT%"=="6" goto erase
if "%OPT%"=="7" goto buildlog
if "%OPT%"=="0" exit /b
goto menu
:buildlog
echo Generando build.log. Puede demorar varios minutos...
py -m platformio --version > "%~dp0build.log" 2>&1
py -m platformio run -e waveshare-4b >> "%~dp0build.log" 2>&1
set "BUILD_RC=%ERRORLEVEL%"
type "%~dp0build.log"
echo Resultado de compilacion: %BUILD_RC%
echo Registro: "%~dp0build.log"
pause
goto menu
:flash
if not defined PORT goto noport
py -m platformio run -e waveshare-4b -t upload --upload-port "%PORT%"
pause
goto menu
:monitor
if not defined PORT goto noport
py -m platformio device monitor --port "%PORT%" --baud 115200
pause
goto menu
:erase
if not defined PORT goto noport
echo ATENCION: borra TODO, firmware, preferencias, LittleFS y particiones.
echo Exporte datos antes de continuar. Despues cargar firmware por USB-to-UART.
set "CONF="
set /p "CONF=Escriba BORRAR para confirmar: "
if not "%CONF%"=="BORRAR" goto menu
py -m platformio run -e waveshare-4b -t erase --upload-port "%PORT%"
pause
goto menu
:noport
echo Primero elija el COM correcto con opcion 2.
pause
goto menu
