# Mensajería IP · Full Touch RC

> **Proyecto base:** [ESP32 MMDVM Hotspot — PD2EMC y PD8JO](https://github.com/javastraat/esp32_mmdvm_hotspot). Port comunitario no oficial para Waveshare 4B, por Pablo Arrieta.


Servicio adicional e independiente del núcleo MMDVM. **Desactivado de fábrica** para no sumar consumo en equipos que no lo utilizan. No modifica los modos de voz ni el encaminamiento DMR de datos existente.

## Configurar por touch

1. **Sistema → Escritorio → Mensajes → Config**. Activar Servicio y Mensajes IP. También aparece Mensajes en Sistema → Servicios, con acceso directo a la configuración. TODO OFF deshabilita la mensajería junto a los servicios visuales (en reposo). El monitor de cabeceras DMR y el aviso audible son opciones separadas.
2. Elegir un Nodo único (p. ej., `LU5FB-01`) y un Grupo común (p. ej., `rosario`). Ambos aceptan de 1 a 16 caracteres ASCII alfanuméricos, guion y guion bajo. El valor inicial es W4B-XXXXXX, derivado de la MAC; grupo local.
3. En **Broker MQTT**, configurar o conservar el servicio MQTT general existente, servidor, puerto, usuario y clave. Guardar para el próximo reinicio; no cambia una conexión activa. Se comparte con clima y telemetría. Si ya se conecta al broker correcto, no es necesario modificarlo. Para reiniciar normalmente, usar Desarrollo → Laboratorio LCD → Reiniciar (solo en reposo) o desconectar y volver a alimentar cuando no haya RX/TX ni OTA.
4. En **Mensajes → Nuevo**, elegir destino, escribir texto y enviar. Se acepta ASCII imprimible de 1 a 120 caracteres. La pantalla conserva el borrador si llega una llamada. Tocar un mensaje para leerlo completo; los recibidos permiten responder.
5. El historial muestra hasta 16 registros (cuatro páginas). El borrado requiere confirmación y también descarta el envío pendiente.

## Web

Desde Escritorio, **Abrir consola**, o `http://IP_DEL_HOTSPOT/w4b-messages`. Requiere la autenticación administrativa de la web existente. Todas las nuevas opciones también se pueden editar aquí. El navegador consulta el historial cada 3 s cuando está visible. El API no devuelve la clave del broker; vacío conserva la actual, “Borrar clave” la elimina. Guardado del broker diferido al siguiente arranque; cancelar si no se desea aplicarlo.

## Prueba de dos nodos o PC

Configurar dos equipos con igual broker/grupo y distinto Nodo. Desde A enviar a B; B debe recibir y A debe pasar de Publicado a Acuse nodo. Con un solo hotspot se puede probar desde PC (Python 3):

```bash
python -m pip install paho-mqtt
python extras/messaging/mqtt_console.py --broker 192.168.1.100 --group rosario --node PC-TEST --user operador
```

En el hotspot enviar a PC-TEST. Para probar el sentido PC → hotspot, detener el proceso anterior y ejecutar:

```bash
python extras/messaging/mqtt_console.py --broker 192.168.1.100 --group rosario --node PC-TEST --user operador --to LU5FB-01 --text "Hola desde PC"
```

La contraseña se pide en la consola, no como argumento. Usar los nombres realmente configurados. La herramienta no requiere un módem ni una red digital.

## Protocolo IP abierto a nodos propios

Topic de destino: `w4b/msg/v1/<grupo>/<nodo>`.

Payload de ejemplo: `M1|LU5FB-01|1234abcd|Hola Rosario`.
El nodo receptor envía a `w4b/msg/v1/<grupo>/LU5FB-01`: `A1|PC-TEST|1234abcd`.

Identificador no nulo de 8 hexadecimales; texto ASCII imprimible; se permite la barra vertical dentro del texto. Publicación QoS 0 **sin retain**. El emisor no reutiliza intencionalmente identificadores, el receptor deduplica dentro de su historial. Un ACK es evidencia de recepción por la aplicación del nodo, no de lectura, no de transmisión RF. No hay reintento automático tras publicación: evita duplicados en redes externas. El mensaje en cola espera hasta 10 min; tras publicar, 60 s sin ACK cambia a Sin acuse. Puede llegar un ACK tardío si el registro sigue presente. Máximo 4 pendientes; los registros más antiguos no en cola se sobrescriben.

Estados: En cola → Publicado → Acuse nodo / Sin acuse; Vencido si no pudo salir; Recibido IP en el receptor. La cola y el historial son **volátiles**, no sobreviven a reset o deshabilitación. Cambiar grupo/nodo borra las entradas de esa identidad. El servicio solo crea su almacenamiento opcional en PSRAM (aprox. 2.5 KiB); no crea tareas adicionales ni escribe cada mensaje en flash. Envía/publica ACK en la tarea MQTT existente, máximo una acción cada 500 ms, en reposo de radio y sin OTA.

## DMR y redes digitales

Con el monitor DMR activo, se muestran cabeceras válidas de datos nativos RF/red (origen, destino ID/TG, DPF, bloques). No se decodifica el cuerpo SMS ni se genera una respuesta RF. No confundir “Datos DMR” con un mensaje recibido. Las tramas que antes encaminaba el firmware mantienen su ruta. Los ocho crossmode son puentes **de voz**, no de texto. Una integración HBlink4 u otro servidor puede usar el protocolo MQTT descrito; para convertir SMS nativos hace falta una pasarela probada para el formato y la red/radio específicos. La consola IP funciona con cualquier modo de voz activo.

## Seguridad y pruebas pendientes

Broker privado con autenticación y ACL: permitir a cada cliente suscribirse únicamente a su propio topic, y publicar a destinos autorizados del grupo. No usar brokers públicos ni retained messages, no transportar secretos. El MQTT existente usa TCP sin TLS, y el servidor HTTP no debe exponerse a Internet. ACL y segmentación de LAN son necesarios; no hay cifrado adicional ni firma de aplicación. El firmware no puede identificar el bit retain a través del callback de PubSubClient; limpiar mensajes retenidos existentes y prohibir retain en la configuración del broker cuando sea posible. Verificar el audio en la placa y el intercambio real con broker antes de uso operativo.

## Integración web
Acceder desde Home → Mensajería, Menu → Messaging → Consola de mensajería o el acceso en MQTT Config. La ruta anterior `/w4b-messages` se conserva. La consola usa navegación, tema claro/oscuro y diálogos del panel original. Los mensajes siguen viajando por MQTT/IP; el monitor DMR no codifica SMS RF.
