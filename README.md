<div align="center">

<a href="https://github.com/javastraat/esp32_mmdvm_hotspot"><img src="docs/images/logos/esp32-mmdvm-hotspot.png" width="220" alt="Logo ESP32 MMDVM Hotspot"/></a>

# ESP32 MMDVM Hotspot · Waveshare 4B

**Full Touch Control RC — v0.12.0**

![Release candidate](https://img.shields.io/badge/status-release%20candidate-f5a524)
![Hardware](https://img.shields.io/badge/hardware-Waveshare%204B-087ea4)
![PlatformIO](https://img.shields.io/badge/PlatformIO-6.1.19-ea8f27)
![License](https://img.shields.io/badge/license-Amateur%20Radio%20Non--Commercial-46556b)
![Language](https://img.shields.io/badge/idioma-espa%C3%B1ol-15a99b)

Adaptación comunitaria del proyecto ESP32 MMDVM Hotspot de PD2EMC y PD8JO,  
adaptado específicamente al ESP32-S3-Touch-LCD-4B.

[Instalación](docs/INSTALACION.md) · [Hardware](docs/HARDWARE.md) · [Control táctil](docs/TOUCH_ADMIN.md) · [Guías](docs/INDEX.md) · [English](README.en.md)

**Proyecto original:** [PD2EMC y PD8JO — ESP32 MMDVM Hotspot](https://github.com/javastraat/esp32_mmdvm_hotspot)  
**Adaptación Waveshare 4B:** Pablo Arrieta · Rosario, Argentina

</div>

> [!IMPORTANT]
> Release Candidate experimental de un port comunitario no oficial. Candidato de fuentes: pruebas host realizadas, compilación ESP32-S3 y validación física pendientes; sin firmware precompilado. Uso exclusivamente no comercial por radioaficionados con licencia. Solo compatible con **ESP32-S3-Touch-LCD-4B (N16R8, 16 MiB flash / 8 MiB PSRAM)**. No es la placa 4, 4.3 ni 4.3B.
>
> Problema conocido: ruido visual en las primeras ~20 columnas del LCD, reportado en una prueba de campo. Ver [seguimiento y diagnóstico](docs/PROBLEMAS_CONOCIDOS.md). Permite ensayar 6/7/8 MHz y guardar la frecuencia confirmada por la medida VSYNC. Refresco parcial y reposo inteligente reducen actividad gráfica; la resincronización y patrones siguen disponibles. No se afirma resuelto.

## Gestión táctil v0.12.0 / Full Touch Control RC

- Buscador de reflectores, masters DMR, XLX y TG; copias y administración local. Consulte los límites de este RC.
- Menú LCD organizado como la navegación web original: ocho grupos y 67 formularios/acciones sobre 66 rutas compartidas.
- Español, English, Deutsch para las nuevas pantallas; títulos y controles clásicos principales localizados.
- [Alcance, límites y pruebas](docs/TOUCH_ADMIN.md) · [Vista previa histórica v0.11.0](docs/touch-preview.html).
- **Fuentes solamente / source only**: compilar con PlatformIO antes de actualizar; no se entrega un binario v0.12.0. Consulte BUILD_STATUS.txt.

## Panel web integrado

Este port integra las funciones Waveshare en la interfaz web original, con su barra de navegación, estilo, tema claro/oscuro, ventanas de confirmación y pie de página comunes. No es un segundo panel independiente.

- **Home:** accesos a Pantalla y escritorio, Mundo / Atlas Solar y Mensajería.
- **Menu → Settings → Pantalla y escritorio 4B:** apariencia, Mundo, zoom provincial, audio, pulsadores, clima, desarrollo y laboratorio LCD.
- **Menu → Settings → Servicios y hardware:** servicios, perfiles, configuración de módulos, relay LAN y estado de hardware.
- **Menu → Messaging → Consola de mensajería:** mensajes IP y monitor DMR; misma interfaz que las demás páginas de servicios.

[Vista previa offline del panel](docs/web-preview.html) (descargar y abrir localmente; utiliza datos simulados, sin conectarse al hotspot).

## Una estación digital en formato escritorio

![Full Touch Control RC · cabecera del port](docs/images/social-preview-v012.png)



<img width="300" height="520" alt="WhatsApp Image 2026-12-21 at 10 48 57 AM" src="https://github.com/user-attachments/assets/c7c8d94e-07b8-4ddd-8a2e-7f14e9788b82" />
<img width="300" height="520" alt="WhatsApp Image 2026-12-21 at 10 57 09 AM" src="https://github.com/user-attachments/assets/23f75cd8-f6ed-40ed-b4b2-1d5454ff7247" />
<img width="300" height="520" alt="WhatsApp Image 2026-12-21 at 10 40 25 AM" src="https://github.com/user-attachments/assets/e14efcd7-8f9c-4ebf-bbf2-919f62b8eabc" />
<img width="300" height="520" alt="WhatsApp Image 2026-12-21 at 10 55 23 AM" src="https://github.com/user-attachments/assets/52a58040-12e3-4b02-8c44-7eab8d03dd32" />
<img width="300" height="520" alt="WhatsApp Image 2026-12-21 at 10 55 03 AM" src="https://github.com/user-attachments/assets/70261c21-3156-4a32-b248-0f67bbb8ee76" />
<img width="300" height="520" alt="WhatsApp Image 2026-12-21 at 10 55 03 AM" src="https://github.com/user-attachments/assets/b5447916-fbe8-49dd-8be0-1b24571a7f7c" />







Este firmware ejecuta el host de radio digital en ESP32-S3 y utiliza un módem MMDVM externo conectado por UART. Integra conectividad Wi-Fi, administración web y una interfaz táctil de 480 × 480, con módulos opcionales subordinados a la función de radio.

<p align="center"><img src="docs/images/zoom-provincial-0101.png" width="100%" alt="Zoom provincial por indicativo, renderizado del motor C++ en PC"/></p>

<p align="center"><img src="docs/images/interfaz.png" width="100%" alt="Vista previa de Mundo Orbital y Atlas, acercamiento provincial, audio, clima y diagnóstico"/></p>

*Los renderizados geográficos se generaron con el motor C++ del firmware en PC. Las restantes pantallas son representaciones ilustrativas del diseño, no fotografías de una unidad física; los datos de clima son ejemplos.*

| Radio y estación | Interfaz y servicios |
| --- | --- |
| MMDVM por UART; DMR y modos digitales heredados según módem y red | Siete estilos, reposo estático/inteligente/continuo, iluminación solar y zoom provincial argentino opcional |
| Indicativo, nombre, destino, actividad, slot/BER cuando están disponibles | Reposo digital, analógico, orbital, estación meteorológica o mundo inteligente |
| Wi-Fi local, SoftAP con QR y DHCP; configuración táctil y web | Audio opcional, IMU calibrable, BOOT/KEY3 configurables |
| Perfiles, histórico, favoritos, MQTT opcional | Clima anticipado y caché persistente de la última muestra válida, RTC/NTP, modo nocturno |
| OTA web con validación de compatibilidad de placa e integridad | Diagnóstico de RAM/PSRAM, laboratorio LCD, reinicio normal y desarrollo por UART |

No incluye APRS ni integración GPS. La ubicación representada es aproximada: no equivale a la posición de la radio ni garantiza identificar la provincia. No todos los modos heredados están verificados físicamente en este port.

## Mundo inteligente · siete estilos (seis anteriores + Atlas Solar)

<p align="center"><img src="docs/images/estilos-mundo.png" width="100%" alt="Seis estilos anteriores: Orbital, Atlas, Radar, Nocturno, Minimal y Neón; renderizados C++ de la aplicación"/></p>

[Opciones táctiles y web, memoria y recuperación](docs/MUNDO_INTELIGENTE.md). El acercamiento provincial opcional por indicativo LU/LW cubre las 23 provincias y CABA en todos los estilos, incluido Atlas Solar. Es una inferencia del distrito de licencia, no una ubicación GPS. Toca el centro del globo para volver al país de reposo (Argentina por defecto); toca arriba, abajo, izquierda o derecha para rotar. Las banderas de origen, locales y opcionales, aparecen junto al indicativo en Mundo y Radio.

![Vista ilustrativa de controles táctiles y banderas](docs/images/mundo-touch.png)

## Atlas Solar y mensajería IP

![Atlas Solar y consola: render real del mapa y maqueta de la interfaz](docs/images/atlas-solar-mensajes.png)

Atlas Solar muestra el terminador día/noche a partir de la fecha y hora UTC; la consola permite mensajes entre nodos MQTT, acuse, cola y monitor opcional de cabeceras DMR. Configuración táctil y web. **No implementa envío/decodificación nativos de SMS DMR ni conversión de texto crossmode.** [Manual y prueba con PC](docs/MENSAJERIA.md).

## Cross Mode — ocho puentes de voz digital

| Radio | Red |
|---|---|
| C4FM DN | DMR |
| DMR | YSF/FCS |
| NXDN 4800 | DMR |
| DMR | NXDN |
| C4FM DN | NXDN |
| NXDN 4800 | YSF/FCS DN |
| C4FM VW | P25 |
| P25 fase 1 | YSF/FCS VW |

Voz bidireccional por reempaquetado AMBE+2 o IMBE del proyecto original, un modo activo a la vez. Selección desde Radio → Cambiar modo y configuración de TG/reflector desde web. Los buffers se reservan bajo demanda en PSRAM. **La validación RF del conjunto de puentes en esta placa está pendiente.**

<p align="center"><img src="docs/images/crossmode.png" width="420" alt="Selector táctil de modos, ilustración"/></p>

[Configuración, arquitectura y pruebas Cross Mode](docs/CROSS_MODE.md).

## Hardware compatible

<p align="center"><img src="docs/images/conexion.png" width="100%" alt="Esquema funcional de PC, Waveshare y módem MMDVM con UART cruzado"/></p>

| Parámetro | Perfil |
|---|---|
| Placa | Waveshare ESP32-S3-Touch-LCD-4B |
| SoC | ESP32-S3 N16R8 |
| Pantalla | 4″ RGB 480 × 480, ST7701, touch GT911 |
| Flash / PSRAM | 16 MiB QIO / 8 MiB OPI |
| Módem externo | H3 · GPIO19 RX · GPIO20 TX · masa común |
| Programación / logs | Puerto USB **TO UART**, 460800 / 115200 baudios |
| Retroiluminación | GPIO4 activa en LOW; perfil fijo |
| Audio | ES8311, salida a parlante compatible; requiere conexión física |
| Sensores | QMI8658, PCF85063, AXP2101, TCA9554 |

Consulta el [esquema funcional y la tabla de conexión](docs/HARDWARE.md) antes de conectar. No utilizar el puerto USB nativo junto con el módem: sus señales comparten GPIO19/20. La alimentación del módem depende de su modelo.

## Empezar

### Compilar y cargar desde el código fuente

Este RC no incluye binarios. Instalar [Python](https://www.python.org/downloads/) y conectar la placa mediante **USB TO UART**; consultar [Hardware](docs/HARDWARE.md).

Descomprimir el repositorio completo o clonarlo desde GitHub una vez publicado. Abrir CMD en la carpeta que contiene `platformio.ini`.

```cmd
py -m pip install "platformio==6.1.19"
py -m platformio device list
py -m platformio run -e waveshare-4b
py -m platformio run -e waveshare-4b -t upload --upload-port COM38
py -m platformio device monitor --port COM38 --baud 115200
```

Reemplazar COM38 por el puerto real. La primera compilación requiere acceso a Internet para instalar la plataforma de ESP32. Las dependencias del proyecto están incluidas en `lib/`. El único entorno admitido es `waveshare-4b`; no seleccionar una placa genérica ni configurar pines en el firmware.

[**Guía completa desde cero →**](docs/INSTALACION.md)

### Primer arranque

- En el display: **Sistema → Configurar Wi-Fi → Buscar redes**. Seleccionar SSID y escribir clave.
- Alternativa: conectar al SoftAP **MMDVM-4B-Setup**, clave inicial **mmdvm1234**, o usar su QR. Abrir **http://192.168.4.1**.
- Si aparece el asistente inicial, completar configuración. Si aparece login, credenciales de fábrica: administrador **admin**, contraseña **pi-star**. Cambiar inmediatamente ambas claves predeterminadas y configurar indicativo/ID reales, modo, red y frecuencias autorizadas antes de transmitir.
- En Radio/Red comprobar enlace al módem y red digital; configurar los servicios de forma gradual.

No exponer la web HTTP ni los endpoints de administración directamente a Internet.

## Documentación

[Índice completo](docs/INDEX.md) · [Validación de release candidate](docs/VALIDACION.md) · [Mapa de código fuente](docs/CODIGO_FUENTE.md)

| Guía | Contenido |
|---|---|
| [Instalación](docs/INSTALACION.md) | Herramientas, preparación inicial, comandos Windows/Linux/macOS, USB, OTA y recuperación |
| [Hardware](docs/HARDWARE.md) | Placa exacta, conexiones, alimentación, particiones |
| [Manual de uso](docs/USO.md) | Navegación, Wi-Fi, radio, mapas, audio, clima, módulos |
| [Diagnóstico](docs/DIAGNOSTICO.md) | RAM, UART, modo desarrollador, pruebas y reporte de errores |
| [Problemas conocidos](docs/PROBLEMAS_CONOCIDOS.md) | Ruido de columnas del LCD y prueba no destructiva |
| [Arquitectura](docs/ARQUITECTURA.md) | Ciclo de vida de módulos, memoria y firmware |
| [Licencia y créditos](docs/LICENCIA.md) | Restricciones, atribución, dependencias, imágenes y revisión de publicación |
| [Publicación en GitHub](docs/PUBLICAR.md) | Preparación del repositorio, CI, prerelease y archivos adjuntos |
| [Release notes](RELEASE_NOTES.md) | Alcance y limitaciones del RC |
| [BUILD_STATUS](BUILD_STATUS.txt) | Evidencia de compilación y pruebas reales |

## Agradecimientos

<div align="center">
  <img src="docs/images/logos/lu5fb.png" width="112" alt="Círculo de Radioaficionados LU5FB, Rosario"/>
  <img src="docs/images/logos/digital-voice-argentina-link.png" width="320" alt="Digital Voice Argentina Link"/>
</div>

Reconocimiento al **Círculo de Radioaficionados LU5FB** y a la comunidad **Digital Voice Argentina Link**. Las imágenes se conservan como agradecimiento; no representan aval, afiliación ni autorización de redistribución. Ver [créditos completos](CREDITS.md) y [permisos de imágenes](docs/LICENCIA.md).

## Participar

Este release candidate busca pruebas de campo reproducibles. Antes de reportar, verificar modelo de placa, versión, COM, RAM interna libre y mayor bloque, y registrar el log serial sin datos sensibles.

[Contribuir](CONTRIBUTING.md) · [Seguridad](SECURITY.md) · [Créditos](CREDITS.md)

## Licencia y proyecto original

**Amateur Radio Non-Commercial License** de PD2EMC y PD8JO. El proyecto modificado conserva íntegramente su [LICENSE](LICENSE), con código fuente disponible para los destinatarios y créditos originales. No debe identificarse como MIT, GPL, Apache ni como licencia open source aprobada por OSI: tiene restricciones de uso. No se autoriza la venta, instalación o soporte comercial sin permiso escrito de ambos autores.

Los componentes de terceros mantienen sus propias licencias: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) y [LIBRARIES.md](LIBRARIES.md). Los logotipos suministrados están sujetos a derechos de sus titulares; confirmar autorización de redistribución antes de publicar código o binarios que los contengan. No se implica afiliación oficial a Waveshare ni a ninguna red digital.

<div align="center"><strong>73 · Radioafición, experimentación y comunidad</strong><br/>PD2EMC · PD8JO · Adaptación Waveshare: Pablo Arrieta</div>

---

Proyecto original y atribución permanente: [javastraat/esp32_mmdvm_hotspot](https://github.com/javastraat/esp32_mmdvm_hotspot) — PD2EMC y PD8JO. Este repositorio es una adaptación independiente para Waveshare 4B.
