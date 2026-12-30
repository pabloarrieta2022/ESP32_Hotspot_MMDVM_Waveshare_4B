<div align="center"><img src="docs/images/logos/esp32-mmdvm-hotspot.png" width="190" alt="ESP32 MMDVM Hotspot logo">

# ESP32 MMDVM Hotspot · Waveshare 4B

**Release 1.0.0 · By Pablo Arrieta © 2027**

[Install via browser](https://pabloarrieta2022.github.io/ESP32_Hotspot_MMDVM_Waveshare_4b/) · [Local installer (Windows)](https://github.com/pabloarrieta2022/ESP32_Hotspot_MMDVM_Waveshare_4b/releases/download/v1.0.0/ESP32-MMDVM-Waveshare-4B-v1.0.0-WebFlasher-Local.zip) · [Firmware](https://github.com/pabloarrieta2022/ESP32_Hotspot_MMDVM_Waveshare_4b/releases/tag/v1.0.0) · [Español](README.md)

</div>

Independent amateur-radio port of ESP32 MMDVM Hotspot by PD2EMC and PD8JO, specifically for the **Waveshare ESP32-S3-Touch-LCD-4B N16R8** (16 MiB flash, 8 MiB PSRAM). Touch and web administration, Solar Atlas, local RX and network PTT, battery/USB status, Wi-Fi, clocks, weather, native digital modes and eight voice cross modes.

![Official board photograph](docs/images/official/waveshare-4b-front.webp)

*Manufacturer photograph: [Waveshare](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4B).*

- **Fresh installation:** desktop Chrome/Edge, USB TO UART, disconnect the modem, verify model, back up existing data and use WebFlasher. It erases the entire flash. The chip/flash check cannot identify the exact LCD hardware.
- **Update existing W4B installation:** upload only the dedicated `firmware.bin` in System → Firmware, validate, activate and restart. Do not use the factory image or upstream binaries for OTA. Preserve power and wait for boot confirmation.
- **Build:** PlatformIO, `pio run -e waveshare-4b`; see [installation](docs/INSTALACION.md) for detailed commands.
- **UART:** GPIO19 RX ← modem TX, GPIO20 TX → modem RX, GND common; 3.3 V TTL. Native USB shares these pins and must not be used with the modem connected.
- **Radio Terminal:** local reception and PTT via the selected network; access from Menu → Radio Terminal; YSF DN/VW and DIRECT/Legacy selectable. Field interoperability is not guaranteed.

[Full manual (Spanish)](docs/INDEX.md) · [Hardware](docs/HARDWARE.md) · [Validation](docs/VALIDACION.md)

Adaptation: Pablo Arrieta © 2027. Original software: [PD2EMC and PD8JO](https://github.com/javastraat/esp32_mmdvm_hotspot). Original link is for attribution, not hardware-specific binaries. [LICENSE](LICENSE), [CREDITS](CREDITS.md), [third-party notices](THIRD_PARTY_NOTICES.md). Licensed amateur-radio non-commercial use only. This port is not an official release of the upstream authors or Waveshare.
