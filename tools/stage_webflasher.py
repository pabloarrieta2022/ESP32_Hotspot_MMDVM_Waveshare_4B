#!/usr/bin/env python3
"""Stage the verified W4B factory and OTA binaries for the release and Pages."""
from pathlib import Path
import hashlib, json, shutil
root=Path(__file__).resolve().parents[1]
out=root/'webflasher/firmware'
out.mkdir(parents=True,exist_ok=True)
for name in ('bootloader.bin','partitions.bin','boot_app0.bin','firmware.bin','firmware.factory.bin','SHA256SUMS.txt'):
    shutil.copyfile(root/'bin'/name,out/name)
factory=(out/'firmware.factory.bin').read_bytes()
manifest={'version':'1.0.0','board':'waveshare-4b','offset':0,'size':len(factory),'sha256':hashlib.sha256(factory).hexdigest()}
(out/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
print(manifest)

# Keep the branch-published Pages copy synchronized with the verified WebFlasher.
import subprocess, sys
subprocess.run([sys.executable, str(root/'tools/sync_pages.py')], check=True)
