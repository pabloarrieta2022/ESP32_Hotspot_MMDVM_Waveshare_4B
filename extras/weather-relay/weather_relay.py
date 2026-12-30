"""Optional private-LAN bridge: TLS is performed on a server, not the ESP32.
Expose exclusively on the trusted LAN. No user data or arbitrary destination URLs.
"""
import json, math, time, threading, urllib.parse, urllib.request
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from collections import OrderedDict
FIELDS="temperature_2m,apparent_temperature,relative_humidity_2m,wind_speed_10m,weather_code,is_day"
CACHE=OrderedDict()
LOCK=threading.Lock()
SLOTS=threading.BoundedSemaphore(4)
class Handler(BaseHTTPRequestHandler):
    def send_json(self, status, data):
        body=json.dumps(data,separators=(",",":"),allow_nan=False).encode()
        self.send_response(status); self.send_header("Content-Type","application/json"); self.send_header("Content-Length",str(len(body))); self.end_headers(); self.wfile.write(body)
    def do_GET(self):
        u=urllib.parse.urlsplit(self.path)
        if u.path=="/health": return self.send_json(200,{"status":"ok"})
        if u.path!="/weather": return self.send_json(404,{"error":"not found"})
        try:
            q=urllib.parse.parse_qs(u.query,max_num_fields=4)
            lat,lon=round(float(q["latitude"][0]),2),round(float(q["longitude"][0]),2)
            if not math.isfinite(lat) or not math.isfinite(lon) or not (-90<=lat<=90 and -180<=lon<=180):raise ValueError()
        except (ValueError,KeyError,IndexError): return self.send_json(400,{"error":"invalid coordinates"})
        key=(lat,lon)
        with LOCK:
            cached=CACHE.get(key)
            if cached and time.monotonic()-cached[0]<900:
                return self.send_json(200,cached[1])
        if not SLOTS.acquire(False):return self.send_json(503,{"error":"busy"})
        try:
            url="https://api.open-meteo.com/v1/forecast?"+urllib.parse.urlencode({"latitude":lat,"longitude":lon,"current":FIELDS})
            with urllib.request.urlopen(url,timeout=12) as r:
                raw=r.read(8193)
            if len(raw)>8192:raise ValueError("oversized")
            current=json.loads(raw)["current"]
            data={"current":{field:current[field] for field in FIELDS.split(",")}}
            if len(json.dumps(data).encode())>4096:raise ValueError("oversized")
            with LOCK:
                CACHE[key]=(time.monotonic(),data)
                while len(CACHE)>64:CACHE.popitem(last=False)
            return self.send_json(200,data)
        except Exception:
            return self.send_json(502,{"error":"weather provider unavailable"})
        finally:SLOTS.release()
if __name__=="__main__":
    print("Weather relay LAN :8088",flush=True)
    ThreadingHTTPServer(("0.0.0.0",8088),Handler).serve_forever()
