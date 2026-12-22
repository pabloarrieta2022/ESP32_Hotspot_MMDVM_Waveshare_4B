# Cómo localizar y leer el código fuente

**Proyecto base:** [ESP32 MMDVM Hotspot — PD2EMC y PD8JO](https://github.com/javastraat/esp32_mmdvm_hotspot). Port no oficial para Waveshare 4B.

[Índice](INDEX.md) · [Instalación](INSTALACION.md)

Descomprimir el ZIP completo. En VS Code, elegir **Archivo → Abrir carpeta** y seleccionar la carpeta que contiene `platformio.ini`, no una subcarpeta. Instalar PlatformIO IDE si se desea compilar con la interfaz gráfica. Para leer el código no hace falta compilar ni tener la placa conectada. Los archivos .ino, .cpp, .h e .inc son texto.

| Ruta | Función |
|---|---|
| [esp32_mmdvm_hotspot.ino](../esp32_mmdvm_hotspot.ino) | Entrada principal, inicialización y tareas |
| [platformio.ini](../platformio.ini) | Entorno waveshare-4b, plataforma y flags |
| [boards/](../boards/) | Perfil de hardware, tabla de particiones |
| [include/](../include/) | Declaraciones y configuración |
| [src/display/waveshare_display.cpp](../src/display/waveshare_display.cpp) | LCD y gestión de interfaz |
| [src/display/w4b_touch_menu.inc](../src/display/w4b_touch_menu.inc) | Menú de administración táctil |
| [src/display/w4b_touch_admin.cpp](../src/display/w4b_touch_admin.cpp) | Puente de formularios y flujo de administración |
| [src/display/w4b_touch_admin.h](../src/display/w4b_touch_admin.h) | Tipos y estados del administrador táctil |
| [src/display/](../src/display/) | Módulos gráficos y otros servicios visuales |
| [src/system/](../src/system/) | Configuración, conectividad, estado y módem |
| [src/](../src/) | Núcleo, protocolos y servidor web |
| [lib/](../lib/) | Bibliotecas incluidas, con sus licencias |
| [tools/](../tools/) | Generadores y empaquetado |
| [tests/](../tests/) | Pruebas de host |
| [MMDVM_4B_Manager.bat](../MMDVM_4B_Manager.bat) | Menú de automatización Windows |

En VS Code, Ctrl+P abre archivos por nombre; Ctrl+Shift+F busca en todo el proyecto. Por ejemplo, buscar `W4BAdmin::BUSY` permite localizar la corrección del conflicto con el SDK ESP32-S3. La colisión anterior fue un error de compilación, no una demostración de fallo físico.

La carpeta `.pio/` aparece recién al compilar; contiene objetos y binarios generados. No editar ese contenido ni subirlo a GitHub. El archivo `firmware.bin` no es el código fuente. No modificar pinout ni frecuencia LCD por ensayo en el código; usar las opciones soportadas de diagnóstico.

Conservar los avisos y los autores originales al editar. Leer [licencia](LICENCIA.md) y [contribuciones](../CONTRIBUTING.md).
