# v0.12.0 Full Touch Control RC

> **Proyecto base:** [ESP32 MMDVM Hotspot — PD2EMC y PD8JO](https://github.com/javastraat/esp32_mmdvm_hotspot). Port comunitario no oficial para Waveshare 4B, por Pablo Arrieta.


Este release candidate conserva la base funcional del port Waveshare 4B. No se cambian los pines, particiones, controladores RGB, opciones del escritorio, globo, Atlas Solar, modos digitales, cross-modes ni mensajería.

## Buscar y conectar
1. Abrir Ajustes (menú principal) → Modos digitales → YSF / C4FM → Conectar reflector YSF.
2. Pulsar BUSCAR EN LISTA. La lista se carga usando las funciones de directorio del firmware. Si no está disponible, pulsar ACTUALIZAR y esperar en reposo con Wi-Fi.
3. BUSCAR abre teclado. Buscar por ID, nombre o host. Las flechas recorren páginas de cinco resultados.
4. Pulsar el resultado para completar el formulario (no transmite ni conecta todavía). Revisar datos y GUARDAR → CONFIRMAR. En D-Star/M17 elegir módulo. En DMR revisar contraseña, identidad y parámetros RF.
5. En YSF/FCS la columna derecha alterna favorito; '*' indica favorito. Esto utiliza los favoritos originales. La conexión real debe verificarse en Radio/actividad, no se confunde solicitud aceptada con enlace establecido.
6. Para FCS usar Conectar FCS. D-Star, M17, NXDN, P25, XLX y DMR tienen buscador equivalente. Seleccionar TG DMR busca en la lista BrandMeister (es orientativa para redes privadas); la acción solicita enlace al DMR conectado. Los formularios YSF→DMR y NXDN→DMR también permiten buscar TG. El host manual siempre sigue disponible.

El buscador usa filtros locales y una copia acotada de cinco filas. Lectura de directorios, actualización y favoritos en tarea web (sin nuevas tareas ni copia completa de listas). No genera reflectores ficticios.

## Administración
- Modos, cross-modes, estación, RF, Wi-Fi, MQTT, Telegram, DAPNET, HamPager, WireGuard, UniversalMesh, hora, pantalla/clima/audio/Atlas y mensajes: se mantienen los formularios y páginas anteriores.
- Sistema → Listas: solicitar actualización de todas y configurar pausa DMR.
- Sistema → Administración: usuario/clave/puerto del panel, reinicio y servicios.
- Ajustes → Módem: depuración; pines y baudrate de hardware se muestran como solo lectura.
- Sistema → Copia y restauración: guardar por nombre, buscar copia existente, restaurar o eliminar con confirmación. Las copias contienen credenciales: no compartirlas.
- Sistema → LittleFS: crear carpeta, seleccionar archivo, eliminar con confirmación, escribir propietario. Para explorar carpetas tocar la fila; la zona derecha selecciona para eliminar. Es posible escribir la ruta absoluta manualmente. No eliminar archivos de sistema o listas que estén en uso.
- Sistema → Firmware: consulta y avisos. No descarga firmware de un origen no autorizado.
- La placa de este perfil no incluye SD; el almacenamiento local es LittleFS.

## Límites del candidato
La meta Full Touch requiere todavía auditoría completa de todos los parámetros de cada formulario, historial de reflectores, favoritos de otros modos, reproducción de audio del navegador, importación/exportación de archivos hacia otros equipos y OTA desde origen exclusivo autorizado; estas últimas operaciones no se declaran nativas. No se desactivan controles de seguridad ni se habilitan pines no compatibles. El HTML de vista previa v0.11.0 se conserva como referencia histórica y no representa las nuevas pantallas.

## Validación física
Compilar con `py -m platformio run -e waveshare-4b`, guardar respaldo y cargar sin borrar flash si la tabla de particiones es la misma. Probar desde el propio LCD: Wi-Fi, identidad, DMR, búsqueda YSF/FCS, desconexión, favoritos, cambios web/LCD, reinicio, copias, memoria y estabilidad gráfica. Probar otros modos uno por uno, sin transmisión activa durante cambios. El SDK ESP32 no está disponible en el entorno donde se ha preparado este paquete; las pruebas host no sustituyen estas pruebas.
