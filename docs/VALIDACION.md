# Plan de validación del RC

**Proyecto base:** [ESP32 MMDVM Hotspot — PD2EMC y PD8JO](https://github.com/javastraat/esp32_mmdvm_hotspot). Port no oficial.

[Índice](INDEX.md) · [Diagnóstico](DIAGNOSTICO.md) · [Problemas conocidos](PROBLEMAS_CONOCIDOS.md)

## Qué está comprobado y qué falta

| Evidencia | Estado |
|---|---|
| Pruebas host y comprobaciones de fuentes | Resultados existentes en [registro host](HOST_TEST_RESULTS_v0.12.0.txt): suite inicial de 64 formularios y pruebas enfocadas finales de 67 formularios, no una nueva suite completa del último estado |
| Corrección del conflicto de nombre BUSY | Reproducción host del error superada; ver [estado](../BUILD_STATUS.txt) |
| Compilación completa ESP32-S3 | Pendiente en este RC |
| Firmware instalado y probado en Waveshare real | Pendiente para este RC |
| Estabilidad, consumo de RAM, audio, RF, OTA | Pendientes de prueba física |
| Publicación de binarios | No incluidos en esta entrega |

## Secuencia recomendada

No iniciar pruebas con las credenciales de fábrica ni frecuencia/identidad de demostración. Respaldar ajustes y disponer de una copia de firmware conocido para recuperación. Usar únicamente frecuencias y modos autorizados; realizar pruebas RF en un entorno controlado.

- [ ] Compilar con `py -m platformio run -e waveshare-4b`. Confirmar SUCCESS y guardar log.
- [ ] Cargar por USB TO UART con el módem desconectado. Confirmar versión, flash y PSRAM por UART.
- [ ] Wi-Fi: escaneo táctil, claves, SoftAP con QR/DHCP sin red guardada, reconexión.
- [ ] Administrar desde LCD y web: modificar y comprobar persistencia recíproca; validar reinicio y fábrica de forma separada, con respaldo.
- [ ] Conectar módem con alimentación desconectada. Confirmar detección y versión. Probar un modo de radio conocido.
- [ ] Buscar YSF/FCS, DMR masters/TG y otros directorios con datos reales. Cambiar modo únicamente en reposo. Confirmar enlace en Radio, no solo el éxito del formulario.
- [ ] Probar los ocho cross-modes individualmente, ambas direcciones, calidad de voz/BER, cambios y reconexión. No asumir que el módem admite todos.
- [ ] Mundo: siete estilos, banderas, centro, giro táctil, regreso a país base, resaltado provincial, terminador solar con UTC válido.
- [ ] Reposo configurable, reloj NTP/RTC, caché de clima con red disponible/desconectada, recuperación tras error.
- [ ] Audio/volumen, pulsadores independientes, IMU y ajuste escalar de pantalla según las opciones disponibles.
- [ ] Diagnóstico LCD: PCLK 6/7/8 MHz, VSYNC, patrones y columnas con ruido. Confirmar ajustes solo si la pantalla queda estable.
- [ ] Mensajería MQTT con dos nodos, ACK y desconexión. No interpretarla como SMS RF.
- [ ] Copias y restauración, LittleFS con archivos de prueba; no borrar archivos de sistema.
- [ ] OTA validada, con alimentación estable, sin actividad de radio y con imagen del mismo perfil. No cargar factory por web.
- [ ] Funcionamiento prolongado 24–48 h, en reposo y con tráfico: observar mínimos de RAM interna, mayor bloque, PSRAM, ruido y reinicios.
- [ ] Revisar licencias, créditos y permisos de assets antes de publicar.

## Registro del ensayo

| Campo | Completar |
|---|---|
| Versión / commit | |
| Placa / revisión / módem | |
| Método de carga y COM | |
| RAM libre mínima / bloque mayor / PSRAM | |
| Frecuencia LCD medida / filas DMA | |
| Red y modo (sin credenciales) | |
| Resultado / pasos / log sin secretos | |

Los resultados deben distinguir "no probado", "superado" y "fallido". Una compilación exitosa no equivale a una validación RF o de estabilidad.
