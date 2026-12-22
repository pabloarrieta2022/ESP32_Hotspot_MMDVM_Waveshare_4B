# v0.12.0 — Full Touch Control · Release Candidate

**Basado en [ESP32 MMDVM Hotspot](https://github.com/javastraat/esp32_mmdvm_hotspot) de PD2EMC y PD8JO.** Adaptación comunitaria no oficial para Waveshare ESP32-S3-Touch-LCD-4B, por Pablo Arrieta.

## Alcance

- Gestión táctil ampliada: ocho grupos, 67 formularios/acciones sobre 66 rutas compartidas; búsqueda por nombre/ID/host, cinco resultados por página, favoritos YSF/FCS, selección de TG, masters y reflectores.
- Administración local, copias, LittleFS, configuración de red, radio, escritorio y módulos; interfaz web integrada y traducciones ES/EN/DE en nuevos menús.
- Conserva el perfil Waveshare 4B, ocho cross-modes, mapas y Atlas Solar, resaltado provincial opcional, clima/RTC, audio, diagnóstico, mensajería MQTT y mecanismos OTA de la base.
- Corrección del conflicto de compilación por el símbolo BUSY del SDK: referencias calificadas con W4BAdmin.
- Fuente completa y documentación ilustrada. No se incluye firmware.bin ni se declara una compilación completa aprobada.

## Limitaciones y pruebas

Este candidato todavía requiere compilación de destino y pruebas de campo. El estado de Full Touch no garantiza que todas las operaciones de navegador (subida de binarios y archivos, audio del navegador) sean nativas del LCD. El ruido vertical y clima requieren evaluación física. Mensajería MQTT no equivale a SMS RF. No se incluye GPS/APRS. Consultar [alcance](docs/TOUCH_ADMIN.md), [estado](BUILD_STATUS.txt), [validación](docs/VALIDACION.md) y [problemas conocidos](docs/PROBLEMAS_CONOCIDOS.md).

## Instalación

Compilar exclusivamente `waveshare-4b` con PlatformIO, respaldar configuración y seguir [instalación desde cero](docs/INSTALACION.md). No redistribuir una imagen anterior con la etiqueta de este RC.

## Créditos y condiciones

Se preservan los autores, la licencia original y avisos de terceros. Uso no comercial para radioaficionados con licencia, según [LICENSE](LICENSE). Consultar [CREDITS.md](CREDITS.md) y [permisos y licencias](docs/LICENCIA.md) antes de hacer pública la distribución.
