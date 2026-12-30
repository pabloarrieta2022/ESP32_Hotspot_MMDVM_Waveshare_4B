"""Actual LAN endpoint exercised using fake upstream TLS response (no internet needed)."""
import importlib.util,json,http.client,threading
from pathlib import Path
p=Path(__file__).resolve().parents[1]/"extras/weather-relay/weather_relay.py"
spec=importlib.util.spec_from_file_location("relay",p);m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
upstream=[]
class R:
 def __enter__(self):return self
 def __exit__(self,*x):pass
 def read(self,n):return json.dumps({"current":{"temperature_2m":24.5,"apparent_temperature":26.0,"relative_humidity_2m":56,"wind_speed_10m":12,"weather_code":1,"is_day":1}}).encode()
def fake(url,timeout):
 assert url.startswith("https://api.open-meteo.com/v1/forecast?");upstream.append(url);return R()
m.urllib.request.urlopen=fake
server=m.ThreadingHTTPServer(("127.0.0.1",0),m.Handler)
threading.Thread(target=server.serve_forever,daemon=True).start()
def get(path):
 conn=http.client.HTTPConnection("127.0.0.1",server.server_address[1],timeout=2);conn.request("GET",path)
 r=conn.getresponse();status=r.status;body=json.loads(r.read());conn.close();return status,body
try:
 assert get("/health")== (200,{"status":"ok"})
 assert get("/weather?latitude=999&longitude=2")[0]==400
 assert get("/weather?latitude=-32.95&longitude=-60.67")[1]["current"]["temperature_2m"]==24.5
 assert get("/weather?latitude=-32.95&longitude=-60.67")[0]==200 and len(upstream)==1
 assert get("/other")[0]==404
 print("PASS: relay endpoint, coordinate validation, fixed HTTPS upstream and cache (mock upstream)")
finally:server.shutdown();server.server_close()
