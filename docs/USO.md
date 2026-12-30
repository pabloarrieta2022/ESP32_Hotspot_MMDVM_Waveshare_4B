# Manual de operación · Release 1.0.0

[Inicio](../README.md) · [Instalación](INSTALACION.md)

## Primer arranque

El logo del proyecto muestra el crédito By Pablo Arrieta © 2027 y PD2EMC/PD8JO aproximadamente seis segundos, sin detener los servicios de radio y red. Si la opción logo está desactivada se omite. El SoftAP y QR se muestran cuando corresponde. Desde Menú → Red / Wi-Fi, escanee, seleccione red y escriba la clave. El password solo se guarda si conecta. Alternativamente use la red SoftAP y el panel web.

Configure indicativo e ID propio, frecuencia/módem y parámetros según su licencia. Nunca use el indicativo de otra estación. Seleccione modo digital y destino; el hotspot opera un modo RF/red activo a la vez.

## Pantallas

| Acceso | Función |
|---|---|
| Mundo | Atlas Solar, origen aproximado de llamadas, país/bandera, hora UTC, reflector o servidor, frecuencia RF y vúmetro si Terminal está activo |
| Radio | Estado actual, cambio de modo, actividad y contactos |
| Red | Wi-Fi, IP, escaneo y configuración |
| Menú | Administración táctil; grupos de Estado, Estación/RF, Modos, Puentes, Red, Servicios, Hardware y Sistema |
| Radio Terminal | Recepción por parlante y PTT desde los micrófonos locales; TX/DIAG junto al título |
| Actividad | Resumen de llamadas, historial y protocolo |
| Diagnóstico/Estado | RAM, PSRAM, red, módem, OTA, métricas y gráficas |
| Reposo | Reloj, clima y modo de pantalla apagada opcional |

El encabezado común indica fuerza Wi-Fi y **USB** cuando el AXP2101 detecta VBUS, o icono/porcentaje de batería cuando funciona a batería. Un valor desconocido se indica con guiones, no con un porcentaje inventado. La lectura se almacena en caché para no saturar I²C; los cambios pueden tardar hasta el siguiente muestreo (aprox. 10 s). La pantalla apagada voluntariamente y la pausa de seguridad OTA son excepciones. En Menú → Hardware / Batería, o panel web `/w4b-power`, vea tensión, fuente y estimación/calibración. No se modifica el circuito de carga.

## Atlas Solar

Vista de día/noche calculada a partir de UTC (NTP o RTC válido), con retorno al país de reposo. Las llamadas pueden mover el mapa a país de origen; cuando se distingue provincia argentina por datos o indicativo, se resalta la región (no ubicación GPS). Si faltan datos, se mantiene una localización aproximada. Los ajustes de zoom, transición, bandera y regreso se encuentran en apariencia / geografía; varias representaciones se conservan internamente, pero el escritorio principal usa Atlas Solar.

## Servicios

Los módulos opcionales se administran desde el menú o `/system-hardware`. No es necesario mantener una pantalla abierta: el hotspot, la radio, red y web continúan de forma concurrente. Atlas, gráficas y datos temporales liberan recursos al cambiar de vista. Monitor de audio sigue si se habilitó; el clima se conserva en caché. Ajuste el reposo y ciudad; si HTTPS directo no tiene RAM suficiente, puede utilizar el relay meteorológico LAN incluido. No se inventa información de clima si no hay datos.

## YSF / Argentina Link

Seleccione modo YSF y busque reflector por nombre o ID en Menú → Buscar reflector YSF. Argentina Link usa YSF 79776; su sala WIRES-X es 40831. Son sistemas distintos: una transmisión aceptada por UDP no garantiza que el enlace transmita por WIRES-X. Configure DG-ID y modo DN/VW según la red. Para pruebas, use reflector privado y Parrot. Ver [Radio Terminal](RADIO_TERMINAL.md).

## Web

Entre a la IP del equipo desde un navegador en la LAN. La web permite los ajustes completos, copias, firmware, información de radio y funciones por protocolo. Mantenga credenciales privadas y no exponga el panel directamente a Internet. Para volver a valores originales, use el restablecimiento de fábrica con respaldo; borra configuración, no firmware. Los enlaces de soporte y firmware apuntan al repositorio exclusivo 4B.

## Mensajería, módulos y pulsadores

MQTT y consola de mensajes son opcionales, no implican SMS universal en todas las redes. Consulte [Mensajería](MENSAJERIA.md). Los pulsadores BOOT y KEY3 son configurables por separado, con la recuperación larga de BOOT reservada; no presione BOOT al encender salvo para flashear.
