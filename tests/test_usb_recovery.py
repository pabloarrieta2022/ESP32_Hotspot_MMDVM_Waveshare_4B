"""Exercise real recovery control flow without any access to serial hardware."""
import hashlib, importlib.util, shutil, tempfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location("recovery",root/"tools/usb_recovery/recuperar_ota.py")
module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
with tempfile.TemporaryDirectory() as d:
 path=Path(d)
 for n in module.FILES:shutil.copyfile(root/"bin"/n,path/n)
 (path/"SHA256SUMS.txt").write_text("".join(hashlib.sha256((path/n).read_bytes()).hexdigest()+"  "+n+"\n" for n in module.FILES))
 expected=module.verify_files(path)
 calls=[];match=False
 def mock(port,baud,*args):
  assert port=="COM5" and baud==115200
  calls.append(args)
  if args[0]=="read-flash":args[3].write_bytes(expected if match else bytes(4096))
 module.esptool=mock
 try:module.recover("COM5",115200,path);raise AssertionError("wrong layout accepted")
 except ValueError:pass
 assert len(calls)==1 and calls[0][:3]==("read-flash","0x8000","0x1000")
 match=True;calls.clear();module.recover("COM5",115200,path)
 assert [a[:2] for a in calls]==[("read-flash","0x8000"),("write-flash","0x20000"),("write-flash","0x1e000")]
 assert (path/"firmware.bin").stat().st_size<=0x600000
 assert (path/"boot_app0.bin").stat().st_size==0x2000
 calls.clear()
 with (path/"firmware.bin").open("ab") as f:f.write(b"x")
 try:module.recover("COM5",115200,path);raise AssertionError("corrupt package accepted")
 except ValueError:pass
 assert not calls
 print("PASS: USB recovery rejects corrupt package and mismatched table before writes; app0 then otadata only")
