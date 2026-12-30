# Contribuir

> **Proyecto base:** [ESP32 MMDVM Hotspot — PD2EMC y PD8JO](https://github.com/javastraat/esp32_mmdvm_hotspot). Port no oficial para Waveshare 4B.

Gracias por colaborar con un port experimental para radioaficionados.

1. Lee [LICENSE](LICENSE), [créditos](CREDITS.md) y [arquitectura](docs/ARQUITECTURA.md).
2. Usa una rama corta y una modificación enfocada; conserva el único perfil waveshare-4b y los créditos originales. No introduzcas activos o código sin derechos de redistribución.
3. Ejecuta `python -m platformio run -e waveshare-4b` y las pruebas host relevantes. No requieras un módem físico para las pruebas de CI.
4. Adjunta logs sanitizados, hardware/módem, versión, RAM libre/mínima y bloque contiguo, resultado de pruebas de RF cuando corresponda. No adjuntes claves de DMR/Wi-Fi/MQTT o snapshots de configuración.
5. Abre Pull Request explicando alcance, riesgos y resultados. No envíes binarios/archivos de .pio al repositorio.
6. Las modificaciones del firmware derivado deben mantenerse bajo la misma licencia no comercial; confirma que puedes aportar la contribución bajo esos términos. Terceros permanecen bajo sus licencias.

La estabilidad de radio prevalece; los servicios adicionales deben ser pausables y con consumo acotado.
