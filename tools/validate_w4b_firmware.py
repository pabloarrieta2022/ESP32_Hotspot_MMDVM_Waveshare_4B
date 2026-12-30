#!/usr/bin/env python3
"""Offline preflight; device also uses ESP-IDF native image verification.
Compatibility marker is not a cryptographic developer signature."""
import hashlib,struct,re,sys
from pathlib import Path
BOARD=b"waveshare-4b"
def inspect(data):
    if not 1024<=len(data)<=0x600000 or data[0]!=0xE9:
        raise ValueError("Tamaño/cabecera inválida")
    if struct.unpack_from("<H",data,12)[0]!=9 or data[23]!=1 or not 1<=data[1]<=16:
        raise ValueError("Chip distinto de ESP32-S3 o sin hash")
    if data[32:36]!=b"\x32\x54\xcd\xab":
        raise ValueError("No es una aplicación (no utilice firmware.factory.bin)")
    off=24; boards=set(); checksum=0xEF
    for _ in range(data[1]):
        if off+8>len(data): raise ValueError("Segmento truncado")
        _,size=struct.unpack_from("<II",data,off);off+=8
        if size>len(data)-off: raise ValueError("Segmento truncado")
        seg=data[off:off+size];off+=size
        boards.update(re.findall(rb"MMDVM-BOARD:([a-z0-9-]{1,24});",seg))
        for b in seg: checksum^=b
    end=(off+16)//16*16
    if end+32!=len(data) or data[end-1]!=checksum or hashlib.sha256(data[:end]).digest()!=data[end:]:
        raise ValueError("Longitud, checksum o SHA256 inválido")
    if boards!={BOARD}: raise ValueError("Identificador de placa ausente o incompatible: "+str(boards))
    return True
if __name__=="__main__":
    try:
        inspect(Path(sys.argv[1]).read_bytes());print("OK: imagen íntegra, ESP32-S3, Waveshare 4B")
    except (OSError,ValueError,IndexError) as e:
        print("RECHAZADO:",e);sys.exit(1)
