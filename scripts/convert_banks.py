#!/usr/bin/env python3
"""Convert the verbatim ISED RIC pools into deterministic UTF-8 gzip JSON."""
import argparse
from collections import Counter
import csv
import gzip
import io
import json
from pathlib import Path
import re
import sys


ROOT = Path(__file__).resolve().parents[1]
BANKS = {
    "basic": ("amat_basic_quest_delim.txt", "B", 984, 100),
    "advanced": ("amat_adv_quest_delim.txt", "A", 549, 50),
}
ID = re.compile(r"[AB]-[0-9]{3}-[0-9]{3}-[0-9]{3}")
QUOTED = re.compile('"((?:[^"]|"")*)"(?=;|$)')
HEADER = ["question_id"] + [
    f"{field}_{language}"
    for language in ("english", "french")
    for field in ("question", "correct_answer", "incorrect_answer_1",
                  "incorrect_answer_2", "incorrect_answer_3")
]


def split_fields(line):
    raw = line.split(";")
    parsed = []
    start = 0
    while start <= len(line):
        quoted = QUOTED.match(line, start)
        if quoted:
            parsed.append(quoted[1].replace('""', '"'))
            end = quoted.end()
        else:
            end = line.find(";", start)
            if end == -1:
                end = len(line)
            parsed.append(line[start:end])
        start = end + 1

    # The published RIC files are plain delimited text with literal quotes.
    # Interpret CSV quoting only when it resolves extra delimiters.
    recovered = len(raw) > 11 or len(parsed) < len(raw)
    return (parsed if recovered else raw), recovered


def parse_row(line, prefix):
    fields, recovered = split_fields(line.rstrip("\r\n"))
    if len(fields) < 11:
        raise ValueError("expected an ID and ten text fields")
    if len(fields) > 11:
        fields[10:] = [";".join(fields[10:])]
    question_id, *text = fields
    question_id = question_id.strip()
    if not ID.fullmatch(question_id) or question_id[0] != prefix:
        raise ValueError(f"unparseable question ID {question_id!r}")
    if any(not value.strip() for value in text):
        raise ValueError(f"{question_id}: missing question or option text")

    def localized(start):
        options = text[start + 1:start + 5]
        if sum(option.strip() == options[0].strip() for option in options) != 1:
            raise ValueError(f"{question_id}: expected one correct answer")
        return {"id": question_id, "s": question_id[:5], "q": text[start],
                "o": options, "a": 0}

    return question_id, localized(0), localized(5), recovered


def read_bank(source, exam):
    filename, prefix, count, topics = BANKS[exam]
    path = source / exam / filename
    english, french, ids = [], [], set()
    recovered = 0
    with path.open(encoding="utf-8-sig", newline="") as rows:
        header = next(csv.reader([next(rows, "")], delimiter=";"))
        if [value.strip() for value in header] != HEADER:
            raise ValueError(f"{path}: unexpected header")
        for number, line in enumerate(rows, 2):
            if not line.strip():
                continue
            try:
                question_id, en, fr, extra_delimiters = parse_row(line, prefix)
                if question_id in ids:
                    raise ValueError(f"duplicate ID {question_id}")
            except ValueError as exc:
                raise ValueError(f"{path}:{number}: {exc}") from exc
            ids.add(question_id)
            english.append(en)
            french.append(fr)
            recovered += extra_delimiters
    if len(ids) != count or len({question_id[:-4] for question_id in ids}) != topics:
        raise ValueError(f"{path}: expected {count} unique questions across {topics} topics")
    sections = Counter(row["s"] for row in english)
    print(f"{exam}: {count} questions, {topics} topics, {len(french)} French rows verified; "
          f"{recovered} rows with extra semicolons handled")
    print("  " + ", ".join(f"{section}: {total}" for section, total in sorted(sections.items())))
    return english, french


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, default=ROOT / "data/raw")
    parser.add_argument("--output", type=Path, default=ROOT / "build/data")
    args = parser.parse_args()
    try:
        banks = {exam: read_bank(args.source, exam) for exam in BANKS}
        args.output.mkdir(parents=True, exist_ok=True)
        for exam, pair in banks.items():
            for language, rows in zip(("en", "fr"), pair):
                data = json.dumps(rows, ensure_ascii=False, separators=(",", ":")).encode("utf-8")
                output = io.BytesIO()
                with gzip.GzipFile(filename="", fileobj=output, mode="wb", compresslevel=9, mtime=0) as stream:
                    stream.write(data)
                compressed = output.getvalue()
                destination = args.output / f"{exam}_{language}.json.gz"
                destination.write_bytes(compressed)
                over = " (above 60,000-byte target)" if len(compressed) > 60_000 else ""
                print(f"  {destination.name}: {len(compressed):,} bytes{over}")
    except (OSError, ValueError) as exc:
        print(exc, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
