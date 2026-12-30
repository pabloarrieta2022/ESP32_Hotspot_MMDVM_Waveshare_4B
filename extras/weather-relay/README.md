# Relay de clima opcional (LAN)
Si el ESP32 muestra RAM baja en HTTPS directo, la negociación HTTPS sigue necesitando RAM interna y bloques contiguos aunque haya PSRAM libre. Este puente mueve TLS a un servidor Linux/Windows/Docker de tu propia LAN. No es obligatorio: si funciona HTTPS directo dejar el campo relay vacío. Consulta anticipada cuando el servicio clima y reloj están habilitados, hay red y hora válida; no depende de que el salvapantallas esté visible.
1. En esta carpeta: `docker compose up -d` (o `python weather_relay.py`).
2. Comprobar `http://IP_DEL_SERVIDOR:8088/health` desde una PC en la misma red.
3. En web del hotspot, System > Servicios y hardware > Clima: origen de datos. Escribir IP privada del servidor, ejemplo `192.168.1.30:8088`. No incluir http://. Guardar.
4. Entrar a Reloj desde Sistema para probar. Debe aparecer Open-Meteo / relay LAN si hay dato.
El relay consulta HTTPS y valida el certificado; el tramo LAN es HTTP sin autenticación. Limitar el puerto a una LAN privada de confianza, no publicar a Internet. No contiene datos de usuario, solo coordenadas de ciudad.
Se mantienen los límites de respuesta y un caché acotado de 15 minutos.
