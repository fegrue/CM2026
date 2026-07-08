#!/usr/bin/env python3
"""
Split a CSV or ARFF file into train and test sets.

Usage:
    python split_csv.py output.csv                        # 66/34 split (default)
    python split_csv.py output.arff                       # same, for ARFF files
    python split_csv.py output.csv --train-ratio 0.8      # custom split ratio
    python split_csv.py output.csv -o train.csv test.csv  # custom output filenames
    python split_csv.py output.csv --seed 0               # custom random seed
"""

import argparse
import random
import sys
from pathlib import Path

import pandas as pd


def split_csv(input_file: Path, train_file: Path, test_file: Path, train_ratio: float, seed: int) -> None:
    df = pd.read_csv(input_file)
    train = df.sample(frac=train_ratio, random_state=seed)
    test = df.drop(train.index)

    train.to_csv(train_file, index=False)
    test.to_csv(test_file, index=False)

    print(f"  {input_file.name:40s}  →  {len(df):>6} Zeilen gesamt")
    print(f"  {train_file.name:40s}  →  {len(train):>6} Zeilen (Train)")
    print(f"  {test_file.name:40s}  →  {len(test):>6} Zeilen (Test)")


def split_arff(input_file: Path, train_file: Path, test_file: Path, train_ratio: float, seed: int) -> None:
    header_lines: list[str] = []
    data_lines: list[str] = []
    in_data = False

    for line in input_file.read_text(encoding="utf-8").splitlines(keepends=True):
        if not in_data and line.strip().upper() == "@DATA":
            in_data = True
            header_lines.append(line)
        elif in_data:
            stripped = line.strip()
            if stripped and not stripped.startswith("%"):
                data_lines.append(line)
        else:
            header_lines.append(line)

    rng = random.Random(seed)
    rng.shuffle(data_lines)

    split_idx = round(len(data_lines) * train_ratio)
    train_data = data_lines[:split_idx]
    test_data = data_lines[split_idx:]

    header = "".join(header_lines)
    train_file.write_text(header + "".join(train_data), encoding="utf-8")
    test_file.write_text(header + "".join(test_data), encoding="utf-8")

    print(f"  {input_file.name:40s}  →  {len(data_lines):>6} Zeilen gesamt")
    print(f"  {train_file.name:40s}  →  {len(train_data):>6} Zeilen (Train)")
    print(f"  {test_file.name:40s}  →  {len(test_data):>6} Zeilen (Test)")


def main() -> None:
    parser = argparse.ArgumentParser(description="CSV- oder ARFF-Datei in Train- und Test-Set aufteilen")
    parser.add_argument("input", type=Path, help="Eingabe-Datei (.csv oder .arff)")
    parser.add_argument("-o", "--output", type=Path, nargs=2, metavar=("TRAIN", "TEST"),
                        help="Ausgabedateien für Train und Test (default: train.csv/arff test.csv/arff)")
    parser.add_argument("--train-ratio", type=float, default=0.66,
                        help="Anteil der Trainingsdaten (default: 0.66)")
    parser.add_argument("--seed", type=int, default=42, help="Zufalls-Seed (default: 42)")
    args = parser.parse_args()

    if not args.input.exists():
        print(f"Fehler: Datei nicht gefunden: {args.input}")
        sys.exit(1)

    if not (0.0 < args.train_ratio < 1.0):
        print("Fehler: --train-ratio muss zwischen 0 und 1 liegen.")
        sys.exit(1)

    suffix = args.input.suffix.lower()
    if suffix not in (".csv", ".arff"):
        print(f"Fehler: Nicht unterstütztes Format '{suffix}'. Nur .csv und .arff werden unterstützt.")
        sys.exit(1)

    if args.output:
        train_file, test_file = args.output
    else:
        train_file = Path(f"train{suffix}")
        test_file = Path(f"test{suffix}")

    print(f"Splitting {args.input} (ratio={args.train_ratio}, seed={args.seed})\n")

    if suffix == ".arff":
        split_arff(args.input, train_file, test_file, args.train_ratio, args.seed)
    else:
        split_csv(args.input, train_file, test_file, args.train_ratio, args.seed)


if __name__ == "__main__":
    main()
