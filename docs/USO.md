# Manual de operación

> **Proyecto base:** [ESP32 MMDVM Hotspot — PD2EMC y PD8JO](https://github.com/javastraat/esp32_mmdvm_hotspot). Port comunitario no oficial para Waveshare 4B, por Pablo Arrieta.


[← Inicio](../README.md)

![Pantallas de la aplicación](images/interfaz.png)

*Motor cartográfico real en PC; otras vistas ilustrativas. No son capturas físicas ni valores de meteorología en vivo.*

## Pantallas y módulos

La navegación principal es Mundo → Radio → Red → Sistema. El gesto horizontal opcional cambia entre pantallas. Mundo es la pantalla normal, excepto al recuperar Wi-Fi mediante SoftAP. En Sistema se conservan configuración Wi-Fi, módulos, diagnóstico, ajustes, reparación LCD, reloj, actividad, perfiles y fábrica. Escritorio reúne opciones adicionales.

| Apartado | Uso |
|---|---|
| Mundo | Seleccionar estilo y DEMO; centro y sectores del globo para centrar/rotar, bandera de origen opcional. Indica origen aproximado y datos de llamada. |
| Radio | Indicativo, nombre, modo, destino y estado cuando hay datos; último contacto, duración, slot y BER si el protocolo los proporciona. Pulsar Favorito sobre el TG DMR válido. |
| Red | IP, enlace, QR del SoftAP. Configurar Wi-Fi en Sistema. |
| Sistema → Servicios | Habilitar globo, reloj, clima, sonido, IMU, sol y logo. TODO OFF pausa los servicios opcionales, no el host de radio. |
| Sistema → Ajustes | Tema, tiempo de reposo (1–120 min; 10 min inicial), ciudad, tono/voz y calibración IMU. |
| Sistema → Escritorio | Audio, pulsadores, apariencia, clima, nocturno, desarrollo, avisos y utilidades. |

### Mundo, geografía y llamadas

Los siete estilos reutilizan buffers en PSRAM. Ver [Mundo inteligente](MUNDO_INTELIGENTE.md). La posición de cámara se centra en el país cuando se conoce. Para Argentina, si Zoom AR está habilitado, resuelve provincia explícita de la licencia, luego indicativo LU/LW y finalmente ciudad inequívoca; realiza acercamiento provincial y resalta el área en los siete estilos. No añade coordenadas de ciudad ni presume precisión GPS. Si faltan datos o son ambiguos mantiene el país. El relieve es una textura local de Blue Marble interpolada y límites simplificados basados en Natural Earth. El marcador en pantalla no es una medición de ubicación de transmisión.

En Escritorio > Apariencia, Mundo automático hace que una actividad de radio vuelva a esa pantalla, salvo operaciones sensibles protegidas (contraseña Wi-Fi, OTA, reset, etc.). Volver al finalizar es una opción independiente. Elegir Economía/Equilibrada/Fluida según memoria y carga. DEMO permite verificar provincias conocidas sin transmitir.

### Audio

Audio está desactivado inicialmente, activar servicio solo después de verificar funcionamiento de radio. En Escritorio > Audio elegir avisos por touch, entrada desde red, actividad RF, fin de llamada, enlace y favoritos. Pulsar PRUEBA, ajustar tono/voz y volumen. Requiere el altavoz conectado. Si el diagnóstico informa poca RAM, comprobar mayor bloque y probar con otros opcionales suspendidos. No es decodificación de audio DMR ni un monitor de voz en el altavoz.

### Pulsadores e IMU

BOOT y KEY3 tienen asignaciones independientes corto/doble/largo. KEY3 debe habilitarse explícitamente tras comprobar su entrada EXIO4. No usar durante el arranque; BOOT de 8 s y soltar conserva recuperación de fábrica. Mantener placa inmóvil al tocar CAL. en Sistema > Ajustes > IMU; permite fijar posición neutra para giro del globo. Orientación fija configurable; IMU no es magnetómetro ni GPS.

### Salvapantallas, NTP y clima

El reloj se activa tras el tiempo configurado sin actividad en Mundo. Elegir Digital, Analógico, Orbital o Estación en Escritorio > Apariencia. La actividad o toque despiertan. El modo nocturno reduce brillo y silencia avisos en horario seleccionado, no suspende la radio.

Clima activa caché numérica persistente y consulta después de red + hora válida, no al dibujar el reloj. Configurar ciudad e intervalo; Actualizar ahora solicita consulta sin bloquear la pantalla. El reloj global puede iniciarse desde RTC válida y sincronizarse luego por NTP.

Fuentes de clima:
1. HTTPS a Open-Meteo, si hay RAM interna y bloque contiguo suficientes. Configurar ciudad, zona horaria en web, acceso a Internet y DNS.
2. Relay LAN opcional [extras/weather-relay](../extras/weather-relay/README.md) para trasladar TLS a un ordenador de red.
3. Push LAN HTTP o MQTT [extras/home-assistant](../extras/home-assistant/README.md). Requiere cambiar clave web y autenticar el envío. Nunca exponer los puertos LAN a Internet.

El dato conserva la última respuesta válida en sesión y NVS; tras reiniciar se identifica como caché, con edad según hora local válida; se consulta nuevamente. No se inventan valores si falla. Las imágenes meteorológicas son locales.

## Laboratorio LCD y créditos

Abrir Sistema → Escritorio → Desarrollo → habilitar debug → Laboratorio LCD. Probar 7 MHz o 6 MHz en reposo, confirmar durante 30 s si la imagen es estable, o dejar que regrese al ajuste anterior cuando esté en reposo. La frecuencia confirmada queda guardada si VSYNC concuerda; el valor inicial es 6 MHz, y un arranque anormal usa 6 MHz temporalmente; usar Reparar LCD y patrones de borde a borde para comparar. Reiniciar equipo solicita confirmación y conserva la configuración. Ver [pruebas de campo](PROBLEMAS_CONOCIDOS.md).

En Sistema → Acerca de, arrastrar con el dedo verticalmente. Logos pequeños en flash y repintado acotado; sin animación de créditos ni buffer de imagen adicional.

## Web y radio

Ingresar desde la IP mostrada en Red. El asistente permite configurar identificador real, ID, modo, frecuencia y máster/reflector. La conexión al módem se comprueba por versión/protocolo en System > Modem. Primero verificar un modo conocido en tu red de prueba, después servicios adicionales. Los modos digitales heredados requieren validación física por separado.

El gestor de servicios/hardware enlaza panel Escritorio del **dispositivo** (ruta relativa a su IP, no a GitHub), con prueba de audio, preferencias, trazas y estado. Dirección de ejemplo: `http://IP_DEL_HOTSPOT/w4b-desktop`.

Conservar exportaciones de configuración en privado. El exportador de ajustes original no incluye blobs NVS del escritorio; consultar `GET /api/w4b-debug` para respaldar manualmente esos valores. Los perfiles guardados pueden restaurar ajustes de radio mediante reinicio controlado. Factory reset recupera defaults y SoftAP: borra configuraciones, no reinstala firmware.

## MQTT

Configurar el broker local en servicio MQTT original, con autenticación y ACL; habilitar actividad en opciones avanzadas. Los topics de actividad `<mqtt_status_topic>/activity` y estado `<mqtt_status_topic>/desktop` aportan datos disponibles, estado, RAM/PSRAM y uptime; el topic base es configurable. Los datos de operación/SWL pueden ser personales; no publicarlos innecesariamente. No hay servicio cloud obligatorio.

## Cross Mode

Desde Radio → Cambiar modo, seleccionar el protocolo RF/red. Configurar TG/reflectores vía web siguiendo [Cross Mode](CROSS_MODE.md). Cambiar en reposo.

## Mensajería

Sistema → Escritorio → Mensajes; [configuración y prueba con PC](MENSAJERIA.md). Atlas Solar se selecciona desde Apariencia → Mundo inteligente.


## Navegación web unificada (0.10.2)

| Lugar | Acceso |
|---|---|
| Home | Pantalla y escritorio, Mundo / Atlas Solar, Mensajería |
| Menu → Settings | Pantalla y escritorio 4B, Mundo / Atlas Solar, Servicios y hardware |
| Menu → Messaging | Consola de mensajería, MQTT Config |
| Pantalla y escritorio | Guardar opciones generales y Guardar Mundo (separados); enlaces a LCD, módulos, perfiles y consola |
| Servicios y hardware | Módulos, perfiles, calibración, relay de clima, reparación LCD |

Las páginas usan el mismo menú, tema claro/oscuro persistido por el navegador,
estilos y botones del original. No se cambiaron las rutas anteriores ni la API.
Guardar Mundo conserva borradores de opciones generales; guardar las generales conserva
el borrador de Mundo. Las solicitudes al servidor siguen autenticadas. Una acción guardada en
otra pestaña o pantalla se puede consultar con Actualizar datos; los cambios locales de estas
dos secciones se conservan mientras permanezca abierta la página.
