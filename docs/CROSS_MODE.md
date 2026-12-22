# Cross Mode · Full Touch RC

> **Proyecto base:** [ESP32 MMDVM Hotspot — PD2EMC y PD8JO](https://github.com/javastraat/esp32_mmdvm_hotspot). Port comunitario no oficial para Waveshare 4B, por Pablo Arrieta.


Ocho modos del [proyecto original, revisión 54b0a1e](https://github.com/javastraat/esp32_mmdvm_hotspot/tree/54b0a1eb15e1c7e0e794a035a03cfd65f9b697b1) (20261219_ESP32), con buffers en PSRAM y selector táctil de Waveshare 4B. Cada modo es un puente de **voz bidireccional**, con el protocolo de la radio local fijo y un protocolo distinto en la red. No es un repetidor simultáneo de catorce modos.

| Modo | Radio RF local | Red IP | Requisitos |
|---|---|---|---|
| C4FM → DMR | Yaesu C4FM, DN | DMR Homebrew | ID DMR, login, TG de destino |
| DMR → YSF | DMR | YSF reflector/FCS | Reflector, TG local DMR |
| NXDN → DMR | NXDN 4800 | DMR Homebrew | ID DMR, login, TG DMR, grupo NXDN local |
| DMR → NXDN | DMR | Reflector NXDN | Reflector/TG, ID NXDN, TG local DMR |
| C4FM → NXDN (nuevo) | Yaesu C4FM DN | Reflector NXDN | ID NXDN compartido con DMR→NXDN |
| NXDN → YSF (nuevo) | NXDN 4800 | YSF/FCS | Voz DN; último TG NXDN, por defecto 1 |
| C4FM → P25 (nuevo) | Yaesu C4FM **VW** | Reflector P25 | DMR ID, NAC, TG; solo voz clara |
| P25 → YSF (nuevo) | P25 fase 1 | YSF/FCS | Solo VW y voz clara; último TG P25, por defecto 1 |

Los puentes DMR/YSF/NXDN reempaquetan voz AMBE+2: usar DN para C4FM. Los nuevos puentes P25/YSF reempaquetan IMBE: utilizar VW, no DN ni voz cifrada. No requieren vocoder externo. D-Star y M17 conservan sus modos nativos sin Cross Mode. No se garantiza interoperabilidad de mensajes, GPS, datos o llamadas privadas a través de los puentes.

## Puesta en marcha

1. Guardar un respaldo de configuración y conservar un firmware estable conocido y su respaldo compatible para recuperación. Subir solo la aplicación W4B por OTA si se conserva la tabla de particiones original; ver [instalación](INSTALACION.md).
2. Comprobar módem, Wi-Fi e indicativo/ID. Desde RADIO → CAMBIAR MODO, seleccionar uno de los ocho modos (o desde el menú web **Cross Modes**). Cambiar siempre en reposo.
3. Abrir la interfaz web. En **Cross Modes** (también hay accesos desde el escritorio web), seleccionar la configuración correspondiente:
   - `/mode-ysf2dmr`: configurar TG DMR y master/credenciales DMR. Radio en DN.
   - `/mode-nxdn2dmr`: configurar TG DMR y grupo local NXDN; master/credenciales DMR.
   - `/mode-dmr2ysf`: elegir reflector YSF/FCS y TG local de la radio (por defecto 9).
   - `/mode-dmr2nxdn`: elegir reflector NXDN, ID NXDN y TG local de la radio (por defecto 9).
   - `/mode-ysf2nxdn`: reflector NXDN e ID de NXDN de la página DMR→NXDN; radio DN.
   - `/mode-nxdn2ysf`: reflector YSF/FCS DN, RAN y TG de la radio NXDN.
   - `/mode-ysf2p25`: reflector P25, DMR ID y NAC; radio VW.
   - `/mode-p252ysf`: reflector YSF/FCS, radio P25 fase 1 y NAC; voz VW sin cifrar.
4. Esperar enlace y revisar contadores del modo. Respetar los parámetros del módem y las redes: frecuencia, color code, RAN / ID según corresponda; DMR usa el slot 2 en el puente. Los modos hacia DMR requieren red DMR directa por IP y no están disponibles con el transporte ESP-NOW.
5. Probar ida y vuelta con indicativos/IDs válidos y un TG o reflector autorizado para pruebas. Recomendación: red privada HBlink y reflector de pruebas, sin transmitir tráfico artificial a redes públicas. Verificar audio, continuidad, fin de transmisión, recuperación de enlace y etiquetas de Mundo/Radio. No cambiar de modo durante actividad RF o actualización OTA.

![Selector táctil de modos, ilustración de la interfaz](images/crossmode.png)

## Memoria, aislamiento y configuración

- No se crean ocho tareas adicionales. Se reutilizan las tareas del módem/DMR y el núcleo multimodo del original; el modo seleccionado es el único operativo.
- Los ocho motores reservan los buffers de voz y colas **en PSRAM y únicamente al seleccionar ese puente**. Cuatro motores retienen sus reservas. Los otros cuatro liberan sus buffers al detener el modo, después de cerrar las devoluciones de llamada de red; si falla la asignación, no se activa el puente. No se recurre a RAM interna si falla la reserva.
- Se verifica una reserva mínima de 12 000 bytes de heap interno total y un bloque continuo mínimo de 3 000 bytes, además de PSRAM. Al no disponer de recursos suficientes, se conserva el modo anterior; si falla la configuración del módem, el comportamiento de recuperación original vuelve a DMR. Si no se consigue detener su tarea, no se disputa la UART.
- `/api/mode-core` y la interfaz de escritorio informan el modo activo, modo RF y bytes de buffers cross mode en PSRAM. No confundir esos bytes con el consumo completo del sistema.
- Los perfiles nativos conservan su formato. Los perfiles cross guardan datos adicionales; no asumir compatibilidad de restauración hacia versiones antiguas. Factory reset borra también las preferencias de cross mode.
- Las opciones de audio, mundo, clima, pantalla de reposo, OTA, QR, pulsadores, perfiles, diagnóstico, laboratorio LCD, MQTT e IMU de RC2 se conservan.

## Alcance verificado

Pruebas host conservadas del motor de conversión (la compilación ESP32-S3 de este RC sigue pendiente) sobre la conversión de voz en las seis rutas AMBE+2 y dos IMBE, incluidos 900 marcos sintéticos AMBE+2 y 900 IMBE; además 65 grabaciones AMBE+2 (29 160 tramas de referencia DMR) y 65 archivos IMBE (28 496 tramas) del upstream, bit a bit con relleno de silencio. La prueba comprueba bits de voz, no el circuito RF ni la escucha humana. El original también informa pruebas con grabaciones; los cuatro puentes nuevos no han sido probados en aire. Pruebas de enlace, latencia, BER, estabilidad prolongada, memoria dinámica y radio física pendientes. Conservamos el estado de prerelease de campo.
