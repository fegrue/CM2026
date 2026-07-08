#!/usr/bin/env python3
"""
Merge HAR feature CSV files from multiple persons into one file.

Usage:
    python merge_har_csv.py file1.csv file2.csv ...       # merge specific files
    python merge_har_csv.py -d /path/to/folder            # merge all CSVs in a folder
    python merge_har_csv.py *.csv -o merged_har.csv       # custom output file
    python merge_har_csv.py *.csv --no-person-column      # skip person column
"""

import argparse
import csv
import sys
from pathlib import Path


def merge(input_files: list[Path], output_file: Path, add_person_col: bool) -> None:
    header = None
    total_rows = 0

    with output_file.open("w", newline="", encoding="utf-8") as out_f:
        writer = None

        for csv_file in input_files:
            person_name = csv_file.stem  # filename without extension as person label

            with csv_file.open("r", newline="", encoding="utf-8") as in_f:
                reader = csv.DictReader(in_f)

                if reader.fieldnames is None:
                    print(f"  [skip] {csv_file.name} — leer oder kein Header")
                    continue

                file_header = list(reader.fieldnames)

                if header is None:
                    header = file_header
                    out_fieldnames = (["person"] + header) if add_person_col else header
                    writer = csv.DictWriter(out_f, fieldnames=out_fieldnames)
                    writer.writeheader()
                elif file_header != header:
                    print(
                        f"  [warnung] {csv_file.name} hat anderen Header und wird übersprungen.\n"
                        f"    Erwartet: {header}\n"
                        f"    Gefunden:  {file_header}"
                    )
                    continue

                file_rows = 0
                for row in reader:
                    if add_person_col:
                        row["person"] = person_name
                    writer.writerow(row)
                    file_rows += 1

                total_rows += file_rows
                print(f"  {csv_file.name:40s}  →  {file_rows:>6} Zeilen")

    print(f"\nGesamt: {total_rows} Zeilen aus {len(input_files)} Datei(en) → {output_file}")


def main() -> None:
    parser = argparse.ArgumentParser(description="HAR-Feature-CSVs von mehreren Personen zusammenführen")
    parser.add_argument("files", nargs="*", type=Path, help="CSV-Dateien")
    parser.add_argument("-d", "--dir", type=Path, help="Ordner mit CSV-Dateien")
    parser.add_argument("-o", "--output", type=Path, default=Path("merged_har.csv"), help="Ausgabedatei (default: merged_har.csv)")
    parser.add_argument("--no-person-column", action="store_true", help="Keine 'person'-Spalte hinzufügen")
    args = parser.parse_args()

    input_files: list[Path] = list(args.files)
    if args.dir:
        input_files += sorted(args.dir.glob("*.csv"))

    if not input_files:
        parser.print_help()
        sys.exit(1)

    # Ausgabedatei nicht als Input verwenden
    input_files = [f for f in input_files if f.resolve() != args.output.resolve()]

    if not input_files:
        print("Fehler: Keine gültigen Input-Dateien gefunden.")
        sys.exit(1)

    print(f"Merging {len(input_files)} Datei(en) → {args.output}\n")
    merge(input_files, args.output, add_person_col=not args.no_person_column)


if __name__ == "__main__":
    main()
