from pathlib import Path
import re,json,csv
root=Path(__file__).resolve().parents[1]
def read(p): return (root/p).read_text()
ino=read("esp32_mmdvm_hotspot.ino")
keys=re.findall(r'^  "([^"]+)",$',read("src/boards/waveshare_locked_keys.h"),re.M)
for key in keys:
    assert not re.search(r'preferences\.(?:get|put)\w+\("'+key+r'"',ino), key
    assert not re.search(r'nvsPutString\("'+key+r'"',ino),key
assert "preferences.remove(key)" in ino
assert "enforceWaveshareHardware();" in ino
assert "initWaveshareDisplay();" in ino
assert ino.index("nvsCleanStartIfRequested();") < ino.index("  loadSettings();")
assert "factoryResetMarker = FACTORY_RESET_MAGIC;" in read("src/web/handlers/web_handlers_admin.cpp")
assert "waveshareLockedKey(key)" in read("src/web/handlers/web_handlers_config.cpp")
assert "waveshareLockedKey(p.key)" in read("src/web/handlers/web_handlers_nvs.cpp")
assert "if (!anySaved)" in read("src/system/system_wifi.cpp")
assert 'MARKER_TEXT_("waveshare-4b")' in read("src/system/fw_board_check.cpp")
assert "no Waveshare 4B board marker - rejected" in read("src/system/fw_board_check.cpp")
assert read("platformio.ini").count("[env:")==1
assert "ARDUINO_USB_CDC_ON_BOOT=0" in read("boards/waveshare_4b.json")
parts=[]
for line in read("boards/waveshare_4b_16MB.csv").splitlines():
    if line.strip() and not line.lstrip().startswith("#"):
        fields=[x.strip() for x in line.split(",")]
        parts.append((fields[0],int(fields[3],16),int(fields[4],16)))
assert all(a[1]+a[2]<=b[1] for a,b in zip(parts,parts[1:]))
assert parts[-1][1]+parts[-1][2]==0x1000000
assert dict((n,o) for n,o,z in parts)["otadata"]==0x1e000
assert dict((n,z) for n,o,z in parts)["app0"]==0x600000
print(f"PASS: {len(keys)} fixed keys, native profile, factory AP, marker and partition map")
