# Diagnóstico y validación de campo

> **Proyecto base:** [ESP32 MMDVM Hotspot — PD2EMC y PD8JO](https://github.com/javastraat/esp32_mmdvm_hotspot). Port comunitario no oficial para Waveshare 4B, por Pablo Arrieta.


[← Inicio](../README.md)

## Qué medir

Sistema → Diagnóstico muestra RAM interna libre, mínimo histórico, mayor bloque interno y PSRAM libre, en **KiB**, no kilobits. El total de PSRAM libre no sustituye un bloque interno apto para DMA, Wi-Fi, pila de tareas, I2S o TLS. La RAM estática informada al compilar tampoco representa el heap dinámico.

![Diagnóstico conceptual de recursos](images/recursos.png)

En Sistema → Escritorio → Desarrollo, habilitar debug solo durante pruebas. Los niveles OFF/ERROR/WARN/INFO/DEBUG/TRACE son configurables por Radio, Red, Interfaz, Clima, Audio, RTC y Recursos. Se registran transiciones y eventos acotados, no todas las tramas de radio. Se pueden pausar, reanudar o solicitar reinicio de servicios opcionales; no del núcleo MMDVM. Los avisos recientes están en memoria temporal.

- Monitor USB-to-UART: `py -m platformio device monitor --port COM38 --baud 115200`.
- Página web autenticada: `/w4b-desktop`.
- JSON autenticado: `GET /api/w4b-debug` (abrir con sesión admin; exportar desde panel).
- Acciones autenticadas: `POST /api/w4b-desktop`: opciones, audio-test, weather-refresh, lcd-repair, lcd-clock (6/7/8), lcd-confirm, reboot (confirmación), pause/resume/restart según módulo. Ver esquema en [handler](../src/web/handlers/w4b_desktop_api.h).
- Laboratorio LCD: PCLK, retorno temporal, reparación, contador, filas DMA, patrones y reinicio normal. Autodiagnóstico: pantalla RGB y touch, prueba audio, calibrar IMU, reparar LCD, estados RTC/NTP, módem y wifi RSSI. RSSI Wi-Fi no es RSSI RF.

No publicar claves ni logs completos que puedan contener datos personales. Quitar SSID, IP pública, identificadores y contraseñas del reporte cuando no sean imprescindibles.

## Problemas frecuentes

Ver [problemas conocidos](PROBLEMAS_CONOCIDOS.md), especialmente el ruido en el extremo izquierdo del panel.

| Síntoma | Actuación |
|---|---|
| COM no aparece | Cable de datos, puerto USB-to-UART, driver y Administrador de dispositivos. |
| Cannot connect / waiting for sync | Cerrar monitor, BOOT al ciclo de encendido según guía, bajar velocidad a 115200. |
| Pantalla negra / panel inestable | Confirmar placa 4B; verificar log PSRAM; probar Reparar LCD. No cambiar retrospectivamente el pin BL ni la tabla. |
| Módem no detectado | Desconectar alimentación, comprobar UART cruzada 3,3 V, masa y alimentación del módem; no usar USB nativo. Ver System > Modem. |
| AP sin IP | Ver QR/IP/DHCP en LCD, probar olvidar red y reconectar; observar log antes de factory reset. |
| Error de máster digital | Verificar DNS, IP/puerto, ID, clave de red, modo y frecuencia según red; no compartir secretos. |
| Clima RAM baja | Ver bloque interno, liberar extras, probar relay o push LAN sin quitar TLS al proveedor. |
| No se escucha aviso | Habilitar Audio, probar manual, comprobar parlante y diagnóstico del codec/I2S. |
| Provincia no resaltada | DEMO, datos de estado/ciudad resueltos en licencia; no se infiere dato ausente. |
| OTA rechazada | Usar solo firmware.bin W4B de release verificado. No usar factory ni upstream de otro hardware. |
| Reinicios | Apuntar motivo de reset, min heap y bloque; desactivar extras, no repetir ERASE sin respaldo. Si no recupera, utilizar USB y guía de recuperación. |

## Matriz RC (completar en un equipo físico)

Registra firmware, revisión, módem/versión, entorno/red, duración y resultados. Los siguientes casos no están certificados en placa por este paquete:

- [ ] Arranque limpio, LCD, touch y ausencia de reinicios.
- [ ] AP/DHCP/QR Android y Wi-Fi local; reconfiguración tras factory reset.
- [ ] DMR RX/TX, identidad/estado/nombre, BER y continuidad de llamadas.
- [ ] Otros modos digitales del módem y master/reflector real (uno por vez).
- [ ] Siete estilos, los tres movimientos, país de reposo, DEMO y zoom provincial opcional.
- [ ] Audio real, volumen, BOOT/KEY3, IMU, modo nocturno y scroll.
- [ ] Reloj NTP, RTC tras corte con respaldo válido, clima directo y/o relay.
- [ ] Pantallas/servicios suspendidos, consumo mínimo/mayor bloque; prueba 24 h o más con llamadas periódicas.
- [ ] OTA web válida y rechazo de imagen incompatible; recuperación por USB si hiciera falta.
- [ ] MQTT y perfiles, si se utilizan.

Las verificaciones de host y compilación documentadas realmente están en [BUILD_STATUS.txt](../BUILD_STATUS.txt). No usar indicadores de compilación como evidencia de funcionamiento físico.

## Pruebas Cross Mode
- Antes de activar cualquier puente, anotar RAM interna libre, mínimo histórico, mayor bloque y PSRAM. Repetir con red enlazada, en llamada y en reposo.
- Desde Radio → Cambiar modo, pasar a cada puente en reposo. Comprobar que el modo anterior se conserva si no hay reserva; consultar avisos y `/api/mode-core`.
- Verificar contadores, BER cuando esté disponible, fin de TX/RX, 10 cambios de modo en reposo y reconexión de red. Para una prueba prolongada, vigilar las mismas métricas durante al menos una hora.
- El tamaño de los buffers Cross Mode debería aumentar en la primera activación de cada puente y permanecer constante al volver a él. El resto de tareas y servicios se miden por separado.
- Si hay reinicio, caída de enlace o degradación de RAM, guardar el log UART a 115200 y el diagnóstico web. Volver a modo DMR nativo y, si corresponde, a la imagen RC2 anterior.

## Pruebas Atlas Solar y mensajería
- En Mundo, elegir Atlas Solar, activar iluminación Sol y confirmar hora UTC/NTP; tocar ambos laterales y el centro. Comparar un país de demo con el país en reposo. Probar otros estilos y zoom AR sin cambiar las preferencias.
- En Mensajes, probar con PSRAM y servicio apagado/encendido; cola de cuatro, acuse desde otro nodo, desconexión/reconexión y recepción durante radio. Registrar mínimo de RAM y mayor bloque. No enviar tráfico RF de prueba para validar la consola IP; la herramienta PC permite ensayo aislado.
- Probar preservación del flujo RF y de los ocho crossmode antes y después de activar Mensajes. Verificar ruido LCD y audiotono físicamente; probar 6 MHz en el Laboratorio si fuese necesario.


## Pruebas de zoom provincial
- [ ] En modo Inteligente, activar Zoom AR y recorrer DEMO de Santa Fe, Córdoba y Mendoza en los siete estilos, incluida la vista solar. Desactivar Zoom AR: se mantiene el país.
- [ ] En llamada real, verificar que el indicativo LU/LW sin estado/ciudad alcanza su distrito (no posición GPS); ID numérico sin datos conserva país o ausencia de origen.
- [ ] Cambiar de estilo durante zoom, tocar centro y laterales, confirmar regreso configurable.
- [ ] Atlas Solar: con NTP/RTC válido y Sol habilitado, revisar iluminación durante zoom y al retornar; con Sol deshabilitado, mapa neutro.
- [ ] Registrar RAM interna libre/mayor bloque y PSRAM, VSYNC/ruido LCD, llamadas continuas, Wi-Fi, clima, audio, Cross Mode, mensajes y OTA; comparar con 0.10.0.


## Pruebas de integración web
- [ ] Desde Home, navegar a Pantalla y escritorio, Mundo / Atlas Solar y Mensajería.
- [ ] Desde Settings y Messaging usar los mismos enlaces; menú y footer presentes.
- [ ] Cambiar claro/oscuro y navegar entre páginas; el tema se conserva.
- [ ] Modificar una opción general, guardar Mundo, verificar que el borrador siga visible. Repetir a la inversa.
- [ ] Revisar 6/7/8 MHz en Laboratorio LCD y frecuencia real en Servicios/hardware.
- [ ] Probar en PC y móvil, con radio/OTA inactivos. Registrar RAM y carga real en la placa.
