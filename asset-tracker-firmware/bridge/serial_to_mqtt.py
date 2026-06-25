#!/usr/bin/env python3
"""
Serial-zu-MQTT-Bridge (Laptop als Gateway, da das Board keine SIM hat).

Liest CSV-Zeilen vom Board ueber USB (Format: <zeit>,<x>,<y>,<z>) und
published sie als JSON an den Kurs-Broker. So landen die Daten am Server,
auch ohne Mobilfunk im Board.

Zugangsdaten kommen aus ../src/secrets.h (gitignored) -> kein Passwort im Code.

Nutzung:
  python3 serial_to_mqtt.py            # Bridge (Board muss per USB dran sein)
  python3 serial_to_mqtt.py --test     # nur Broker testen (ohne Board)
  python3 serial_to_mqtt.py --port /dev/ttyACM0
"""
import argparse, glob, json, os, re, sys, time
import paho.mqtt.client as mqtt

BROKER = "sr-labor.ddns.net"
PORT   = 1889
TOPIC  = "NullPointerSociety/sensor/accel"

HERE = os.path.dirname(os.path.abspath(__file__))
SECRETS = os.path.join(HERE, "..", "src", "secrets.h")

def load_secrets():
    txt = open(SECRETS).read()
    user = re.search(r'SECRET_MQTT_USER\s+"([^"]*)"', txt)
    pw   = re.search(r'SECRET_MQTT_PASS\s+"([^"]*)"', txt)
    if not user or not pw:
        sys.exit("Konnte Zugangsdaten nicht aus secrets.h lesen.")
    return user.group(1), pw.group(1)

def make_client(user, pw):
    c = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
    c.username_pw_set(user, pw)
    c.connect(BROKER, PORT, 60)
    return c

def test_mode(user, pw):
    got = []
    def on_connect(c, u, f, rc, props=None):
        print("Verbunden, rc =", rc); c.subscribe("NullPointerSociety/#")
    def on_message(c, u, msg):
        got.append(msg); print("EMPFANGEN:", msg.topic, msg.payload.decode())
    c = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
    c.username_pw_set(user, pw)
    c.on_connect, c.on_message = on_connect, on_message
    c.connect(BROKER, PORT, 60); c.loop_start()
    time.sleep(1.5)
    payload = json.dumps({"user": user, "topic": "sensor/accel",
                          "x": 0.01, "y": 0.02, "z": 0.99, "unit": "g",
                          "timestamp": int(time.time())})
    print("SENDE Test:", TOPIC, payload)
    c.publish(TOPIC, payload, qos=1)
    time.sleep(2); c.loop_stop()
    print("=> OK: Broker funktioniert, %d Nachricht(en) zurueck." % len(got)
          if got else "=> Keine Nachricht empfangen (aber evtl. trotzdem published).")

def bridge_mode(user, pw, port):
    import serial
    if not port:
        cands = sorted(glob.glob("/dev/ttyACM*") + glob.glob("/dev/ttyUSB*"))
        if not cands: sys.exit("Kein serieller Port gefunden (Board angeschlossen?).")
        port = cands[0]
    print(f"Serial: {port} @115200   Broker: {BROKER}:{PORT}   Topic: {TOPIC}")
    c = make_client(user, pw); c.loop_start()
    ser = serial.Serial(port, 115200, timeout=2)
    n = 0
    try:
        while True:
            line = ser.readline().decode(errors="ignore").strip()
            if not line or line[0].isalpha() or line.startswith("#"):
                continue  # Header / Kommentar / Status ueberspringen
            parts = line.split(",")
            if len(parts) < 4: continue
            try:
                t, x, y, z = parts[0], float(parts[1]), float(parts[2]), float(parts[3])
            except ValueError:
                continue
            payload = json.dumps({"user": user, "topic": "sensor/accel",
                                  "x": x, "y": y, "z": z, "unit": "g",
                                  "timestamp": int(time.time())})
            c.publish(TOPIC, payload, qos=0)
            n += 1
            if n % 25 == 0: print(f"  {n} Nachrichten gesendet... letzte: {x:.3f},{y:.3f},{z:.3f}")
    except KeyboardInterrupt:
        print(f"\nGestoppt. {n} Nachrichten gesendet.")
    finally:
        ser.close(); c.loop_stop()

if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--test", action="store_true", help="nur Broker testen (ohne Board)")
    ap.add_argument("--port", help="serieller Port, z.B. /dev/ttyACM0")
    a = ap.parse_args()
    u, p = load_secrets()
    (test_mode(u, p) if a.test else bridge_mode(u, p, a.port))
