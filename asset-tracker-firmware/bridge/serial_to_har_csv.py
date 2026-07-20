#!/usr/bin/env python3
"""
Liest rohe x,y,z-Werte vom Board ueber USB (gleiche Zeilen wie serial_to_mqtt.py
erwartet) und schreibt daraus gleichzeitig ZWEI CSV-Dateien:

  1. accel_DATUM_UHRZEIT.csv       - jede einzelne Messung, gleiches Format
                                      wie mqtt_to_csv.py (timestamp, x, y, z, ...)
  2. har_features_DATUM_UHRZEIT.csv - Zeitfenster-Features (mean/std/min/max),
                                      gleiches Format wie die Handy-App
                                      (har_features.csv) - nur ohne die
                                      gyro_*-Spalten, weil das Board (BMA456)
                                      kein Gyroskop hat, nur einen
                                      Beschleunigungssensor.

Beide Dateien landen in bridge/captures/ und teilen sich den gleichen
Zeitstempel im Dateinamen, damit sie als ein Aufnahme-Lauf erkennbar sind.

Nutzung:
  python3 serial_to_har_csv.py                    # 3.4s-Fenster, Board automatisch finden
  python3 serial_to_har_csv.py --port /dev/ttyACM0
  python3 serial_to_har_csv.py --window 3.4
"""
import argparse, csv, glob, os, statistics, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
CAPTURES = os.path.join(HERE, "captures")

RAW_HEADER = ["timestamp_unix", "datetime_utc", "accel_x_g", "accel_y_g", "accel_z_g", "unit", "source"]

HAR_HEADER = [
    "timestamp",
    "acc_x_mean", "acc_x_std", "acc_x_min", "acc_x_max",
    "acc_y_mean", "acc_y_std", "acc_y_min", "acc_y_max",
    "acc_z_mean", "acc_z_std", "acc_z_min", "acc_z_max",
    "label",
]


def session_filenames():
    os.makedirs(CAPTURES, exist_ok=True)
    stamp = time.strftime("%Y%m%d_%H%M%S")
    raw = os.path.join(CAPTURES, "accel_" + stamp + ".csv")
    har = os.path.join(CAPTURES, "har_features_" + stamp + ".csv")
    return raw, har


def features(values):
    return [statistics.mean(values), statistics.pstdev(values), min(values), max(values)]


def ts_to_iso(ts):
    return time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime(ts))


def find_port():
    cands = sorted(glob.glob("/dev/ttyACM*") + glob.glob("/dev/ttyUSB*"))
    if not cands:
        sys.exit("Kein serieller Port gefunden (Board angeschlossen?).")
    return cands[0]


def main():
    ap = argparse.ArgumentParser(description="USB-Rohdaten gleichzeitig als Rohwerte- und HAR-Feature-CSV speichern")
    ap.add_argument("--port", help="serieller Port, z.B. /dev/ttyACM0 (Standard: automatisch suchen)")
    ap.add_argument("--window", type=float, default=3.4,
                    help="Fensterlaenge in Sekunden fuer die Feature-Datei (Standard: 3.4, wie die Handy-App)")
    args = ap.parse_args()

    import serial
    port = args.port or find_port()
    raw_file, har_file = session_filenames()

    print(f"Serial: {port} @115200   Fenster: {args.window}s")
    print(f"Rohwerte : {raw_file}")
    print(f"Features : {har_file}")
    print("Abbrechen mit Ctrl+C\n")

    ser = serial.Serial(port, 115200, timeout=2)
    raw_f = open(raw_file, "a", newline="", encoding="utf-8")
    har_f = open(har_file, "a", newline="", encoding="utf-8")
    raw_writer = csv.writer(raw_f)
    har_writer = csv.writer(har_f)
    raw_writer.writerow(RAW_HEADER); raw_f.flush()
    har_writer.writerow(HAR_HEADER); har_f.flush()

    xs, ys, zs = [], [], []
    window_start = time.time()
    windows_written = 0
    samples_written = 0

    try:
        while True:
            line = ser.readline().decode(errors="ignore").strip()
            if not line or line[0].isalpha() or line.startswith("#"):
                continue  # Header-/Status-Zeilen vom Board ueberspringen
            parts = line.split(",")
            if len(parts) < 4:
                continue
            try:
                x, y, z = float(parts[1]), float(parts[2]), float(parts[3])
            except ValueError:
                continue

            now = time.time()
            raw_writer.writerow([int(now), ts_to_iso(now), x, y, z, "g", "NullPointerSociety"])
            raw_f.flush()
            samples_written += 1

            xs.append(x); ys.append(y); zs.append(z)
            if xs and now - window_start >= args.window:
                ts_ms = int(window_start * 1000)
                har_writer.writerow([ts_ms] + features(xs) + features(ys) + features(zs) + [""])
                har_f.flush()
                windows_written += 1
                print(f"  [{windows_written}] {len(xs)} Samples -> Fenster geschrieben (gesamt {samples_written} Rohwerte)")
                xs, ys, zs = [], [], []
                window_start = now
    except KeyboardInterrupt:
        print(f"\nGestoppt. {samples_written} Rohwerte in {raw_file}, {windows_written} Fenster in {har_file}.")
    finally:
        ser.close()
        raw_f.close()
        har_f.close()


if __name__ == "__main__":
    main()
