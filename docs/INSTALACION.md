# Instalación y actualización · Release 1.0.0

[Inicio](../README.md) · [Hardware](HARDWARE.md)

Este firmware está destinado únicamente a la Waveshare **ESP32-S3-Touch-LCD-4B N16R8**. Nunca instale binarios de otra placa, aunque utilice el mismo procesador.

## 1. Instalación desde el navegador

![Foto oficial de conectores](images/official/waveshare-4b-connectors.webp)

*Imagen oficial de Waveshare. Utilizar USB TO UART.*

1. Desconecte el módem con la alimentación apagada. Conecte la placa con un cable **USB de datos** al puerto **USB TO UART**.
2. En una computadora, abra [WebFlasher](https://pabloarrieta2022.github.io/ESP32_Hotspot_MMDVM_Waveshare_4b/) mediante Chrome o Edge con soporte Web Serial. Cierre monitores serie y aplicaciones que usen el puerto.
3. Confirme modelo físico exacto y respaldo: esta instalación puede borrar o reemplazar la configuración. El instalador alternativo borra toda la Flash, NVS y archivos incluidos. Si ya tiene el hotspot operativo, use OTA.
4. Pulse **Conectar dispositivo** y seleccione el puerto. Verifica la imagen por SHA-256 y la familia ESP32-S3. Si querés verificar además los 16 MiB de Flash, usá el instalador alternativo de la misma página; el modelo LCD/PSRAM se confirma físicamente.
5. Una vez verificado el SHA-256 del archivo, pulse **Instalar firmware**. No desconecte hasta completar la escritura y verificación.
6. El equipo reinicia; si no lo hace automáticamente, reinicie normalmente, sin BOOT pulsado. La pantalla de presentación dura aproximadamente 6 s si está habilitada.
7. Si no había configuración, asóciese al SoftAP indicado por el LCD/QR o configure desde Menú → Red. Complete indicativo/ID y frecuencia de operación; conecte el módem con el equipo apagado.

![Captura real del WebFlasher](images/webflasher-real.png)

*Captura del instalador alternativo ejecutado en un navegador sin hardware conectado.*

Si no aparece el puerto, compruebe el cable y el controlador USB-UART de la placa. Para entrar manualmente al modo descarga, mantenga BOOT mientras conecta alimentación al puerto UART y suéltelo. No utilice el USB nativo con GPIO19/20 ocupados.

## 2. OTA desde una instalación funcional

Esta ruta conserva la configuración cuando la tabla de particiones W4B ya es compatible.

1. Guarde un respaldo de la configuración y asegúrese de tener a mano el firmware anterior.
2. Descargue el archivo [firmware.bin](https://github.com/pabloarrieta2022/ESP32_Hotspot_MMDVM_Waveshare_4b/releases/download/v1.0.0/firmware.bin). No use `firmware.factory.bin` ni un ZIP.
3. Entre como administrador al panel IP del hotspot → **System → Firmware**.
4. Con radio en reposo, seleccione el archivo y pulse **Subir y validar**. Por defecto se transmite de forma directa; se puede elegir staging PSRAM si hay espacio contiguo suficiente.
5. El LCD indica recepción, escritura y verificación. Por seguridad, la señal RGB se detiene durante el acceso a Flash; es posible una pausa negra breve o prolongada según el tamaño y método. La web muestra progreso y tiempo de espera. No vuelva a enviar el archivo automáticamente ni corte alimentación.
6. Al verificar la imagen aparece **Imagen lista: autorice desde la web**. Confirme **Activar y reiniciar** desde el navegador. La selección de arranque requiere otra breve escritura protegida.
7. Espere al menos 60 s con el LCD listo y radio en reposo. La nueva aplicación confirma automáticamente el arranque cuando es seguro; si sigue pendiente, pulse **Confirmar arranque** en Firmware. No reinicie repetidamente hasta confirmar.
8. Compruebe versión `20261230_W4B_1.0.0_RELEASE1` en Sistema. Si no termina, revise [diagnóstico](DIAGNOSTICO.md).

La autorización para activar la imagen se mantiene en la web; no se añadió un botón táctil que pueda activar por accidente. La protección comprueba integridad y marcador de placa, pero el marcador no es una firma criptográfica del desarrollador. Descargue solo del repositorio de este proyecto.

## 3. USB manual o compilación

### Archivos

| Archivo | Uso |
|---|---|
| `firmware.bin` | Aplicación para OTA |
| `firmware.factory.bin` | Imagen inicial completa, offset 0x0 |
| `SHA256SUMS.txt` | Integridad de archivos |
| `bootloader.bin`, `partitions.bin`, `boot_app0.bin` | Componentes para desarrollo/recuperación |

Los binarios se distribuyen desde el repositorio y la Release 1. Para nueva instalación, se recomienda el WebFlasher. Para una placa con layout W4B conocido, el paquete USB de recuperación permite restaurar la partición de aplicación y otadata preservando NVS, sin borrar Flash completa.

### Compilar en Windows con PlatformIO

Instale Python 3.11/3.12 de 64 bits y use una terminal CMD abierta en la raíz del código fuente (donde se encuentra `platformio.ini`).

```cmd
py -m pip install platformio==6.1.19
py -m platformio run -e waveshare-4b
py tools\stage_release.py
```

Los binarios compilados quedan en `.pio/build/waveshare-4b/` y las imágenes validadas en `bin/`. En Linux use `python3` y barras normales. El entorno fija Arduino ESP32 3.3.8 y pioarduino 55.03.38; las bibliotecas del proyecto están incluidas.

Para grabar una placa **desde cero** con imagen factory, instalación manual opcional:

```cmd
py -m pip install "esptool>=5,<6"
py -m serial.tools.list_ports
py -m esptool --chip esp32s3 --port COM38 flash-id
```

Sustituya COM38 por el puerto encontrado. Debe detectar ESP32-S3, 16 MiB. **Borrar es destructivo**: respaldar antes.

```cmd
py -m esptool --chip esp32s3 --port COM38 erase-flash
py -m esptool --chip esp32s3 --port COM38 --baud 460800 write-flash 0x0 bin\firmware.factory.bin
```

Si falla la comunicación, pruebe 115200 y el modo BOOT. Si el firmware ya es funcional, no borre: use OTA. Para comprobar el log, `py -m platformio device monitor -b 115200`; cierre el monitor antes de flashear.
