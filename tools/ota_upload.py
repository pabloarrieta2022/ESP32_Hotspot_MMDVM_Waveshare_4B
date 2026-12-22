#!/usr/bin/env python3
"""Use the actual ESP32 Arduino core 3.3.8 espota tool; no password in shell arguments."""
import sys,os,getpass,importlib.util,ipaddress
from pathlib import Path
from validate_w4b_firmware import inspect
root=Path(__file__).resolve().parents[1]
def main():
    binpath=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else root/"bin/firmware.bin"
    try: inspect(binpath.read_bytes())
    except (OSError,ValueError) as e: print("RECHAZADO:",e);return 1
    base=Path(os.environ.get("PLATFORMIO_CORE_DIR",str(Path.home()/".platformio")))
    candidates=[base/"packages/framework-arduinoespressif32/tools/espota.py"]
    if os.environ.get("LOCALAPPDATA"):
        candidates += [Path(os.environ["LOCALAPPDATA"])/"Arduino15/packages/esp32/hardware/esp32/3.3.8/tools/espota.py"]
    candidates += [Path.home()/".arduino15/packages/esp32/hardware/esp32/3.3.8/tools/espota.py"]
    script=next((p for p in candidates if p.is_file() and "pbkdf2_hmac" in p.read_text(encoding="utf-8")),None)
    if script is None:
        print("Instale el core ESP32 3.3.8/PlatformIO del proyecto, o use OTA web sin instalar herramientas.")
        return 1
    try: ip=str(ipaddress.IPv4Address(input("IP local de Waveshare 4B: ").strip()))
    except ValueError: print("IP invalida");return 1
    password=getpass.getpass("Clave ArduinoOTA configurada en Firmware: ")
    if len(password)<12: print("Clave OTA demasiado corta");return 1
    print("Imagen compatible. Compruebe que la radio este inactiva y no desconecte la placa.")
    if input("Escriba ACTUALIZAR para continuar: ").strip()!="ACTUALIZAR":return 1
    spec=importlib.util.spec_from_file_location("w4b_espota",script)
    module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
    return module.main(["-i",ip,"-p","3232","-a",password,"-f",str(binpath),"-r"])
if __name__=="__main__":sys.exit(main())
