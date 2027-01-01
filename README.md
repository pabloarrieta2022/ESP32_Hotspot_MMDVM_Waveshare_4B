<div align="center">

<img src="docs/images/logos/esp32-mmdvm-hotspot.png" width="200" alt="Logo del proyecto ESP32 MMDVM Hotspot">

# ESP32 MMDVM Hotspot · Waveshare 4B

**Release 1.0.0 · By Pablo Arrieta © 2027**

Hotspot de radio digital y terminal de voz autónomo para Waveshare ESP32-S3-Touch-LCD-4B

[**Instalar desde el navegador**](https://pabloarrieta2022.github.io/ESP32_Hotspot_MMDVM_Waveshare_4B/) · [**Descargar OTA 1.0.0**](https://github.com/pabloarrieta2022/ESP32_Hotspot_MMDVM_Waveshare_4B/releases/download/v1.0.0/firmware.bin) · [**Release**](https://github.com/pabloarrieta2022/ESP32_Hotspot_MMDVM_Waveshare_4B/releases/tag/v1.0.0) · [**Manual**](docs/INDEX.md) · [English](README.en.md)

![Hardware](https://img.shields.io/badge/Hardware-Waveshare%204B-0E7490) ![Flash](https://img.shields.io/badge/Flash-16%20MiB-155e75) ![PSRAM](https://img.shields.io/badge/PSRAM-8%20MiB-155e75) ![Version](https://img.shields.io/badge/Release-1.0.0-22a06b)

</div>

> Adaptación independiente del proyecto ESP32 MMDVM Hotspot de PD2EMC y PD8JO. No es un firmware oficial de los autores originales ni de Waveshare. Solo para radioaficionados con licencia, uso no comercial. La primera edición pública está basada en el firmware que el desarrollador probó en su equipo; las pruebas de campo completas siguen pendientes.

## El equipo

<table><tr><td width="48%"><img src="docs/images/official/waveshare-4b-front.webp" alt="Fotografía oficial Waveshare 4B" width="100%"></td><td>

Un único ESP32-S3 con pantalla táctil de 4 pulgadas, audio local, Wi-Fi y módem MMDVM externo. Administre la estación desde el LCD o la interfaz web.

- YSF/C4FM, DMR, D-STAR, P25, NXDN, M17 y POCSAG.
- Ocho puentes Cross Mode de voz.
- Atlas Solar con zona diurna/nocturna, indicativos, banderas y zoom provincial argentino.
- Radio Terminal con micrófonos integrados, monitor por parlante, AGC y PTT hacia la red.
- Estado de Wi-Fi, USB/batería, actividad y diagnóstico.
- Reloj, clima, MQTT, mensajería y módulos bajo demanda.

</td></tr></table>

*Fotografía oficial: [Waveshare](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4B). No representa una instalación de este firmware.*

## Instalación en tres pasos

| Primera instalación (placa nueva) | Actualizar una instalación de este proyecto |
|---|---|
| Abra el [WebFlasher](https://pabloarrieta2022.github.io/ESP32_Hotspot_MMDVM_Waveshare_4B/) desde Chrome o Edge de escritorio. | Descargue [firmware.bin](docs/firmware/firmware.bin). |
| Desconecte el módem. Use **USB TO UART**, confirme modelo y respaldo. El instalador principal comprueba ESP32-S3; el instalador alternativo incorpora comprobaciones adicionales. | Abra IP del hotspot → **System → Firmware**. Radio en espera, autenticación de administrador. |
| Conecte, instale y espere verificación. **Puede borrar o reemplazar la configuración**; luego configure Wi-Fi e indicativo. El alternativo borra toda la Flash. | Subir y validar → **Activar y reiniciar**. Mantiene NVS y la partición anterior. Espere confirmación de arranque. |

> [!IMPORTANT]
> Solo Waveshare **ESP32-S3-Touch-LCD-4B N16R8**. No use otras placas Waveshare, ni imágenes del proyecto original. La verificación por USB reconoce el chip y Flash, no el modelo físico del LCD. No interrumpir alimentación ni escritura. Consulte [Instalación completa](docs/INSTALACION.md).

![Instalador alternativo, captura anterior](docs/images/webflasher-real.png)

*Captura real del instalador alternativo ejecutado en un navegador sin una placa conectada. No es una demostración de flasheo físico.*

## Hardware

![Fotografía y conectores oficiales](docs/images/official/waveshare-4b-connectors.webp)

*Fuente: documentación oficial Waveshare. Consulte el esquema de la revisión exacta.*

| Señal H3 | Módem UART TTL 3,3 V |
|---|---|
| GPIO19 (RX del ESP32) | TX del módem |
| GPIO20 (TX del ESP32) | RX del módem |
| GND | GND |

No use USB nativo al conectar un módem a GPIO19/20. El puerto de programación es **USB TO UART**. No llevar 5 V a las señales UART. El perfil no controla BOOT/RESET del STM32. [Hardware y conexiones](docs/HARDWARE.md).

## Documentación del producto

| Guía | Qué encontrará |
|---|---|
| [Instalación](docs/INSTALACION.md) | WebFlasher, OTA, USB de recuperación y compilación |
| [Hardware](docs/HARDWARE.md) | Fotos oficiales, esquema, UART, particiones |
| [Operación](docs/USO.md) | Wi-Fi y configuración, Atlas Solar, menús, batería y servicios |
| [Radio Terminal](docs/RADIO_TERMINAL.md) | RX, micrófonos, PTT, audio y YSF 79776 |
| [Cross Mode](docs/CROSS_MODE.md) | Matriz de puentes y requisitos |
| [Diagnóstico](docs/DIAGNOSTICO.md) | Memoria, OTA, LCD, red y solución de problemas |
| [Arquitectura](docs/ARQUITECTURA.md) | FreeRTOS, memoria y módulos |
| [Mensajería](docs/MENSAJERIA.md) | MQTT y limitaciones de SMS/Datos |
| [Validación](docs/VALIDACION.md) | Qué se probó y qué falta probar físicamente |
| [Licencia y créditos](docs/LICENCIA.md) | Autoría, uso no comercial y terceros |

Los binarios del instalador están en [webflasher/firmware](webflasher/firmware/). El código completo permanece en la raíz, `src/`, `include/` y `lib/`; el perfil de compilación es `waveshare-4b`. Ningún código de esta edición descarga automáticamente firmware de otra placa.

## Créditos

<div align="center">
<img src="docs/images/logos/lu5fb.png" alt="Círculo de Radioaficionados LU5FB" width="157">
<img src="docs/images/logos/digital-voice-argentina-link.png" alt="Digital Voice Argentina Link" width="440">
</div>

**Pablo Arrieta:** adaptación Waveshare 4B, interfaz, servicios, audio local e integración.  
**PD2EMC y PD8JO:** autores del [ESP32 MMDVM Hotspot original](https://github.com/javastraat/esp32_mmdvm_hotspot) — atribución y contacto de licencia, no enlace de actualización para esta placa. También se reconocen las contribuciones de la edición CE y los autores de MMDVM, bibliotecas y vocoders en [CREDITS.md](CREDITS.md) y [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

Los logos pertenecen a sus respectivos titulares; no implican aval oficial. La licencia completa se conserva sin modificaciones: [Amateur Radio Non-Commercial License](LICENSE), no es una licencia OSI. No se conceden derechos de patente de vocoders. Prohibido el uso comercial sin las autorizaciones correspondientes.

**73!**
