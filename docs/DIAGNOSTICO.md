# Diagnóstico y recuperación

[Inicio](../README.md) · [Instalación](INSTALACION.md)

| Síntoma | Comprobación |
|---|---|
| No arranca o vuelve a otra versión | Estado de partición y confirmación en System → Firmware; esperar 60 s con LCD preparado y radio en reposo. No repetir reinicios durante periodo de prueba. |
| OTA muestra pausa negra | Se detiene RGB/DMA durante Flash para proteger la escritura. Verificar progreso en web y esperar el mensaje de imagen validada. No cortar alimentación. |
| Rechazado por rollback | Revisar `bootState`, esperar confirmación automática o pulsar Confirmar arranque. Si no puede confirmar, usar recuperación USB de layout conocido. |
| USB/batería con guiones | Revisar AXP2101 en /w4b-power. La fuente se lee aproximadamente cada 10 s; no se fabrican valores. |
| Ruido vertical o LCD corrupto | En Desarrollo/Laboratorio LCD: probar 6 MHz, confirmar y/o resincronizar. No cambiar frecuencia durante radio u OTA. El ruido físico no está garantizado como resuelto. |
| Wi-Fi sin IP | Revisar SoftAP/QR, contraseña y DHCP. Configurar red desde LCD. |
| Clima no disponible | Confirmar NTP, ciudad, servicio y estado de RAM; considerar relay LAN. |
| PTT no activa | Permiso PTT local, modo enlazado, radio libre, RAM suficiente y micrófono; PCM16/PCM8 para verificar audio. |
| YSF no retransmite WIRES-X | Comparar estación RF desde mismo hotspot y PTT local; DN/VW y DIRECT/Legacy, DG-ID, contadores y prueba coordinada. UDP no prueba retransmisión. |

## Monitor de recursos

- `/w4b-live` y `/api/w4b-live`: módulos solicitados/asignados, historial, RX/TX, red y módem.
- `/system-hardware` y `/w4b-power`: configuración, audio y batería.
- `/api/w4b-ota-status`: fase de carga, bytes recibidos/escritos, partición y estado de validación (administrador).
- USB TO UART a 115200: log técnico, causa de reset, heap interno y PSRAM, bloque contiguo y mínimo.

No confundir RAM estática del compilador con heap libre real. Deshabilitar únicamente servicios opcionales que no utilice. No forzar guardas de memoria.

## Recuperación

Conserve respaldo de preferencias y una imagen anterior de este proyecto. El paquete USB de recuperación verifica la tabla de particiones antes de escribir app0 y otadata, sin sobrescribir NVS, app1 ni almacenamiento. Si la tabla es desconocida, deberá hacer una instalación inicial destructiva después de respaldar. No flashee firmware original o de otra placa.
