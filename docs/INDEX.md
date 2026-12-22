# Documentación · v0.12.0 Full Touch Control RC

**Proyecto base:** [ESP32 MMDVM Hotspot — PD2EMC y PD8JO](https://github.com/javastraat/esp32_mmdvm_hotspot). Adaptación comunitaria no oficial de Pablo Arrieta.

[Portada](../README.md) · [English](../README.en.md)

## Empezar de cero

| Documento | Para qué sirve |
|---|---|
| [Hardware y cableado](HARDWARE.md) | Identificar placa, conectar UART, alimentación, particiones |
| [Instalación](INSTALACION.md) | Python, PlatformIO, compilación, grabación, arranque, futuras OTA |
| [Uso](USO.md) | Wi-Fi, radio, servicios, salvapantallas y configuración |
| [Full Touch](TOUCH_ADMIN.md) | Configuración y búsqueda de reflectores desde el LCD |
| [Código fuente](CODIGO_FUENTE.md) | Dónde editar y cómo leer los archivos |

## Funciones y diagnóstico

| Documento | Contenido |
|---|---|
| [Mundo inteligente](MUNDO_INTELIGENTE.md) | Estilos, terminador solar, controles, provincias y ahorro de recursos |
| [Cross Mode](CROSS_MODE.md) | Ocho puentes de voz digital, configuración y pruebas |
| [Mensajería](MENSAJERIA.md) | MQTT, ACK y monitor DMR; límites del SMS |
| [Arquitectura](ARQUITECTURA.md) | Tareas, PSRAM, módulos y árbol |
| [Diagnóstico](DIAGNOSTICO.md) | RAM, logs, desarrollo, laboratorio LCD |
| [Problemas conocidos](PROBLEMAS_CONOCIDOS.md) | Display, clima y estabilidad |
| [Validación RC](VALIDACION.md) | Matriz de aceptación y pasos de prueba |
| [Estado de compilación](../BUILD_STATUS.txt) | Evidencia real; sin compilación ESP32-S3 certificada |

## Proyecto en GitHub

- [Publicar](PUBLICAR.md): preparación y lanzamiento.
- [Notas del RC](../RELEASE_NOTES.md), [contribuir](../CONTRIBUTING.md), [seguridad](../SECURITY.md).
- [Licencia](LICENCIA.md), [créditos](../CREDITS.md), [dependencias](../LIBRARIES.md), [avisos terceros](../THIRD_PARTY_NOTICES.md).

## Galería

![Cabecera del candidato](images/social-preview-v012.png)

![Mapa y controles](images/mundo-touch.png)

![Acercamiento provincial de ejemplo](images/zoom-provincial-0101.png)

![Pantallas de ejemplo](images/interfaz.png)

Las representaciones geográficas son renderizados de referencia en PC. Las capturas de interfaz son maquetas ilustrativas; no son fotos certificadas de v0.12.0. Las previsualizaciones HTML [web](web-preview.html) y [touch](touch-preview.html) son referencias anteriores: descargar y abrir localmente; no conectan con el equipo ni garantizan equivalencia con el RC. El nombre del archivo de zoom se conserva para no romper enlaces.

Las imágenes y créditos se mantienen vinculados al proyecto original, sin implicar respaldo oficial. Consultar [permisos de redistribución](LICENCIA.md).
