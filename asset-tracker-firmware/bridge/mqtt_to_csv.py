#!/usr/bin/env python3
"""
MQTT-zu-CSV-Recorder: empfaengt Beschleunigungsdaten vom Kurs-Broker
und speichert sie als CSV auf dem Laptop.

Nutzung:
  python3 mqtt_to_csv.py                     # speichert in accel_<datum>.csv
  python3 mqtt_to_csv.py -o meine_daten.csv  # eigener Dateiname
  python3 mqtt_to_csv.py --topic NullPointerSociety/sensor/accel
"""
import argparse, csv, json, os, re, signal, sys, time
import paho.mqtt.client as mqtt

BROKER  = "sr-labor.ddns.net"
PORT    = 1889
TOPIC   = "NullPointerSociety/sensor/accel"

HERE     = os.path.dirname(os.path.abspath(__file__))
SECRETS  = os.path.join(HERE, "..", "src", "secrets.h")
CAPTURES = os.path.join(HERE, "captures")

CSV_HEADER = ["timestamp_unix", "datetime_utc", "accel_x_g", "accel_y_g", "accel_z_g", "unit", "source"]


def load_secrets():
    txt = open(SECRETS).read()
    user = re.search(r'SECRET_MQTT_USER\s+"([^"]*)"', txt)
    pw   = re.search(r'SECRET_MQTT_PASS\s+"([^"]*)"', txt)
    if not user or not pw:
        sys.exit("Konnte Zugangsdaten nicht aus secrets.h lesen.")
    return user.group(1), pw.group(1)


def ts_to_iso(ts):
    try:
        return time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime(int(ts)))
    except Exception:
        return ""


def default_filename():
    os.makedirs(CAPTURES, exist_ok=True)
    return os.path.join(CAPTURES, "accel_" + time.strftime("%Y%m%d_%H%M%S") + ".csv")


def run(outfile, topic):
    user, pw = load_secrets()

    # CSV oeffnen (neu anlegen oder anhaengen)
    file_exists = os.path.isfile(outfile)
    f = open(outfile, "a", newline="", encoding="utf-8")
    writer = csv.writer(f)
    if not file_exists:
        writer.writerow(CSV_HEADER)
        f.flush()

    count = [0]

    def on_connect(client, userdata, flags, rc, props=None):
        if rc != 0:
            sys.exit(f"Verbindung abgelehnt (rc={rc}).")
        client.subscribe(topic)
        print(f"Verbunden mit {BROKER}:{PORT}")
        print(f"Empfange: {topic}")
        print(f"Schreibe: {os.path.abspath(outfile)}")
        print("Abbrechen mit Ctrl+C\n")

    def on_message(client, userdata, msg):
        try:
            data = json.loads(msg.payload.decode())
        except json.JSONDecodeError:
            return

        unit   = data.get("unit", "g")
        source = data.get("user", "")

        # Kompaktes Batch-Format: {"user":..., "unit":..., "t0":..., "dt_ms":..., "xyz":[[x,y,z], ...]}
        if "xyz" in data:
            t0     = data.get("t0", 0)
            dt_ms  = data.get("dt_ms", 0)
            points = data["xyz"]
            for i, (x, y, z) in enumerate(points):
                ts = t0 + (i * dt_ms) // 1000
                writer.writerow([ts, ts_to_iso(ts), x, y, z, unit, source])
            f.flush()
            count[0] += len(points)
            last_ts = t0 + ((len(points) - 1) * dt_ms) // 1000 if points else t0
            print(f"  [batch +{len(points):>2} = {count[0]:>5}] {ts_to_iso(last_ts)}")
            return

        # Aelteres Batch-Format: {"user":..., "unit":..., "samples":[{"t":..., "x":..., "y":..., "z":...}, ...]}
        if "samples" in data:
            samples = data["samples"]
            for s in samples:
                ts = s.get("t", "")
                writer.writerow([ts, ts_to_iso(ts), s.get("x",""), s.get("y",""), s.get("z",""), unit, source])
            f.flush()
            count[0] += len(samples)
            last_ts = samples[-1].get("t", "") if samples else ""
            print(f"  [batch +{len(samples):>2} = {count[0]:>5}] {ts_to_iso(last_ts)}")
            return

        # Einzel-Format: Board-Firmware (accel_x/y/z) oder Serial-Bridge (x/y/z)
        x  = data.get("accel_x", data.get("x", ""))
        y  = data.get("accel_y", data.get("y", ""))
        z  = data.get("accel_z", data.get("z", ""))
        ts = data.get("timestamp", "")

        writer.writerow([ts, ts_to_iso(ts), x, y, z, unit, source])
        f.flush()

        count[0] += 1
        if count[0] % 20 == 0 or count[0] <= 5:
            print(f"  [{count[0]:>5}] {ts_to_iso(ts)}  x={x}  y={y}  z={z}")

    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
    client.username_pw_set(user, pw)
    client.on_connect = on_connect
    client.on_message = on_message

    def _stop(sig, frame):
        print(f"\nGestoppt. {count[0]} Zeilen gespeichert in: {os.path.abspath(outfile)}")
        client.loop_stop()
        f.close()
        sys.exit(0)

    signal.signal(signal.SIGINT, _stop)
    signal.signal(signal.SIGTERM, _stop)

    client.connect(BROKER, PORT, 60)
    client.loop_forever()


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description="MQTT-Daten als CSV speichern")
    ap.add_argument("-o", "--output", default=None,
                    help="Ausgabedatei (Standard: bridge/captures/accel_DATUM_UHRZEIT.csv)")
    ap.add_argument("--topic", default=TOPIC,
                    help=f"MQTT-Topic (Standard: {TOPIC})")
    args = ap.parse_args()

    outfile = args.output or default_filename()
    run(outfile, args.topic)
