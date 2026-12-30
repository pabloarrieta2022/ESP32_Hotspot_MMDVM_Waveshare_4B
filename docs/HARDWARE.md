# Hardware y cableado

> **Proyecto base:** [ESP32 MMDVM Hotspot — PD2EMC y PD8JO](https://github.com/javastraat/esp32_mmdvm_hotspot). Port comunitario no oficial para Waveshare 4B, por Pablo Arrieta.


[← Inicio](../README.md)

## Placa exacta

Waveshare **ESP32-S3-Touch-LCD-4B**, SKU 32052, ESP32-S3-WROOM-1-N16R8. LCD RGB ST7701 4 pulgadas 480 × 480 con GT911. Wi-Fi 2,4 GHz; 16 MiB flash y 8 MiB PSRAM. La pantalla, touch, expansor TCA9554, PMIC AXP2101, codec ES8311, RTC PCF85063 e IMU QMI8658 son integrados. No se instala otro display.

- [Fotografías, recursos y disposición física oficiales de la placa](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4B)
- [Esquema eléctrico oficial PDF, incluido el conector H3](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-4B/ESP32-S3-Touch-LCD-4B.pdf)
- [Recursos de Waveshare](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4B/Resources-And-Documents)

![Vista frontal oficial](images/official/waveshare-4b-front.webp)

*Fuente de las fotografías: [Waveshare](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4B). No son fotografías del hotspot funcionando.*

## Componentes

- Waveshare 4B N16R8, cable USB de datos y alimentación adecuada por USB-to-UART.
- Módem MMDVM compatible con UART TTL 3,3 V y protocolo soportado por el host (por ejemplo, MMDVM_HS); no asumir equivalencia entre módulos.
- Jumper/cableado de señales, masa común; fuente del módem según su documentación.
- Opcional: parlante 8 Ω / 2 W compatible con el conector MX1.25 de dos pines de esta placa, de acuerdo con Waveshare.

![Fotografía oficial de la placa y conectores](images/official/waveshare-4b-connectors.webp)

La fotografía pertenece al fabricante. La tabla indica señales lógicas; no supone posiciones de pines. **Identificarlas en H3 mediante el esquema oficial y serigrafía de tu revisión.**

| Waveshare H3 | Dirección respecto al ESP32 | Módem |
|---|---|---|
| IO19 / GPIO19 | RX, entrada | TX TTL 3,3 V |
| IO20 / GPIO20 | TX, salida | RX TTL 3,3 V |
| GND | Masa común | GND |
| RESET del módem | No asignado por este perfil | No conectar a un GPIO arbitrario |
| Alimentación | No definida por el firmware | Según la ficha del módem |

> [!WARNING]
> Desconectar alimentación antes de cablear. No llevar 5 V a GPIO19/20; no usar RS-232 de niveles bipolares. El esquema H3 contempla líneas de alimentación e interfaces adicionales: no alimentar desde ellas sin verificar voltaje, corriente, dirección y capacidad. No conectar dos fuentes a una misma salida. No conectar el USB nativo de ESP32 para datos con el módem instalado: USB D−/D+ comparte GPIO19/20. Utilizar siempre **USB TO UART** para carga y monitor. El conector H3 TX0/RX0 pertenece a la consola; no conectar el módem allí.

BOOT es GPIO0. En escritorio, la recuperación de 8 segundos durante funcionamiento sigue reservada. El botón opcional KEY3 se trata como entrada EXIO4; confirmar la revisión y habilitar manualmente. Nunca mantener BOOT durante el encendido salvo para entrar al bootloader. GPIO4 retroiluminación activa en LOW; es parte del diseño fijo, no modificar desde fábrica.

## Distribución flash



| Elemento | Offset | Capacidad |
|---|---|---|
| Bootloader | 0x0 | Antes de tabla |
| Tabla de particiones | 0x8000 | Sector de 4 KiB |
| NVS | 0x9000 | 0x15000 · 84 KiB |
| OTA data | 0x1E000 | 8 KiB |
| App0 | 0x20000 | 6 MiB |
| App1 | 0x620000 | 6 MiB |
| SPIFFS (etiqueta; LittleFS de aplicación) | 0xC20000 | 3,8125 MiB |
| Coredump | 0xFF0000 | 64 KiB |

El archivo fuente autoritativo es [boards/waveshare_4b_16MB.csv](../boards/waveshare_4b_16MB.csv). El instalado por USB establece el layout; una imagen OTA no cambia la tabla.
