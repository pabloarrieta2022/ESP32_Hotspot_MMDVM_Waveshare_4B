#!/usr/bin/env python3
"""Peer for testing W4B 0.10.0 messaging on a trusted LAN. No DMR injection."""
import argparse, getpass, re, secrets, threading
from collections import deque
import paho.mqtt.client as mqtt

name_re = re.compile(r"[A-Za-z0-9_-]{1,16}\Z")
def name(value):
    if not name_re.fullmatch(value):
        raise argparse.ArgumentTypeError("Use 1-16 ASCII letters, digits, underscore or dash")
    return value

def valid_text(value):
    return 1 <= len(value) <= 120 and all(32 <= ord(c) <= 126 for c in value)

p = argparse.ArgumentParser(description=__doc__)
p.add_argument("--broker", required=True)
p.add_argument("--port", type=int, default=1883)
p.add_argument("--group", type=name, default="local")
p.add_argument("--node", type=name, default="PC-TEST")
p.add_argument("--user")
p.add_argument("--to", type=name)
p.add_argument("--text")
a = p.parse_args()
if bool(a.to) != bool(a.text) or (a.text and not valid_text(a.text)) or a.to == a.node:
    p.error("--to and --text must be used together; distinct node and printable ASCII text 1-120")
prefix = f"w4b/msg/v1/{a.group}/"
mid = f"{secrets.randbelow(0xffffffff)+1:08x}"
seen = deque(maxlen=32)
connected = threading.Event()
sent = False

def on_connect(client, userdata, flags, reason_code, properties=None):
    if reason_code == 0:
        client.subscribe(prefix+a.node)
        print("Suscrito a", prefix+a.node, flush=True)
    else:
        print("Error MQTT:", reason_code, flush=True)

def on_subscribe(client, userdata, mid_sub, granted, properties=None):
    global sent
    if any(getattr(q, "value", q) >= 128 for q in granted):
        print("Broker rechazo la suscripcion", flush=True)
        return
    connected.set()
    if a.to and not sent:
        sent = True
        client.publish(prefix+a.to, f"M1|{a.node}|{mid}|{a.text}", qos=0, retain=False)
        print("Publicado, esperando acuse de nodo", flush=True)

def on_message(client, userdata, msg):
    if msg.topic != prefix+a.node or msg.retain or len(msg.payload) >= 160:
        return
    try:
        fields = msg.payload.decode("ascii").split("|", 3)
    except UnicodeError:
        return
    if len(fields) < 3:
        return
    kind, sender, ident = fields[:3]
    if not name_re.fullmatch(sender) or sender == a.node or not re.fullmatch(r"[0-9a-fA-F]{8}", ident) or int(ident,16)==0:
        return
    if kind == "A1" and len(fields)==3 and sender==a.to and ident.lower()==mid:
        print(f"Acuse recibido de {sender} (no lectura humana/RF)", flush=True)
    elif kind == "M1" and len(fields)==4 and valid_text(fields[3]):
        key = sender, ident.lower()
        if key not in seen:
            print(f"{sender}: {fields[3]}", flush=True)
            seen.append(key)
        client.publish(prefix+sender, f"A1|{a.node}|{ident}", qos=0, retain=False)

try:
    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id="w4b-peer-"+a.node)
except AttributeError:
    client = mqtt.Client(client_id="w4b-peer-"+a.node)
if a.user:
    client.username_pw_set(a.user, getpass.getpass("Clave MQTT: "))
client.on_connect, client.on_subscribe, client.on_message = on_connect, on_subscribe, on_message
client.connect(a.broker,a.port,60)
try:
    client.loop_forever()
except KeyboardInterrupt:
    client.disconnect()
