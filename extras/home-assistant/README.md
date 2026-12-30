# Home Assistant / LAN push
Activa Clima y Sistema > Ajustes > Avanzado > Clima desde LAN.
El código de ciudad se muestra en System > Servicios y hardware (Rosario = 0).
El ESP32 acepta JSON numérico: city, temp (°C), apparent (°C), humidity (%), wind (km/h), code (WMO 0–99), day (0/1).
La estación no consulta Internet en este modo. La API HTTP acepta Basic únicamente para esta ruta y con clave web cambiada; no concede acceso al panel.
Usar HTTP solo en LAN confiable, no publicar este endpoint a Internet; guardar las claves en secrets.yaml.
Ejemplo de rest_command incluido, con parámetros explícitos para no inventar valores si la entidad meteorológica no reporta un campo.
Alternativa MQTT: publicar en <mqtt_status_topic>/weather (no retenido), con los mismos campos y token del comando MQTT. Usar broker con ACL y credenciales; base distinta para cada hotspot.
Telemetría: <mqtt_status_topic>/activity (call_start, call_update, call_end) y <mqtt_status_topic>/desktop (memoria y uptime). No grabar nombres o indicativos en servidores públicos sin revisar privacidad.
