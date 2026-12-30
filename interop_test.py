# /// script
# requires-python = ">=3.10"
# dependencies = ["pandas", "polars"]
# ///
"""Compare libsv with the Python csv module, pandas and polars.

Builds libsv into a temporary directory, then checks that files written by
libsv are read back unchanged by the other libraries and the reverse.

Run with: uv run interop_test.py [--tables N] [--seed N] [--spectrum DIR]
"""

import argparse
import csv
import ctypes as C
import io
import json
import os
import random
import subprocess
import sys
import tempfile
from pathlib import Path

import pandas as pd
import polars as pl

SOURCE_DIR = Path(__file__).resolve().parent
SOURCES = ["sv.c", "option.c", "write.c", "read.c"]

# sv_set_option() is variadic, which ctypes cannot call on every platform
SHIM = """
#include <sv.h>
void interop_set_options(sv *t, long double_quote, int escape_char);
void interop_set_options(sv *t, long double_quote, int escape_char) {
  sv_set_option(t, SV_OPTION_SAVE_HEADER, 0L);
  sv_set_option(t, SV_OPTION_DOUBLE_QUOTE, double_quote);
  sv_set_option(t, SV_OPTION_ESCAPE_CHAR, escape_char);
}
"""

FIELDS_CALLBACK = C.CFUNCTYPE(
    C.c_int, C.c_void_p, C.c_void_p, C.POINTER(C.c_void_p),
    C.POINTER(C.c_size_t), C.c_size_t)

# libsv replaces these with empty strings:
# https://github.com/dajobe/libsv/issues/8
NULL_MARKERS = {"NA", "NULL", "\\N"}

PIECES = ["a", "b", "7", " ", ",", "\t", '"', "\n", "\r", "\r\n", "\\", "'",
          "#", ";", "\u00e9", "\u65e5"]


class Libsv:
    def __init__(self, build_dir):
        shim = build_dir / "shim.c"
        shim.write_text(SHIM)
        library = build_dir / "libsv_interop.so"
        subprocess.run(
            [os.environ.get("CC", "cc"), "-shared", "-fPIC", f"-I{SOURCE_DIR}",
             "-o", str(library), str(shim)]
            + [str(SOURCE_DIR / name) for name in SOURCES], check=True)
        self.output = build_dir / "output"

        self.lib = C.CDLL(str(library))
        self.lib.sv_new.restype = C.c_void_p
        self.lib.sv_new.argtypes = [C.c_void_p, C.c_void_p, FIELDS_CALLBACK,
                                    C.c_char]
        self.lib.sv_free.argtypes = [C.c_void_p]
        self.lib.sv_parse_chunk.argtypes = [C.c_void_p, C.c_char_p, C.c_size_t]
        self.lib.sv_write_fields.argtypes = [C.c_void_p, C.c_void_p, C.c_void_p,
                                             C.c_void_p, C.c_size_t]
        self.lib.interop_set_options.argtypes = [C.c_void_p, C.c_long, C.c_int]

        self.libc = C.CDLL(None)
        self.libc.fopen.restype = C.c_void_p
        self.libc.fopen.argtypes = [C.c_char_p, C.c_char_p]
        self.libc.fclose.argtypes = [C.c_void_p]

    def _new(self, callback, sep, double_quote, escape):
        t = self.lib.sv_new(None, None, callback, sep.encode())
        self.lib.interop_set_options(t, double_quote,
                                     ord(escape) if escape else 0)
        return t

    def parse(self, data, sep=",", double_quote=True, escape=None, chunk=None):
        """Return (status, rows)"""
        rows = []

        def on_row(_t, _user_data, fields, widths, count):
            rows.append([C.string_at(fields[i], widths[i]).decode()
                         for i in range(count)])
            return 0

        callback = FIELDS_CALLBACK(on_row)
        t = self._new(callback, sep, double_quote, escape)
        status = 0
        step = chunk or max(len(data), 1)
        for start in range(0, len(data), step):
            part = data[start:start + step]
            status = status or self.lib.sv_parse_chunk(t, part, len(part))
        status = status or self.lib.sv_parse_chunk(t, None, 0)
        self.lib.sv_free(t)
        return status, rows

    def write(self, rows, sep=",", double_quote=True, escape=None):
        """Return the bytes written"""
        t = self._new(FIELDS_CALLBACK(0), sep, double_quote, escape)
        fh = self.libc.fopen(os.fsencode(self.output), b"wb")
        status = 0
        for row in rows:
            fields = [field.encode() for field in row]
            count = len(fields)
            status = status or self.lib.sv_write_fields(
                t, fh, (C.c_char_p * count)(*fields),
                (C.c_size_t * count)(*map(len, fields)), count)
        self.libc.fclose(fh)
        self.lib.sv_free(t)
        if status:
            raise RuntimeError(f"sv_write_fields() returned {status}")
        return self.output.read_bytes()


def python_read(data, sep=",", double_quote=True, escape=None, strict=False):
    # libsv skips blank lines; Python returns them as empty rows
    return [row for row in csv.reader(
        io.StringIO(data.decode(), newline=""), delimiter=sep,
        doublequote=double_quote, escapechar=escape, strict=strict) if row]


