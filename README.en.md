<div align="center">

<a href="https://github.com/javastraat/esp32_mmdvm_hotspot"><img src="docs/images/logos/esp32-mmdvm-hotspot.png" width="220" alt="ESP32 MMDVM Hotspot logo"/></a>

# ESP32 MMDVM Hotspot · Waveshare 4B

**v0.12.0 Full Touch Control — Release Candidate**

**Based on [the original ESP32 MMDVM Hotspot](https://github.com/javastraat/esp32_mmdvm_hotspot) by PD2EMC and PD8JO.**  
Community hardware port by Pablo Arrieta, Rosario, Argentina.

[Español](README.md) · [Installation](docs/INSTALACION.md) · [Hardware](docs/HARDWARE.md) · [Touch administration](docs/TOUCH_ADMIN.md) · [Documentation](docs/INDEX.md)

</div>

> [!IMPORTANT]
> Unofficial, source-only release candidate. Host checks are documented; the complete ESP32-S3 target build and physical validation remain pending. No prebuilt firmware is included. For licensed amateur radio operators, non-commercial use only. See [LICENSE](LICENSE).

## Features

- MMDVM external modem via UART; inherited digital-voice protocols and eight cross-mode voice bridges, subject to modem, network and RF validation.
- 480 × 480 touch interface and integrated web administration; eight menu groups, 67 forms/actions on 66 shared routes, bounded directory search (five results per page) for reflectors, DMR masters, XLX and talkgroups. Native touch menus are available in Spanish, English and German; legacy text may remain untranslated.
- Seven world-map styles: Orbital, Atlas, Radar, Night, Minimal, Neon and Solar Atlas. Local flags, configurable home country, on-demand motion and optional Argentine licence-district highlighting (23 provinces and Buenos Aires City; approximate, not GPS).
- Idle clock and optional cached weather, optional audio and IMU, Wi-Fi scan, SoftAP QR, profiles, backup/restore, LCD lab and diagnostics.
- MQTT peer text messages with acknowledgements and optional DMR data-header monitoring; **not native RF SMS**. No GPS/APRS integration.
- Web OTA and USB programming. The touch UI does not replace file uploads, browser audio playback or every external operation; see [scope and limitations](docs/TOUCH_ADMIN.md).

![Map styles — image generated on a PC using the rendering engine](docs/images/estilos-mundo.png)

![Illustrative Solar Atlas and messaging interface](docs/images/atlas-solar-mensajes.png)

Images are rendered examples or illustrative interface designs, not photographs of a physical v0.12.0 unit.

## Supported hardware

Waveshare **ESP32-S3-Touch-LCD-4B (N16R8)**: 16 MiB flash, 8 MiB PSRAM, ST7701 RGB display, GT911 capacitive touch. Backlight active LOW. Use the **USB TO UART** connector for programming and monitoring, not native USB.

| H3 signal | Connect to modem |
|---|---|
| GPIO19 (ESP32 RX) | Modem TX, 3.3 V TTL |
| GPIO20 (ESP32 TX) | Modem RX, 3.3 V TTL |
| GND | Common GND |

Power the modem according to its documentation. Disconnect power while wiring; never apply 5 V logic to these GPIOs. See the [hardware guide](docs/HARDWARE.md) and [manufacturer's board documentation](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4B).

## Build and upload on Windows

Extract the entire source tree, open CMD next to `platformio.ini`, install Python and use:

```cmd
py -m pip install "platformio==6.1.19"
py -m platformio device list
py -m platformio run -e waveshare-4b
py -m platformio run -e waveshare-4b -t upload --upload-port COM38
py -m platformio device monitor --port COM38 --baud 115200
```

Replace COM38 with the actual port. First build downloads the pinned framework and toolchain. Back up before replacing an unknown flash layout; erase only when necessary. The [complete installation guide](docs/INSTALACION.md) covers Windows, Linux, macOS, initial setup and future OTA. For web OTA use only a validated `firmware.bin` built for this board, never the combined factory image.

Configure Wi-Fi on the touch screen or use the SoftAP QR; initial credentials are described in the installation manual and should be changed immediately. Configure your own licensed callsign, radio ID, network and permitted frequencies. Do not expose the HTTP management interface directly to the Internet.

## Release status

See [BUILD_STATUS.txt](BUILD_STATUS.txt), [testing checklist](docs/VALIDACION.md), [known issues](docs/PROBLEMAS_CONOCIDOS.md) and [release notes](RELEASE_NOTES.md). The reported vertical display noise and weather retrieval issues require physical checks. Successful host tests do not verify RF, target RAM, stability or display timing.

## Acknowledgements and license

<div align="center">
<img src="docs/images/logos/lu5fb.png" width="110" alt="Círculo de Radioaficionados LU5FB"/>
<img src="docs/images/logos/digital-voice-argentina-link.png" width="320" alt="Digital Voice Argentina Link"/>
</div>

The original authors PD2EMC and PD8JO retain their credits and [Amateur Radio Non-Commercial License](LICENSE). This is source-available software under a custom non-commercial licence, not OSI-approved open source. Retain the original licence, attribution and source availability; commercial use requires the original authors' written permission. Third-party licences remain in force. Images and logos require confirmed redistribution permissions; acknowledgements imply no endorsement.

[Credits](CREDITS.md) · [Licence review](docs/LICENCIA.md) · [Third-party notices](THIRD_PARTY_NOTICES.md) · [Contributing](CONTRIBUTING.md) · [Security](SECURITY.md)

Original project: **[javastraat/esp32_mmdvm_hotspot](https://github.com/javastraat/esp32_mmdvm_hotspot)**.
