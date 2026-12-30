#!/usr/bin/env python3
"""Waveshare 4B recovery: preserve NVS, filesystem and app1. Requires esptool 5.2.0."""
import argparse
import hashlib
from pathlib import Path
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
FILES = ("firmware.bin", "boot_app0.bin", "partitions.bin")


def verify_files(path):
    manifest = {}
    for line in (path / "SHA256SUMS.txt").read_text(encoding="ascii").splitlines():
        digest, name = line.split(maxsplit=1)
        manifest[name.strip()] = digest
    for name in FILES:
        p = path / name
        if hashlib.sha256(p.read_bytes()).hexdigest() != manifest.get(name):
            raise ValueError(f"SHA256 incorrecto: {name}")
    firmware = (path / "firmware.bin").read_bytes()
    if not (1024 < len(firmware) <= 0x600000 and firmware[0] == 0xe9
            and firmware[12:14] == bytes([9,0])
            and b"MMDVM-BOARD:waveshare-4b;" in firmware
            and b"1.0.0_RELEASE1" in firmware):
        raise ValueError("No es la aplicacion 4B esperada")
    boot = (path / "boot_app0.bin").read_bytes()
    table = (path / "partitions.bin").read_bytes()
    if len(table) != 3072 or len(boot) != 8192:
        raise ValueError("Tamano inesperado de metadatos")
    return table.ljust(4096, bytes([255]))


def esptool(port, baud, *args):
    subprocess.run([sys.executable, "-m", "esptool", "--chip", "esp32s3",
                    "--port", port, "--baud", str(baud),
                    "--after", "no-reset", *map(str, args)], check=True)


def recover(port, baud, path=HERE):
    expected = verify_files(path)
    with tempfile.TemporaryDirectory() as tmp:
        actual = Path(tmp) / "flash-partitions.bin"
        print("1/3: Verificando tabla de particiones de tu ESP32 (solo lectura).", flush=True)
        esptool(port, baud, "read-flash", "0x8000", "0x1000", actual)
        if actual.read_bytes() != expected:
            raise ValueError("Tabla distinta a la 4B esperada. ABORTADO sin escribir.")
    print("2/3: Grabando y verificando app0 en 0x20000 (app1 y NVS intactas).", flush=True)
    esptool(port, baud, "write-flash", "0x20000", path / "firmware.bin")
    print("3/3: Restaurando selector OTA en 0x1e000 (solo otadata).", flush=True)
    esptool(port, baud, "write-flash", "0x1e000", path / "boot_app0.bin")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--port", help="Puerto USB-UART, ej. COM5")
    p.add_argument("--baud", type=int, choices=(115200, 230400, 460800), default=460800)
    args = p.parse_args()
    print("SOLO para ESP32-S3-Touch-LCD-4B con tabla de particiones Waveshare 4B.")
    print("Sobrescribe app0 y metadatos OTA. Conserva app1, NVS, Wi-Fi y archivos.")
    print("No desconectes el equipo. Cierra VS Code/monitor serie. Si es posible, respalda la configuracion.")
    port = args.port or input("Puerto USB-UART (ej. COM5): ").strip()
    if not port or input("Confirma placa 4B y recuperacion escribiendo SI: ").strip().upper() != "SI":
        print("Cancelado sin escribir.")
        return 1
    try:
        recover(port, args.baud)
    except (OSError, KeyError, ValueError, subprocess.CalledProcessError) as e:
        print(f"RECUPERACION INTERRUMPIDA: {e}", file=sys.stderr)
        print("No borres flash. Revisa puerto/alimentacion y modo BOOT; si la escritura empezo, repite recuperacion USB.", file=sys.stderr)
        return 2
    print("Grabacion terminada. Suelta BOOT y pulsa RESET; verifica version y configuracion.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
