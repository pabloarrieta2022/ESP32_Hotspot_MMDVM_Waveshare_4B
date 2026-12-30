import importlib.util,json,unittest
from unittest.mock import patch
from pathlib import Path
p=Path(__file__).resolve().parents[1]/'extras/weather-relay/push_to_hotspot.py'
spec=importlib.util.spec_from_file_location("push",p);m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
class R:
 status=200
 def __enter__(self):return self
 def __exit__(self,*a):pass
 def read(self,n):return json.dumps({"current":{"temperature_2m":20,"apparent_temperature":19,"relative_humidity_2m":63,"wind_speed_10m":12,"weather_code":1,"is_day":1}}).encode()
with patch.object(m.urllib.request,"urlopen",side_effect=[R(),R()]) as u:
 assert m.run_once("http://192.168.1.8","admin","example-password",0,-32.95,-60.67)
 req=u.call_args_list[1].args[0]
 assert req.full_url=="http://192.168.1.8/api/w4b-weather"
 assert json.loads(req.data)=={"city":0,"temp":20,"apparent":19,"humidity":63,"wind":12,"code":1,"day":1}
 assert req.get_header("Authorization").startswith("Basic ")
for url in ("http://8.8.8.8","https://192.168.1.8","http://192.168.1.8/a"):
 try:m.run_once(url,"admin","example-password",0,0,0)
 except ValueError:pass
 else:raise AssertionError(url)
print("PASS: LAN push payload, Basic auth and private IP restriction (mock HTTP)")
