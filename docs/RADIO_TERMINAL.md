# Radio Terminal · Local e independiente

[Inicio](../README.md) · [Cross Mode](CROSS_MODE.md)

Los micrófonos ES7210 y el parlante mediante ES8311 utilizan PCM a 8 kHz para los vocoders compilados en el ESP32-S3. No requiere computadora ni servidor de códec para voz local. El monitor web sigue disponible. El PTT del terminal transmite a la **red digital** del modo activo, no convierte automáticamente el micrófono en una transmisión RF del módem.

## Configuración

1. Menú → Radio Terminal. Habilite Terminal, Monitor y ajuste volumen.
2. Para probar RX, espere una transmisión válida en la red o RF compatible. Verifique vúmetro y descartes.
3. Configure destino/modo, autorice PTT solo si corresponde y mantenga pulsado al hablar. Suelte para finalizar. La protección detiene PTT si se pierde enlace, hay radio activa, OTA o falta memoria.
4. Utilice PCM16/PCM8 para probar captura/reproducción sin emitir. Seleccione MIC AUTO/ADC1/ADC2 y ajuste ganancia mediante el slider.
5. En **TX / DIAG**, disponible al lado del título, seleccione DIRECT o Legacy, DG-ID y AGC TX.

| Modo | RX local | TX local a red |
|---|---|---|
| YSF DN | AMBE+2 | AMBE+2, DN |
| YSF VW | IMBE | IMBE, VW |
| DMR | AMBE+2 | TS2, grupo seleccionado |
| NXDN | AMBE+2 | ID propio, grupo enlazado |
| P25 | IMBE | Fase 1, voz clara |
| D-STAR | AMBE | DExtra/DCS, indicativo propio |
| M17 | Codec2 | Codec2 3200 |
| Cross Mode | Tap de voz donde disponible | Puente RF/red; no implica PTT local |
| POCSAG | No voz | No aplica |

Las rutas dependen de datos de voz claros válidos; YSF V/D1 no implementado en el monitor local. No garantiza compatibilidad de todos los reflectores.

## Primera prueba YSF

Pruebe en reflector privado/Parrot con DN, DIRECT, DG-ID 00, MIC AUTO, AGC TX habilitado, ganancia 50%. Compare audio y estadísticas. DIRECT crea cabecera y tramas de estación local; Legacy conserva el perfil anterior para comparación. DN y VW son vocoders y formatos distintos. Para Argentina Link, reflector YSF 79776 y sala WIRES-X 40831; coopere con un corresponsal que confirme audio en ambos lados. Mantenga la frecuencia de RF configurada.

Se conservan pruebas PCM y AGC TX/RX independientes. El AGC TX limita sobrecarga según códec; la prueba sintética anterior mostró mejora de clipping, pero la calidad subjetiva del micrófono y retransmisión WIRES-X necesitan validación de campo. La prueba experimental C2 de laboratorio no se presenta como botón; el modo M17 Codec2 sigue integrado.

Los componentes tienen licencias y restricciones separadas; consulte [licencia](LICENCIA.md), [avisos](../THIRD_PARTY_NOTICES.md) y el árbol `src/display/vocoder`. No se conceden derechos de patente de AMBE/IMBE.
