# Arquitectura

> **Proyecto base:** [ESP32 MMDVM Hotspot — PD2EMC y PD8JO](https://github.com/javastraat/esp32_mmdvm_hotspot). Port comunitario no oficial para Waveshare 4B, por Pablo Arrieta.


[← Inicio](../README.md)

![Arquitectura lógica](images/arquitectura.png)

El ESP32-S3 ejecuta el host MMDVM por UART y tareas FreeRTOS de conectividad web/digital. La UI táctil trabaja con un framebuffer RGB565 único de 480 × 480 (460.800 bytes en PSRAM). Globo de 320 × 320 con buffers ~332.800 bytes PSRAM cuando el contexto requiere render; texturas, mapas y logos residen en flash. El gestor de módulos decide actividad por pantalla y estado; no agrega un segundo framebuffer completo. Radio y OTA tienen prioridad.

Clima: worker bajo demanda, guarda campos numéricos en caché de sesión; no descarga gráficos. TLS usa PSRAM cuando el framework lo permite, pero memoria interna sigue siendo imprescindible. Audio usa síntesis PCM por bloques PSRAM, buffers DMA internos reducidos; exclusión de recursos transitorios con clima. La interfaz adaptativa limita cadencia bajo presión de RAM. El RTC sincroniza el reloj global cuando válido; NTP lo corrige.

Modo Desarrollo observa estados de módulos y registra trazas mediante logger existente, y controla pausas temporales de extras. No reinicia automáticamente el equipo por cada fallo. Wi-Fi y reconexión de radio pertenecen al núcleo heredado. El firmware no presenta telemetría como certeza de ubicación; recursos medidos dinámicamente.

## Árbol del repositorio

```text
esp32_mmdvm_hotspot.ino  # firmware principal
include/                # configuración y versión
src/boards/             # perfil hardware fijo
src/display/            # LCD, módulos visuales, globo, RTC, audio, clima
src/mmdvm/              # protocolo y modos de radio
src/system/             # red, NTP, configuración y OTA
src/services/           # servicios de red
src/web/                # paneles y API
boards/                 # perfil PlatformIO y particiones
lib/                    # bibliotecas vendorizadas, licencias propias
tools/                  # scripts de compilación, atlas y assets
extras/                 # relay/push y Home Assistant
tests/                  # pruebas host y fixtures
docs/                   # guías e ilustraciones
.github/                # CI, Issues y PR
```

Entorno fijado en `platformio.ini` y `boards/waveshare_4b.json`. CI construye para este único hardware, valida imagen y publica artefactos del job, no crea publicación automáticamente. El tag RC se publica manualmente una vez completadas las autorizaciones.

## Núcleo Cross Mode
El núcleo multimodo registra los ocho puentes del upstream y reutiliza la tarea DMR para el módem DMR o para el enlace IP DMR, según el modo. Los códecs reempaquetan AMBE+2 o IMBE. Buffers en PSRAM bajo demanda, sin crear tareas independientes por puente. Los servicios Waveshare se mantienen fuera de la ruta de voz. Consulte [Cross Mode](CROSS_MODE.md).

## Atlas Solar y mensajería

Atlas Solar comparte el lienzo RGB565 PSRAM del globo y usa un renderer equirectangular basado en la textura local y tiempo UTC. No crea tareas, segunda imagen ni conexión de red; los datos de tiempo provienen del mecanismo NTP/RTC anterior. Los otros estilos siguen usando proyección y scratch esféricos.

Mensajería: `w4b_messages` mantiene configuración NVS aparte y almacenamiento circular PSRAM bajo demanda, sin fallback a heap interno. La web y el LCD presentan instantáneas pequeñas, y el task MQTT existente es el único que publica/suscribe mensajes; controla el ritmo y evita envíos durante radio/OTA. Las cabeceras DMR ya validadas solo añaden un registro informativo cuando se habilita el monitor; no cambian el encaminamiento. Los datos de historial son volátiles y no se guardan junto a backups de perfil. El broker compartido se puede dejar pendiente de aplicar al próximo arranque sin editar las cadenas en memoria del cliente activo. No usar broker público; revisar ACL y autenticación.

## Acercamiento provincial

Resolución provincial local sin asignaciones dinámicas nuevas: tabla de sufijos LU/LW
y datos de provincia/ciudad preexistentes. El estado del motor añade dos escalares float
para la ventana solar, en el objeto Globe alojado en PSRAM; la tabla de escala se
deriva en el generador del raster, en flash. Las 24 jurisdicciones reutilizan la 
cartografía regional y el framebuffer existente. Atlas Solar actualiza el terminador
con UTC, también al ampliar; el cálculo por filas y recurrencia horizontal evita
trigonometría por píxel. La cadencia de refresco, cesión de CPU y protecciones OTA/RF
anteriores se conservan.


## Integración web
Las dos páginas W4B ahora utilizan getSharedStyles, getNavigation y getFooter originales.
La navegación nueva se inserta en Home y los submenús Settings y Messaging. El HTML
estático en flash se escribe en bloques de hasta 2048 bytes mediante HtmlOut/sendPage;
el CSS compartido se incluye una sola vez por nueva página. Servicios/hardware pasa de
construir una cadena HTML completa a HtmlOut. No se agregan rutas, tareas ni recursos
persistentes; la API, la autenticación y el NVS no cambian.
