"""Push current weather to the Waveshare's authenticated HTTP endpoint, optional LAN companion.
Credentials through environment (private LAN only). Uses TLS for the Open-Meteo connection.
"""
import os, json, math, time, base64, urllib.request, urllib.parse, ipaddress
def run_once(host, username, password, city, lat, lon):
    u=urllib.parse.urlsplit(host)
    if u.scheme!="http" or u.path not in ("","/") or u.query or u.fragment or u.username or not u.hostname:
        raise ValueError("HOTSPOT_URL must be http://private-ip[:port]")
    ip=ipaddress.ip_address(u.hostname)
    if ip.version!=4 or not any(ip in ipaddress.ip_network(n) for n in ("10.0.0.0/8","172.16.0.0/12","192.168.0.0/16")):
        raise ValueError("private LAN only")
    if not -90<=lat<=90 or not -180<=lon<=180 or not 0<=city<=17 or not username or not password:
        raise ValueError("invalid settings")
    if password=="pi-star":raise ValueError("change the hotspot default web password first")
    keys={"temp":"temperature_2m","apparent":"apparent_temperature","humidity":"relative_humidity_2m","wind":"wind_speed_10m","code":"weather_code","day":"is_day"}
    api="https://api.open-meteo.com/v1/forecast?"+urllib.parse.urlencode({"latitude":lat,"longitude":lon,"current":",".join(keys.values())})
    with urllib.request.urlopen(api,timeout=15) as r:
        c=json.loads(r.read(8192))["current"]
    payload={"city":city,**{k:c[v] for k,v in keys.items()}}
    body=json.dumps(payload,allow_nan=False).encode()
    auth=base64.b64encode(f"{username}:{password}".encode()).decode()
    req=urllib.request.Request(host.rstrip("/")+"/api/w4b-weather",data=body,headers={"Content-Type":"application/json","Authorization":"Basic "+auth},method="POST")
    with urllib.request.urlopen(req,timeout=10) as r:
        if r.status!=200:raise RuntimeError("push refused")
    return True
if __name__=="__main__":
    args=(os.environ["HOTSPOT_URL"],os.environ.get("HOTSPOT_USER","admin"),os.environ["HOTSPOT_PASSWORD"],int(os.environ.get("HOTSPOT_CITY","0")),float(os.environ.get("LATITUDE","-32.95")),float(os.environ.get("LONGITUDE","-60.67")))
    while True:
        try:run_once(*args);print("Weather push OK",flush=True)
        except Exception as e:print("Weather push failed:",type(e).__name__,flush=True)
        time.sleep(900)
