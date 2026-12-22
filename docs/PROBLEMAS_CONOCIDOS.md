# Problemas conocidos del Release Candidate

> **Proyecto base:** [ESP32 MMDVM Hotspot — PD2EMC y PD8JO](https://github.com/javastraat/esp32_mmdvm_hotspot). Port comunitario no oficial para Waveshare 4B, por Pablo Arrieta.


[← Inicio](../README.md) · [Diagnóstico](DIAGNOSTICO.md)

## Ruido en las primeras ~20 columnas del LCD

**Estado abierto: este RC conserva mitigaciones experimentales, no una corrección comprobada en placa.** Las causas posibles incluyen sincronización RGB, latencia del framebuffer PSRAM, DMA, escritura flash, alimentación o interferencias eléctricas. No concluir falta de PSRAM por sí sola.

### Prueba de campo

1. Entrar en **Sistema → Escritorio → Desarrollo → Habilitar debug → Laboratorio LCD**. Registrar condición base (6 MHz de fábrica o frecuencia confirmada) y cantidad de filas DMA (5 si fue posible reservarlas, 0 si no).
2. Con radio en reposo, pulsar **Reparar LCD**. Revisar si el ruido desaparece y cuándo reaparece. No borra ajustes.
3. Probar **7 MHz**. Hay 30 s para confirmar. Si no se confirma, el controlador solicita regresar al reloj previo cuando radio/OTA estén en reposo. Probar **6 MHz** si es necesario. Confirmar solo si imagen y touch permanecen utilizables. El cambio se aplica en el controlador RGB, no cambia reloj CPU ni UART.
4. **Patrones LCD/Touch**: barras de colores de extremo a extremo y fondos uniformes sucesivos (negro, rojo, verde, azul, blanco). Comparar con Mundo animado y Sistema estático. Los patrones se abren desde Laboratorio LCD o Hardware.
5. Comparar con módulos opcionales pausados individualmente (Desarrollo → Módulos). La radio no se pausa. Registrar si sucede durante Wi-Fi, recepción, cambios de pantalla o almacenamiento NVS.
6. **Reiniciar equipo** requiere dos toques en ocho segundos, o confirmación web; solamente sin actividad de radio ni OTA. No es factory reset. Cada arranque normal usa la frecuencia previamente confirmada; uno anormal usa 6 MHz temporalmente sin borrar ajustes. VSYNC debe concordar con la frecuencia solicitada. También se puede usar la web autenticada **/w4b-desktop** si la imagen se vuelve ilegible.
7. Si persiste, probar sin módem con equipo apagado antes de retirar el cable, y con alimentación adecuada. Registrar foto, ubicación física del ruido, PCLK, RAM, bloque, PSRAM, DMA y estado Wi-Fi/módem.

Guía técnica: [Espressif ESP32-S3 RGB LCD](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/lcd/rgb_lcd.html).

## Clima

No se garantiza recepción directa en una unidad con poco heap interno, DNS bloqueado o error TLS. En **Escritorio → Clima** usar Actualizar ahora y esperar la consulta. La pantalla y /w4b-desktop muestran HTTP, TLS, RAM y mayor bloque registrados al comienzo del último intento; el JSON agrega bytes recibidos y PSRAM. Un HTTP negativo indica fallo de transporte; cero puede indicar que todavía no hubo GET. Una muestra válida queda en NVS, hasta una actualización por hora en operación normal (cambio de ciudad puede adelantarla); se recupera solo para la ciudad seleccionada. La edad se calcula por fecha si hay hora fiable. Factory reset borra esta caché. Si no hay muestra previa no se muestra temperatura inventada. Relay/push LAN sigue disponible para evitar TLS local.

## Cross Mode (ocho puentes)

Conversión de voz verificada en host, no en RF real. Validar ambas direcciones, desconexión y reconexión, memoria en reposo y con tráfico, cambios de modo, ruido LCD y clima en hardware. Si aparece inestabilidad, detener las pruebas y volver a una versión estable conocida y a su respaldo compatible. Antes de regresar, seleccionar DMR nativo en reposo para evitar conservar un modo incompatible. Los cuatro puentes añadidos del upstream corresponden a la actualización 20261219 del original y no están validados en aire.

## Atlas Solar y consola de mensajes

Pruebas de host del renderizador y de estados de mensaje no sustituyen la medición de latencia de RF, ruido LCD, temperatura, heap mínimo y estabilidad durante 24–48 horas. Comparar Atlas Solar inteligente y continuo, sin/con mensajes, antes de usar en servicio permanente. La consola IP no implementa SMS nativos RF: validar con dos nodos MQTT o la herramienta PC. La ausencia de ACK no prueba que el mensaje no haya llegado; no hay entrega garantizada. Mantener el servicio desactivado si no se usa.
