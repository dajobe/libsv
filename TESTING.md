# Testing libsv

## Unit tests

```shell
make -f GNUMakefile check
```

This builds and runs `svtest`, which covers the parser, the options, callback
errors and the writer. The writer tests check the exact bytes written and, where
possible, parse them back. `./svtest N` runs one of the numbered parser tests.

To run with the address and undefined behavior sanitizers:

```shell
make -f GNUMakefile clean
make -f GNUMakefile check SAN_FLAGS="-fsanitize=address,undefined"
```

## Use from C++

```shell
make -f GNUMakefile check-cxx
```

This builds `cxxtest.cc` with a C++ compiler, links it with the C library and
runs it. It checks that `sv.h` can be used from C++ and included more than once.
It is separate from `make check` because it needs a C++ compiler.

## Comparison with other libraries

```shell
make -f GNUMakefile check-interop
```

This runs `interop_test.py`, which compares libsv with the Python
[csv module](https://docs.python.org/3/library/csv.html),
[pandas](https://pandas.pydata.org/) and [polars](https://pola.rs/). It needs a
C compiler and [uv](https://docs.astral.sh/uv/), which installs the Python
packages in a temporary environment. It is separate from `make check` because of
those requirements.

The script sets `SV_OPTION_NULL_VALUES` to an empty list so that `NA`, `NULL`
and `\N` are read as text. It generates random tables with those values,
separators, quotes, line breaks, backslashes and non-ASCII text, then checks
that:

- CSV and TSV written by libsv are read back unchanged by Python, pandas, polars
  and libsv.
- CSV and TSV written by Python are read unchanged by libsv, with CRLF and LF
  line endings, with minimal and full quoting, and when passed to libsv one byte
  at a time.
- Files using a backslash escape character work in both directions with Python.
- Random, often malformed, text gives the same rows as Python unless a quoted
  field is still open at the end of the input. In that case libsv returns an
  error. The script detects this by appending an extra row to Python's input and
  checking whether the last field absorbs it.

It can also read the [csv-spectrum](https://github.com/maxogden/csv-spectrum)
test files from a local checkout:

```shell
uv run interop_test.py --tables 5000 --spectrum ../csv-spectrum
```

`location_coordinates` is skipped because its expected output has a different
phone number from its CSV file.

### Results

On 2026-12-30, four runs with Python 3.14.8, pandas 3.1.2 and polars 2.2.0 gave
no differences. Each run checked 5,000 tables, 5,000 random text inputs and the
11 applicable csv-spectrum files. The seeds were 4180 (the default), 1, 42
and 2026.

### What it does not cover

- NUL bytes, which the parser ignores.

## Fuzzing

This needs Clang with libFuzzer and the sanitizers. On macOS, use the Homebrew
LLVM clang.

```shell
make -f GNUMakefile fuzz            # build the fuzzers and a sanitized library
make -f GNUMakefile fuzz-parse-run  # fuzz the parser
make -f GNUMakefile fuzz-write-run  # fuzz the writer
make -f GNUMakefile fuzz-clean
```

`make fuzz` leaves `libsv.a` built with sanitizers. Run `make -f GNUMakefile
clean` before building normally again.

These variables can be set on the command line:

| Variable       | Default                | Purpose                    |
|:---------------|:-----------------------|:---------------------------|
| `CLANG`        | `clang`                | Compiler to use            |
| `FUZZ_TIME`    | `60`                   | Total run time in seconds  |
| `FUZZ_TIMEOUT` | `10`                   | Limit per input in seconds |
| `FUZZ_DICT`    | both files in `dicts/` | Dictionaries               |
| `PARSE_CORPUS` | `corpus/parse`         | Parser seed inputs         |
| `WRITE_CORPUS` | `corpus/write`         | Writer seed inputs         |

For example:

```shell
make -f GNUMakefile fuzz-parse-run CLANG="$(brew --prefix llvm)/bin/clang" \
  FUZZ_TIME=600
```

Inputs that cause a failure are saved in `artifacts/`.

### Fuzzers

- `fuzz_sv_parse.c` parses the input in small chunks. The first bytes of the
  input choose the separator, the options and which callbacks fail.
- `fuzz_sv_write.c` writes a row of up to eight fields taken from the input,
  some of them `NULL`, with the default options.

### Dictionaries

- `dicts/csv.dict` has the basic separators, quotes, line breaks and null
  markers.
- `dicts/csv.recommended.dict` has the same patterns plus others found by
  fuzzing.

libFuzzer prints a recommended dictionary at the end of some runs. After a long
run, add the entries with high use counts to `csv.recommended.dict`:

- Put each entry in double quotes, and write binary data in hex, such as
  `"\x00"`, not octal.
- Leave out entries that are already there or are nearly the same as another.
- Put the entry in the group it belongs to, under its `#` comment: separators,
  common field values, binary patterns, boundary and edge cases, or high-usage
  patterns.
