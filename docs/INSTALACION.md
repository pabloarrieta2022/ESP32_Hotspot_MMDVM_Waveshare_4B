# Instalación de cero · v0.12.0

> **Proyecto base:** [ESP32 MMDVM Hotspot — PD2EMC y PD8JO](https://github.com/javastraat/esp32_mmdvm_hotspot). Port comunitario no oficial para Waveshare 4B, por Pablo Arrieta.


[← Inicio](../README.md) · [Hardware y cableado](HARDWARE.md)

![Dos rutas de instalación](images/instalacion.png)

Esta guía usa únicamente la Waveshare ESP32-S3-Touch-LCD-4B N16R8. No usar en otras variantes; aunque tengan el mismo SoC pueden cambiar panel, touch, expansor y pines.

## Preparación

1. Identificar el puerto rotulado **USB TO UART** usando la fotografía oficial enlazada en [Hardware](HARDWARE.md), no el puerto USB nativo. Usa un cable USB de datos.
2. Para Windows, instalar [Python 3.11 o 3.12 de 64 bits](https://www.python.org/downloads/) y asegurarse de disponer del lanzador `py`. Instalar el controlador oficial de la interfaz USB-UART si Windows no detecta el COM ([Waveshare](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4B)). En Administrador de dispositivos > Puertos (COM y LPT), comprobar qué puerto aparece al conectar/desconectar.
3. Cerrar PuTTY, Arduino IDE Monitor Serial y cualquier otro proceso que tenga abierto el puerto. Para probar por primera vez, mantener el módem sin alimentación o desconectado; conectar el módem según [Hardware](HARDWARE.md) antes de las pruebas de radio, con alimentación desconectada.
4. Si hay firmware o datos que conservar, hacer respaldo de configuración, archivos y firmware antes de instalar. El borrado TOTAL es destructivo, y escribir una imagen inicial puede sobrescribir el contenido de los sectores cubiertos. Para una placa con tabla desconocida (incluido firmware de fábrica), el camino más limpio es respaldar y borrar una vez. Si ya se encuentra vacía, omitir ERASE.

El ejemplo usa **COM38**; sustituirlo por el COM real en todos los comandos. En Linux puede ser `/dev/ttyUSB0`; en macOS `/dev/cu.usbserial-...`. En Linux puede requerirse pertenecer al grupo que controla el puerto serial y cerrar la sesión/reingresar; no ejecutar la compilación como root.

> **v0.12.0:** esta entrega es únicamente de fuentes. Vaya a la sección 2 para compilar. Las instrucciones de imágenes precompiladas se conservan para releases que sí incluyan binarios. No utilice binarios de versiones anteriores como si fueran v0.12.0.

## 1. Instalación con binario precompilado (referencia futura)

**No disponible como descarga en esta entrega de fuentes.** Esta opción se documenta para una futura compilación validada del mismo tag; si solo tienes el ZIP actual, continúa en [Compilar](#2-compilar-el-código-desde-cero-con-platformio).

Descomprimir el paquete de firmware del release en, por ejemplo, `C:\MMDVM-4B\firmware`. Verificar que están presentes `firmware.factory.bin`, `firmware.bin`, `SHA256SUMS.txt` y la documentación.

### Instalar herramientas en Windows (CMD)

```cmd
py -m pip install "esptool>=5,<6"
py -m serial.tools.list_ports
cd /d C:\MMDVM-4B\firmware
certutil -hashfile firmware.factory.bin SHA256
```

Comparar ese resultado con SHA256SUMS.txt en el paquete. Con el chip conectado es posible consultar:

```cmd
py -m esptool --chip esp32s3 --port COM38 flash-id
```

Si indica otro chip o tamaño distinto de 16 MiB, no continuar. PSRAM se confirma en el log de arranque, no con flash-id.

### Borrado opcional para comenzar desde cero

> [!CAUTION]
> El comando siguiente elimina **firmware, configuración NVS, archivos y tabla de particiones**. Usarlo solo al instalar sobre una tabla desconocida o restaurar de cero, después de respaldar. No forma parte de cada actualización.

```cmd
py -m esptool --chip esp32s3 --port COM38 erase-flash
```

### Grabar la imagen completa

```cmd
py -m esptool --chip esp32s3 --port COM38 --baud 460800 write-flash 0x0 firmware.factory.bin
```

Esperar la comprobación de escritura. Si la conexión falla, intentar 115200 en vez de 460800. No cambiar offsets, flash mode o frecuencia por ensayo. Si no entra en modo descarga, mantener BOOT, realizar un ciclo de apagado/encendido, soltar BOOT una vez iniciada la conexión de esptool. Después de grabar, reiniciar sin mantener BOOT.

En CMD, abrir monitor con pyserial (instalado como dependencia de esptool):

```cmd
py -m serial.tools.miniterm COM38 115200
```

Salir con Ctrl+]. Ver versión interna `20261221_W4B_0.12.0_FULL_TOUCH_RC`, PSRAM y estado del LCD/Wi-Fi; no esperar detección del módem si está desconectado.

El repositorio incluye MMDVM_4B_Manager.bat como menú opcional para compilar y cargar desde Windows. Los comandos anteriores son la referencia para la instalación inicial con binarios.

## 2. Compilar el código desde cero con PlatformIO

### Descargar

- GitHub: botón **Code → Download ZIP** o clonar el repositorio publicado, preferentemente el tag `v0.12.0-rc` cuando se cree. No descargar archivos .ino aislados.
- Descomprimir, por ejemplo, en `C:\MMDVM-4B\source`. Asegurar que `platformio.ini`, `esp32_mmdvm_hotspot.ino`, `boards\`, `src\`, `lib\` están al mismo nivel. Mantener una ruta corta sin caracteres especiales.

### Windows CMD (recomendado)

```cmd
cd /d C:\MMDVM-4B\source
py -m pip install "platformio==6.1.19"
py -m platformio --version
py -m platformio device list
py -m platformio run -e waveshare-4b
```

La plataforma está fijada a **pioarduino 55.03.38 / Arduino-ESP32 3.3.8**, entorno exclusivo `waveshare-4b`. La primera compilación descarga toolchain, framework y SDK: reservar varios GB y permitir acceso a los servidores de dependencias. Puede demorar. No cambiar Arduino core a voluntad. Las bibliotecas están versionadas en `lib/`.

Al finalizar debe verse SUCCESS. Los archivos se encuentran en:

```text
.pio/build/waveshare-4b/
  firmware.bin
  firmware.factory.bin
  bootloader.bin
  partitions.bin
  firmware.elf
```

El binario factory combinado lo genera pioarduino. No utilizar `.elf` como imagen OTA. Opcionalmente usar la aplicación [VS Code](https://code.visualstudio.com/) con extensión PlatformIO IDE, abrir la carpeta raíz, ejecutar Project Tasks > waveshare-4b > General > Build; requiere misma plataforma. No es necesario Arduino IDE.

### Cargar compilación propia por USB-to-UART

Si ya respaldaste y decidiste borrar por tabla desconocida:

```cmd
py -m platformio run -e waveshare-4b -t erase --upload-port COM38
```

Después:

```cmd
py -m platformio run -e waveshare-4b -t upload --upload-port COM38
py -m platformio device monitor --port COM38 --baud 115200
```

Cerrar monitor con Ctrl+C o Ctrl+] según terminal. El archivo de configuración posiciona boot_app0 en 0x1E000, respetando NVS. El upload instala el sistema y selecciona app0; no utilizar los offsets de placas genéricas.

### Linux / macOS

```bash
cd /ruta/a/ESP32-MMDVM-Waveshare-4B
python3 -m venv .venv
source .venv/bin/activate
python -m pip install "platformio==6.1.19"
python -m platformio device list
python -m platformio run -e waveshare-4b
python -m platformio run -e waveshare-4b -t upload --upload-port /dev/ttyUSB0
python -m platformio device monitor --port /dev/ttyUSB0 --baud 115200
```

Sustituir el dispositivo por el real, inclusive en macOS. Las pruebas automatizadas se han ejecutado en Linux, no en Windows/macOS físicos. Para recuperar compilación: `py -m platformio run -e waveshare-4b -t clean` y volver a compilar; no es un borrado de flash.

## 3. Primera configuración táctil / Wi-Fi

![Acceso inicial y QR](images/primer-inicio.png)

Al arrancar por vez primera, si no hay redes guardadas se habilita SoftAP. Puede aparecer QR de Wi-Fi; en caso contrario acceder desde Red > QR o Sistema > Configurar Wi-Fi. Escanear redes 2,4 GHz, seleccionar la tuya, tipear clave. Si usas Android con QR, permanece en la red sin Internet mientras configuras.

| Fábrica (cambiar) | Valor |
|---|---|
| SSID SoftAP | MMDVM-4B-Setup |
| Clave SoftAP | mmdvm1234 |
| URL web en AP | http://192.168.4.1 |
| Usuario si hay login | admin |
| Clave web de fábrica | pi-star |

Desde LAN, utilizar IP que muestra la propia pantalla. Completar asistente web (si aparece). Cambiar credenciales SoftAP/web y deshabilitar AP manual cuando no se use. Los valores de ejemplo no son credenciales de ninguna red real. Configurar indicativo, ID, modo, máster/reflector, credenciales y frecuencias adecuadas. Comprueba que la radio cumpla tus condiciones de licencia. No activar transmisión con identidad N0CALL ni valores de demostración.

### OTA web posterior

Con la tabla W4B correcta instalada y radio inactiva, exportar ajustes, abrir **System → Firmware**, seleccionar solo `firmware.bin`, validar y activar. No elegir `firmware.factory.bin`. Se valida chip, estructura, hash e identificador de placa; no es firma criptográfica del publicador. Esperar al menos 120 s con pantalla/red listas antes de reiniciar. El retorno a otra partición requiere imagen W4B válida; recuperación automática depende del bootloader. Para recuperación física repetir instalación completa únicamente tras evaluar el respaldo. ArduinoOTA opcional requiere contraseña segura y la herramienta del proyecto; usar OTA web como ruta normal.

## Referencias

- [Waveshare: Firmware Flashing and Erasing](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4B/Firmware-Flashing)
- [PlatformIO run](https://docs.platformio.org/en/latest/core/userguide/cmd_run.html)
- [Espressif esptool: comandos básicos](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/esptool/basic-commands.html)
