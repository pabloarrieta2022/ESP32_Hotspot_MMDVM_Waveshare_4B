# Arquitectura del firmware

El proyecto usa ESP32-S3 y FreeRTOS con tareas independientes del subsistema gráfico. El código y recursos estáticos residen en Flash. El único framebuffer RGB565 de 480×480 ocupa 450 KiB en PSRAM. La RAM interna se reserva para DMA, Wi-Fi, tareas críticas y pilas.

| Recurso | Ciclo de vida |
|---|---|
| Host MMDVM, red, servicios digitales | Independientes de la pantalla seleccionada |
| Atlas Solar y scratch | PSRAM, bajo demanda; se libera al abandonar el grupo gráfico |
| Gráficas y scan Wi-Fi | PSRAM / reservas puntuales, liberación al cambiar vista |
| Administración táctil | Borradores acotados; se descartan al salir |
| Radio Terminal | Cola y vocoder bajo demanda; monitor puede permanecer en segundo plano |
| Clima | Caché, trabajador transitorio y opción LAN |
| OTA | Exclusión de radio activa; imagen en PSRAM solo si hay espacio suficiente; escritura en partición inactiva |

No es un cargador de ejecutables dinámicos; suspende y libera estados de trabajo. El LCD se controla exclusivamente desde su tarea: no se usan nuevas tareas de dibujo ni binarios de otras placas. Se conserva la protección RGB/DMA durante Flash. USB/estado batería se consultan desde caché de la única lectura AXP2101; sin nuevas tareas.

## Código

- `esp32_mmdvm_hotspot.ino`: inicialización y servicios.
- `src/mmdvm`: protocolos y cross modes, módulo YSF DIRECT y Legacy.
- `src/display`: controlador Waveshare, Atlas, administración y audio local.
- `src/system`, `src/services`: Wi-Fi, OTA, salud, mensajería y configuración.
- `src/web`: interfaz y APIs.
- `boards/waveshare_4b_16MB.csv`: tabla de particiones 2 × 6 MiB.
- `lib`: dependencias vendorizadas.
- `webflasher`: instalador Web Serial, firmware y verificación.
- `tests`: pruebas host, contratos, imagen y WebFlasher.

El marcador de compilación `MMDVM-BOARD:waveshare-4b;` se valida antes de activar OTA. La actualización no cambia el bootloader ni la tabla de particiones.
