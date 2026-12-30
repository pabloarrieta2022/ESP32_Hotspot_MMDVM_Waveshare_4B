"""Offline preflight against real binary and constructed negatives.
Not an ESP32 physical flash test."""
import sys,hashlib,struct
from pathlib import Path
root=Path(__file__).resolve().parents[1];sys.path.insert(0,str(root/"tools"))
from validate_w4b_firmware import inspect
data=(root/"bin/firmware.bin").read_bytes()
assert inspect(data)
def rehash(d):
    p=24;c=0xef
    for _ in range(d[1]):
        _,n=struct.unpack_from("<II",d,p);p+=8
        for x in d[p:p+n]: c^=x
        p+=n
    end=(p+16)//16*16
    d[end-1]=c;d[end:]=hashlib.sha256(d[:end]).digest()
    return bytes(d)
wrong=bytearray(data.replace(b"MMDVM-BOARD:waveshare-4b;",b"MMDVM-BOARD:otherboard-x;"))
assert len(wrong)==len(data)
nomarker=bytearray(data.replace(b"MMDVM-BOARD:waveshare-4b;",b"XMDVM-BOARD:waveshare-4b;"))
wrongchip=bytearray(data);wrongchip[12]=0
corrupt=bytearray(data);corrupt[128]^=1
cases={"wrong board valid hash":rehash(wrong),"no board valid hash":rehash(nomarker),"wrong chip valid hash":rehash(wrongchip),"corrupt":corrupt,"truncated":data[:-33],"appended marker":data+b"MMDVM-BOARD:waveshare-4b;","factory image":(root/"bin/firmware.factory.bin").read_bytes()}
for name,b in cases.items():
 try: inspect(b)
 except ValueError: print("REJECT:",name)
 else: raise AssertionError("accepted "+name)
guard=(root/"src/system/w4b_ota.cpp").read_text();web=(root/"src/web/handlers/web_handlers_ota.cpp").read_text();native=(root/"src/system/w4b_arduinoota_protocol.cpp").read_text()
assert guard.count("esp_ota_set_boot_partition(")==2
assert "esp_image_verify(ESP_IMAGE_VERIFY,&pos,&meta)" in guard.split("bool selectPrevious")[1]
assert "fwBoardCheckResult(scanner)" in guard.split("bool selectPrevious")[1]
assert guard.index("esp_ota_end(handle)")<guard.index("esp_ota_set_boot_partition(")
assert "w4bFirmwareAuthorized(server)" in web and "W4BOta::finish(W4BOta::Web" in web and "W4BOta::activate(W4BOta::Web" in web
assert "W4BOta::finish(W4BOta::Arduino" in native and "W4BOta::activate(W4BOta::Arduino" in native and "_updater->end(" not in native
print("PASS: image integrity/compatibility cases and activation guards (host)")