def python_write(rows, **kwargs):
    out = io.StringIO(newline="")
    csv.writer(out, **kwargs).writerows(rows)
    return out.getvalue().encode()


def pandas_read(data, sep):
    return pd.read_csv(io.BytesIO(data), header=None, dtype=str, sep=sep,
                       keep_default_na=False).values.tolist()


def polars_read(data, sep):
    frame = pl.read_csv(data, has_header=False, infer_schema=False,
                        separator=sep)
    return [list(row) for row in frame.fill_null("").rows()]


class Results:
    def __init__(self):
        self.counts = {}
        self.examples = {}

    def check(self, name, function, expected, data):
        try:
            got = function()
        except Exception as e:  # the reader rejected the file
            got = f"{type(e).__name__}: {e}"
        count = self.counts.setdefault(name, [0, 0])
        count[0] += 1
        if got != expected:
            count[1] += 1
            self.examples.setdefault(name, (data, got, expected))

    def report(self):
        print(f"{'Check':50} {'Runs':>7} {'Differ':>7}")
        for name, (runs, differ) in self.counts.items():
            print(f"{name:50} {runs:7} {differ:7}")
        for name, (data, got, expected) in self.examples.items():
            print(f"\nFirst difference in {name}:\n  data     {data!r}\n"
                  f"  got      {got!r}\n  expected {expected!r}")
        return not self.examples


def random_table(rng):
    columns = rng.randint(2, 4)
    return [["".join(rng.choices(PIECES, k=rng.randint(0, 5)))
             for _ in range(columns)] for _ in range(rng.randint(1, 4))]


def check_table(sv, results, rows):
    for sep, kind in ((",", "CSV"), ("\t", "TSV")):
        data = sv.write(rows, sep)
        for name, function in (
                ("Python csv", lambda: python_read(data, sep)),
                ("pandas", lambda: pandas_read(data, sep)),
                ("polars", lambda: polars_read(data, sep)),
                ("libsv", lambda: sv.parse(data, sep)[1])):
            results.check(f"{kind}: libsv to {name}", function, rows, data)

        for eol in ("\r\n", "\n"):
            for quoting in (csv.QUOTE_MINIMAL, csv.QUOTE_ALL):
                data = python_write(rows, delimiter=sep, lineterminator=eol,
                                    quoting=quoting)
                results.check(f"{kind}: Python csv to libsv",
                              lambda: sv.parse(data, sep), (0, rows), data)
                results.check(f"{kind}: Python csv to libsv, 1 byte chunks",
                              lambda: sv.parse(data, sep, chunk=1), (0, rows),
                              data)

    for double_quote in (False, True):
        kind = f"Escape char, double quote {'on' if double_quote else 'off'}"
        data = sv.write(rows, ",", double_quote, "\\")
        results.check(f"{kind}: libsv to Python csv",
                      lambda: python_read(data, ",", double_quote, "\\"),
                      rows, data)
        data = python_write(rows, doublequote=double_quote, escapechar="\\")
        results.check(f"{kind}: Python csv to libsv",
                      lambda: sv.parse(data, ",", double_quote, "\\"),
                      (0, rows), data)


def check_random_text(sv, results, rng):
    """Compare handling of arbitrary text, which is often malformed"""
    data = "".join(rng.choices(PIECES, k=rng.randint(1, 12))).encode()
    try:
        python_read(data, strict=True)
        unclosed = False
    except csv.Error as e:
        unclosed = "unexpected end of data" in str(e)

    if unclosed:
        results.check("Random text: unclosed quote is an error",
                      lambda: sv.parse(data)[0] != 0, True, data)
    else:
        expected = [["" if field in NULL_MARKERS else field for field in row]
                    for row in python_read(data)]
        results.check("Random text: libsv matches Python csv",
                      lambda: sv.parse(data), (0, expected), data)


def check_spectrum(sv, results, directory):
    for path in sorted((directory / "csvs").glob("*.csv")):
        # The expected output for this file does not match its data
        if path.stem == "location_coordinates":
            continue
        expected = json.loads(
            (directory / "json" / f"{path.stem}.json").read_text("utf-8"))
        data = path.read_bytes()

        def read():
            status, rows = sv.parse(data)
            if status:
                raise RuntimeError(f"sv_parse_chunk() returned {status}")
            return [dict(zip(rows[0], row)) for row in rows[1:]]

        results.check("csv-spectrum files", read, expected, path.name)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--tables", type=int, default=1000,
                        help="number of random tables (default %(default)s)")
    parser.add_argument("--seed", type=int, default=4180,
                        help="random seed (default %(default)s)")
    parser.add_argument("--spectrum", type=Path,
                        help="path to a csv-spectrum checkout")
    args = parser.parse_args()

    rng = random.Random(args.seed)
    results = Results()
    with tempfile.TemporaryDirectory() as build_dir:
        sv = Libsv(Path(build_dir))
        for _ in range(args.tables):
            rows = random_table(rng)
            if not any(f in NULL_MARKERS for row in rows for f in row):
                check_table(sv, results, rows)
            check_random_text(sv, results, rng)
        if args.spectrum:
            check_spectrum(sv, results, args.spectrum)
    return 0 if results.report() else 1


if __name__ == "__main__":
    sys.exit(main())
