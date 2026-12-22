# Mundo inteligente · 0.10.2

> **Proyecto base:** [ESP32 MMDVM Hotspot — PD2EMC y PD8JO](https://github.com/javastraat/esp32_mmdvm_hotspot). Port comunitario no oficial para Waveshare 4B, por Pablo Arrieta.


![Seis estilos del motor C++ renderizados en PC](images/estilos-mundo.png)

## Configuración
- **Touch:** Sistema → Escritorio → Apariencia → Mundo / estilos. También Sistema → Opciones → Mundo y Sistema → Avanzado.
- **Web:** iniciar sesión como administrador. En Home pulsar **Mundo / Atlas Solar**, o en Menu → Settings elegir Pantalla y escritorio 4B / Mundo. URL compatible: `/w4b-desktop#mundo`. Usar **Guardar Mundo** para los controles de esta sección y **Guardar opciones generales** para apariencia, audio, teclas, clima, orientación y demás opciones. Los botones de módulos activan/desactivan inmediatamente; Pausar/Reanudar/Reiniciar requieren Desarrollo.
- **Movimiento:** Estático (sin seguimiento de origen, mantiene el país de reposo), Inteligente (solo anima al cambiar país, conserva último origen y regresa al país configurado en reposo), Continuo (giro en reposo, centra origen durante la comunicación). El centro del globo vuelve al país de reposo; un toque a izquierda/derecha mueve la longitud 35°, arriba/abajo la latitud 25°. Los giros son interpolados y los toques sucesivos se acumulan. El giro manual termina tras el tiempo de regreso configurado o una llamada nueva; centrar mantiene el país hasta la siguiente llamada. No se muestran botones GIRAR/CENTRAR. Los gestos de navegación quedan disponibles fuera de la esfera. El salvapantallas orbital mantiene su giro; el nuevo inteligente es independiente.
- **País de reposo:** Argentina por defecto; elegir otro país mediante lista touch o selector web. Los territorios que no disponen de punto de referencia no se pueden seleccionar.
- **Regreso:** 5, 15, 30, 60, 120 o 300 segundos desde la última actividad atendida. La actividad real tiene prioridad.
- **Zoom AR:** habilita acercamiento provincial en los siete estilos, incluido Atlas Solar, mediante provincia explícita, indicativo LU/LW o ciudad inequívoca; sin datos suficientes, el país. OFF en instalación nueva; se respeta la preferencia anterior al actualizar. El mapa no equivale a ubicación GPS.
- **Día/noche:** aplica el estilo Nocturno según el horario configurado en Escritorio → Nocturno, sin obligar a activar reducción de brillo/audio. Los puntos luminosos de ese estilo son decorativos, no un mapa real de ciudades nocturnas.
- **IMU y luz solar:** opcionales en Servicios; para explorar por inclinación usar el modo continuo. Calibrar la posición de reposo desde Desarrollo → Hardware, o la web de Sistema/Hardware. El sol se calcula con NTP/RTC cuando hay hora válida.
- **Historial geográfico:** marca países reconocidos de la actividad real. El contador diario es distinto del historial visual; reinicia al cambiar de fecha local o reiniciar el equipo. Las demos no cuentan.

## Banderas de origen
Las 246 imágenes RLE RGB565 de flag-icons se leen directamente de flash y se dibujan a 24×18 sin un buffer adicional; se ocultan si no se reconoce el país. En Mundo se ubican junto a los datos del indicativo (o el país de reposo sin actividad previa); Radio las muestra junto a la ubicación. La opción Sistema → Escritorio → Apariencia → Banderas de origen, o «Ocultar banderas de origen» y Guardar opciones generales en /w4b-desktop, conserva el ajuste.

![Vista del globo sin botones](images/mundo-touch.png)

## LCD
En Laboratorio LCD (requiere modo Desarrollo), seleccionar 6, 7 u 8 MHz y esperar la medición VSYNC aproximada. Confirmar en 30 segundos si el valor concuerda y la pantalla está estable. Se confirma solo en reposo, no durante RF/OTA; si no se confirma vuelve al ajuste anterior en reposo. La web consulta el estado sin recargar todo el formulario. El valor de fábrica es 6 MHz; un reinicio anormal utiliza 6 MHz por seguridad, con pausa temporal del globo (reactivar sin borrar ajustes). No se garantiza que desaparezca el ruido; registrar frecuencia, DMA, estado del módem y fotografías.

## Memoria
El framebuffer hardware de 450 KiB sigue en PSRAM. El globo conserva una imagen 320×320 RGB565, 200 KiB, mientras está visible. Usa 125 KiB de scratch PSRAM durante renderizado y los libera después de 10 segundos quieto. Si se sale de la vista se libera el globo completo. Enlace, RF y audio siguen sujetos a los controles de prioridad anteriores. El LCD necesita RAM interna para DMA y Wi-Fi; PSRAM no sustituye todos los recursos.

## Clima y audio
El servicio de clima recupera la caché antes de esperar una consulta TLS. El reintento directo se protege con umbral de memoria; si no puede establecer TLS, usar el relay LAN (configuración en `/system-hardware`) o push existente. No se reduce el umbral de la pila o Wi-Fi sin ensayo real. En Audio habilitar servicio, avisos de llamada y el origen correspondiente (Red/RF); el estado «Muestras enviadas por I2S» verifica la escritura al controlador, no que el parlante emita sonido.

## Prueba rápida después de actualizar
1. Confirmar que Wi-Fi, módem, identificadores, perfiles y demás opciones existentes se conservaron.
2. En modo Inteligente mantener reposo, ejecutar DEMO de España y Japón, volver al país de reposo. Activar Zoom AR y DEMO de Argentina para comparar.
3. Cambiar un estilo desde web y luego desde touch; abrir de nuevo ambos menús para comprobar la persistencia.
4. Habilitar Desarrollo, probar 7 MHz, esperar VSYNC, confirmar y reiniciar normalmente; comprobar frecuencia. Comparar con 6 MHz.
5. Probar Audio, KEY3, clima directo/relay, RF y Cross Mode por separado. No hacer factory reset para una simple actualización.

## Atlas Solar (séptimo estilo)

En **Sistema → Escritorio → Apariencia → Mundo inteligente → Estilo: ATLAS SOLAR** o en el panel web de Escritorio. Activar también el módulo Sol/Iluminación solar de Servicios. Proyección rectangular equirectangular de 448 × 224 píxeles, textura terrestre local, fronteras, país y bandera de origen, historial geográfico opcional. Centro del mapa = país de reposo; los laterales desplazan longitud; el centro vuelve a casa. Es compatible con reposo orbital/inteligente. Atlas Solar también realiza el acercamiento provincial en este port, con una ventana rectangular centrada y escala adaptada a los límites de la jurisdicción; la zona iluminada sigue calculándose en las coordenadas reales de cada píxel.

El motor calcula declinación y longitud subsolar respecto de UTC (aproximación de NOAA por día del año y minutos UTC). Sombreado gradual en la franja de crepúsculo, cambiante por estación y hora, refresco cada minuto si está quieto. Si UTC no es válido o Sol está deshabilitado, muestra el mapa sin suponer la posición solar. No consulta internet para cada cuadro; usa NTP/RTC ya existentes. El tema nocturno no sustituye el Atlas Solar, para conservar su función. El mapa es ilustrativo, no predicción de propagación HF ni medición de luz real.

Usa 100352 píxeles RGB565 dentro del mismo lienzo PSRAM de 102400 píxeles que usa el globo y libera los tres arreglos scratch de la proyección esférica (125 KiB). No se añade framebuffer LCD. El modo inteligente deja de animar al quedar en reposo; el continuo limita el refresco del Atlas Solar a aproximadamente 3 fps como máximo. El motor cede CPU por franjas; siguen vigentes los controles de reloj y recuperación LCD. La validación física de ruido y rendimiento corresponde a la placa.


## Identificación provincial por indicativo

Con Zoom AR habilitado y origen Argentina, el orden de resolución es:
1. Provincia explícita válida en los datos de la licencia/registro.
2. Indicativo ordinario LU/LW, numeral 1–9 y sufijo de dos o tres letras. Se admite minúscula, espacios exteriores y sufijos operativos /P, /M, /MM, /AM y /QRP.
3. Ciudad inequívoca en el diccionario local preexistente.
4. Si no se identifica una provincia, resaltar Argentina sin adivinar.

La tabla sigue la distribución de sufijos del [Reglamento ENACOM, Resolución 3635/2017, apartado 8](https://www.enacom.gob.ar/multimedia/normativas/2017/res3635%20%28octubre%29.pdf#page=22). Se refiere al distrito de la licencia, no a la posición RF actual, especialmente en operación móvil/portable. No requiere conexión externa ni base de datos adicional. Los prefijos especiales/históricos, indicativos ambiguos, IDs DMR puramente numéricos o región Z (Antártida e islas del Atlántico Sur, no separada en nuestra cartografía local) no se interpretan mediante el sufijo. Si no hay otra información válida, se mantiene el país.

| Sufijo | Distrito | Sufijo | Distrito |
|---|---|---|---|
| A / B / C | CABA | M | Mendoza |
| D / E | Buenos Aires | N | Santiago del Estero |
| F | Santa Fe | O | Salta |
| GA–GO | Chaco | P | San Juan |
| GP–GZ | Formosa | Q | San Luis |
| H | Córdoba | R | Catamarca |
| I | Misiones | S | La Rioja |
| J | Entre Ríos | T | Jujuy |
| K | Tucumán | U | La Pampa |
| L | Corrientes | V | Río Negro |
| W | Chubut | XA–XO | Santa Cruz |
| XP–XZ | Tierra del Fuego | Y | Neuquén |

El acercamiento hace transición país → provincia y respeta el regreso, movimiento, touch, historial y opción Zoom AR existentes. El modo Estático conserva el país de reposo por diseño; usar Inteligente o Continuo para seguir llamadas. Para verificar, DEMO recorre tres indicativos ilustrativos argentinos sin estado/ciudad (Santa Fe, Córdoba y Mendoza), no transmite RF.
En Atlas Solar se usa la misma textura regional/raster de flash y el mismo lienzo RGB565; sin nuevo buffer ni tarea. Casos de detalle pequeño como CABA quedan limitados por la resolución cartográfica original; no son mapas urbanos.

![Capturas del motor C++ en PC con zoom solar y estilos previos](images/zoom-provincial-0101.png)
