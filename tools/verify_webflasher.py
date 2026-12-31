#!/usr/bin/env python3
"""Verify that Pages and release artifacts are identical and board-restricted."""
from pathlib import Path
import hashlib, json
from validate_w4b_firmware import inspect
root=Path(__file__).resolve().parents[1]
d=root/'webflasher/firmware'
m=json.loads((d/'manifest.json').read_text())
assert m['version']=='1.0.0' and m['board']=='waveshare-4b' and m['offset']==0
for line in (d/'SHA256SUMS.txt').read_text().splitlines():
    sha,name=line.split()
    assert hashlib.sha256((d/name).read_bytes()).hexdigest()==sha,name
f=(d/'firmware.factory.bin').read_bytes()
a=(d/'firmware.bin').read_bytes()
inspect(a)
assert b'20261230_W4B_1.0.0_RELEASE1' in a
assert len(f)==m['size']==0x20000+len(a)
assert hashlib.sha256(f).hexdigest()==m['sha256']
for file,offset in [('bootloader.bin',0),('partitions.bin',0x8000),('boot_app0.bin',0x1e000),('firmware.bin',0x20000)]:
    b=(d/file).read_bytes()
    assert f[offset:offset+len(b)]==b,file
assert len(a)<=0x600000
print('PASS: published app/factory, offsets, board marker, version and SHA-256')

pages=root/'docs'
pm=json.loads((pages/'manifest.json').read_text())
assert pm['version']=='v1.0.0'
assert pm['builds']==[{'chipFamily':'ESP32-S3','parts':[{'path':'firmware/firmware.factory.bin?v=v1.0.0','offset':0}]}]
assert (pages/'.nojekyll').is_file() and (pages/'vendor/install-button.js').is_file()
assert 'manifest="./manifest.json?v=v1.0.0"' in (pages/'index.html').read_text()
assert m['sha256'] in (pages/'install.js').read_text()
for path in d.iterdir():
    if path.is_file():assert (pages/'firmware'/path.name).read_bytes()==path.read_bytes(),path.name
print('PASS: static docs Pages installer, exact ESP Web Tools manifest, same immutable firmware')
