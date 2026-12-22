# Firmware v0.12.0
This source-only candidate does not contain a firmware binary. Build using:
```cmd
py -m pip install platformio
py -m platformio run -e waveshare-4b
```
Output: `.pio/build/waveshare-4b/firmware.bin`.
Do not substitute a v0.10.2 binary for v0.12.0. Use USB-UART for first test and keep the previous firmware / configuration backup for rollback.
