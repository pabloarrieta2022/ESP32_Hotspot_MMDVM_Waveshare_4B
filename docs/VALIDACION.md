# Validación

Esta edición mantiene la línea funcional que el desarrollador probó en su Waveshare 4B. El resultado de las comprobaciones de software se documenta en [BUILD_STATUS.txt](../BUILD_STATUS.txt) y en los registros de esta edición.

**Prueba física pendiente:** no se ha comprobado en hardware real esta revisión de indicadores, pantalla inicial, OTA ni WebFlasher. No se certifica interoperabilidad completa de los modos digitales o retransmisión WIRES-X. No se promete eliminar toda pausa negra del LCD.

Lista sugerida de prueba en campo:
- Inicio logo ~6 s; Wi-Fi, QR, SoftAP, red.
- USB/batería en Atlas, Radio, Red, todos los menús, historial y reposo; conectar/desconectar cable, esperar muestreo.
- RF habitual y recepción local; PTT, PCM y Parrot en red privada.
- Cambios de modo y módulos, salida/entrada de vistas, 24 h sin resets.
- OTA desde firmware compatible: carga, validación, activación web, arranque confirmado.
- WebFlasher en una segunda unidad con respaldo: verificación y arranque, repetir prueba con puerto incorrecto y archivo corrupto únicamente en entorno de pruebas.
