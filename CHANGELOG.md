# v0.12.0 · Full Touch Control RC

- Buscador local paginado de YSF, FCS, D-Star, M17, P25, NXDN y servidores DMR; selección hacia editor y confirmación compartida con Web.
- Favoritos YSF/FCS (columna derecha); actualización mediante las colas de directorios ya existentes.
- Administración de copias internas, LittleFS, credenciales web, depuración de módem, listas y avisos de firmware.
- 67 formularios / 66 endpoints compartidos, sin nueva tarea ni copia masiva de directorios.
- Conserva perfil hardware, particiones, radio, ocho Cross Mode, panel web y escritorio. Fuente candidata; no firmware compilado.
- Pendiente: flujo OTA sin navegador, transferencia externa de archivos, reproductor web, base DMR SD sin soporte del perfil, historial/favoritos de todos los modos y revisión exhaustiva de paridad de parámetros. No se declara cobertura total.

# v0.11.0 · Autonomous Touch Management

- Nuevo catálogo táctil, editores compartidos con web, tres idiomas, borrador PSRAM, confirmación y control de actividad.
- Fuentes y pruebas host, compilación objetivo pendiente.

# v0.10.2 · Integración web nativa

- Accesos directos en Home; Escritorio y Mundo en Settings, consola en Messaging y MQTT Config.
- Reutilización de CSS, menú, tema claro/oscuro, controles, diálogos y footer del original.
- Servicios/hardware con tarjetas y formularios nativos; revelación de frecuencia LCD actual.
- HTML en flash transmitido por el mecanismo HtmlOut/sendPage existente, sin CSS duplicado en las tres páginas 4B.
- Conserva borradores entre guardados de Mundo y opciones generales; API, rutas, sesiones y funciones previas intactas.

# v0.10.1 · Zoom provincial por indicativo

- Resolución local de las 23 provincias y CABA mediante sufijos LU/LW, con prioridad provincia explícita → indicativo → ciudad conocida.
- Zoom regional en los siete estilos; Atlas Solar conserva iluminación UTC, utiliza escala por jurisdicción y reutiliza lienzo existente.
- DEMO argentina prueba indicativos sin metadatos de ciudad/provincia; misma opción Zoom AR en touch y web.
- Pruebas host de las 168 combinaciones, retorno, cambio de estilo e iluminación día/noche.
- Conserva servicios de v0.10.0, protocolos, mensajería IP, Cross Mode, OTA, Wi-Fi, preferencias y particiones.

# v0.10.0 — Atlas Solar y mensajería

- Séptimo estilo con terminador solar UTC, textura local, lienzo PSRAM reutilizado.
- Consola táctil/web opcional: mensajes IP entre nodos MQTT, acuse, cola acotada, monitor de cabeceras DMR, alerta y broker configurable para el próximo reinicio.
- Conserva núcleo de voz, ocho crossmode, zoom provincial en estilos esféricos, perfiles y OTA. SMS nativo por RF pendiente.

# v0.8.1 · Mundo inteligente (prerelease)

## 0.9.0 — 2026-12-19

- Upstream 20261219_ESP32 (54b0a1e): cuatro nuevos puentes YSF/NXDN/P25; ocho Cross Mode en total.
- PSRAM obligatoria y preflight para nuevos puentes; selección por web y touch, preservación del núcleo en reposo.
- Cinco zonas táctiles del globo sin botones, rotación interpolada y retorno al país local; banderas RLE opcionales en Mundo y Radio.
- Conserva LCD Lab 6/7/8 MHz, servicios, Wi-Fi, QR, OTA de placa, perfiles, clima/RTC, audio, IMU, estilos y zoom provincial.

- Seis estilos y tres políticas de cámara, país configurable, tiempo de retorno, transición, auto día/noche, contador diario e historial opcional.
- Zoom provincial argentino conservado, desactivado por defecto en instalaciones nuevas; las preferencias existentes se conservan.
- Frecuencia LCD confirmada por estimación VSYNC, 6 MHz inicial, recuperación temporal sin borrar servicios, actualización parcial y progreso OTA limitado.
- Formulario web corregido: KEY3 independiente, selección de módulos y opciones de mundo, controles generales y estado LCD.
- Caché clima anticipada, reintento tras conexión y diagnóstico de audio I2S.
- Cuatro puentes Cross Mode y funciones heredadas preservados.

# v0.8.0 · Cross Mode (prerelease de campo)

- Cuatro puentes de voz del original, selección táctil y configuración web.
- Buffers de voz y colas bajo demanda en PSRAM; protecciones RF, OTA, UART y reserva de heap.
- Etiquetas de modo en actividad Mundo/Radio, perfiles cross con migración, métricas y pruebas de codec.
- Conserva funciones y mitigaciones experimentales de RC2. RF y estabilidad en placa pendientes.

# Changelog

## v0.7.0-rc.2 — Release Candidate

- Laboratorio LCD: reloj experimental 6/7/8 MHz, prueba temporal de 30 s, confirmación en sesión, retorno automático al reloj anterior cuando la radio/OTA están en reposo, reinicio seguro a 8 MHz.
- Resincronización RGB en reposo, patrón de colores hasta el borde y cinco colores sólidos, contador de reparaciones y estado de DMA.
- Reinicio normal del equipo desde Desarrollo o panel web autenticado, con confirmación y sin borrado de ajustes.
- Acerca de: logos más pequeños, arrastre manual y barra de posición; sin desplazamiento automático ni canvas adicional.
- Clima: filtro JSON y respuesta en PSRAM, diagnóstico HTTP/TLS/memoria, caché NVS de última muestra válida con tiempo real y distinción de datos guardados. Se conserva relay/push LAN.
- Navegación de retorno corregida en submenús.

## v0.7.0-rc.1 — Release Candidate

Primera publicación candidata de este port comunitario Waveshare 4B. Interfaz Mundo/Radio/Red/Sistema; cartografía orbital/atlas y resaltado provincial, Wi-Fi touchscreen/SoftAP QR, servicios modulares, avisos sonoros, RTC/NTP, clima con caché, modos de reposo, gestión nocturna, calibración IMU, pulsadores, diagnóstico web/UART, perfiles, MQTT y protección OTA. Créditos originales visibles.

Ver [release notes](RELEASE_NOTES.md) y [estado de compilación](BUILD_STATUS.txt). Se requiere validación de campo antes de declarar una versión estable. El historial del proyecto original se conserva en su [repositorio upstream](https://github.com/javastraat/esp32_mmdvm_hotspot).
