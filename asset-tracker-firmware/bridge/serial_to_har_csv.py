#!/usr/bin/env python3
"""
Liest rohe x,y,z-Werte vom Board ueber USB (gleiche Zeilen wie serial_to_mqtt.py
erwartet) und baut daraus Zeitfenster-Features im gleichen CSV-Format wie die
Handy-App (har_features.csv) - nur ohne die gyro_*-Spalten, weil das Board
(BMA456) kein Gyroskop hat, nur einen Beschleunigungssensor.

Nutzung:
  python3 serial_to_har_csv.py                    # 3.4s-Fenster, Board automatisch finden
  python3 serial_to_har_csv.py --port /dev/ttyACM0
  python3 serial_to_har_csv.py --window 3.4 -o meine_features.csv
"""
import argparse, csv, glob, os, statistics, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
CAPTURES = os.path.join(HERE, "captures")

CSV_HEADER = [
    "timestamp",
    "acc_x_mean", "acc_x_std", "acc_x_min", "acc_x_max",
    "acc_y_mean", "acc_y_std", "acc_y_min", "acc_y_max",
    "acc_z_mean", "acc_z_std", "acc_z_min", "acc_z_max",
    "label",
]


def default_filename():
    os.makedirs(CAPTURES, exist_ok=True)
    return os.path.join(CAPTURES, "har_features_" + time.strftime("%Y%m%d_%H%M%S") + ".csv")


def features(values):
    return [statistics.mean(values), statistics.pstdev(values), min(values), max(values)]


def find_port():
    cands = sorted(glob.glob("/dev/ttyACM*") + glob.glob("/dev/ttyUSB*"))
    if not cands:
        sys.exit("Kein serieller Port gefunden (Board angeschlossen?).")
    return cands[0]


def main():
    ap = argparse.ArgumentParser(description="USB-Rohdaten zu HAR-Feature-CSV (wie die Handy-App)")
    ap.add_argument("--port", help="serieller Port, z.B. /dev/ttyACM0 (Standard: automatisch suchen)")
    ap.add_argument("--window", type=float, default=3.4,
                    help="Fensterlaenge in Sekunden (Standard: 3.4, wie die Handy-App)")
    ap.add_argument("-o", "--output", default=None,
                    help="Ausgabedatei (Standard: bridge/captures/har_features_DATUM_UHRZEIT.csv)")
    args = ap.parse_args()

    import serial
    port = args.port or find_port()
    outfile = args.output or default_filename()

    print(f"Serial: {port} @115200   Fenster: {args.window}s   Schreibe: {outfile}")
    print("Abbrechen mit Ctrl+C\n")

    ser = serial.Serial(port, 115200, timeout=2)
    new_file = not os.path.isfile(outfile) or os.path.getsize(outfile) == 0
    f = open(outfile, "a", newline="", encoding="utf-8")
    writer = csv.writer(f)
    if new_file:
        writer.writerow(CSV_HEADER)
        f.flush()

    xs, ys, zs = [], [], []
    window_start = time.time()
    windows_written = 0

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
            xs.append(x); ys.append(y); zs.append(z)

            if xs and time.time() - window_start >= args.window:
                ts_ms = int(window_start * 1000)
                writer.writerow([ts_ms] + features(xs) + features(ys) + features(zs) + [""])
                f.flush()
                windows_written += 1
                print(f"  [{windows_written}] {len(xs)} Samples -> Fenster geschrieben")
                xs, ys, zs = [], [], []
                window_start = time.time()
    except KeyboardInterrupt:
        print(f"\nGestoppt. {windows_written} Fenster gespeichert in: {outfile}")
    finally:
        ser.close()
        f.close()


if __name__ == "__main__":
    main()
