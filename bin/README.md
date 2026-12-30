# Binarios Release 1.0.0
La copia que instala WebFlasher y se publica como Release está en [webflasher/firmware](../webflasher/firmware/). La aplicación OTA es `firmware.bin`; la imagen USB completa es `firmware.factory.bin`. No intercambiarlas.
Para regenerarlos después de compilar: `python tools/stage_release.py`, luego `python tools/stage_webflasher.py`. Consulte [instalación](../docs/INSTALACION.md).
