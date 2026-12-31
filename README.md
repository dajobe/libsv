# libsv

A small ANSI C library for reading and writing comma-separated (CSV) and
tab-separated (TSV) values.

- Source: <https://github.com/dajobe/libsv>
- License: LGPL 2.1+ or GPL 2+ or Apache 2+

## Features

- Parses input in chunks of any size and returns rows through callbacks, so
  files do not need to fit in memory
- Quoted fields, with a configurable quote character and escaping
- Header row handling, comment lines and skipping of initial rows
- Optional stripping of whitespace around fields
- Configurable null values
- A field size limit, 128KB by default
- Writes rows with quoting where needed

## Usage

```c
#include <stdio.h>
#include <sv.h>

static sv_status_t
print_row(sv *t, void *user_data, char **fields, size_t *widths, size_t count)
{
  size_t i;
  for(i = 0; i < count; i++)
    printf("%s: %s\n", sv_get_header(t, (unsigned int)i, NULL), fields[i]);
  return SV_STATUS_OK;
}

int
main(void)
{
  char data[] = "name,city\nAda,\"London, UK\"\n";
  char *row[] = { "Grace", "New York, NY" };
  sv *t = sv_new(NULL, NULL, print_row, ',');
  if(!t)
    return 1;

  /* Call for each chunk of input, then with NULL at the end */
  if(sv_parse_chunk(t, data, sizeof(data) - 1) ||
     sv_parse_chunk(t, NULL, 0))
    fprintf(stderr, "Parsing failed\n");

  /* Writes: Grace,"New York, NY" */
  sv_write_fields(t, stdout, row, NULL, 2);

  sv_free(t);
  return 0;
}
```

The API and options are documented in `sv.h`. `example.c` is a longer example
that reads a file.

If a callback returns anything other than `SV_STATUS_OK`, parsing stops and
`sv_parse_chunk()` returns that status.

### Null values

Empty fields are always null. By default, `NA`, `NULL` and `\N` are also null.
Quoting a field makes no difference. Null values are returned as empty strings
unless you set `SV_OPTION_NULL_HANDLING` to get `NULL` pointers in data rows.
Header names are always strings.

Setting `SV_OPTION_NULL_VALUES` replaces the default markers or the previous
list. The list stays in effect across calls to `sv_reset()`. Earlier versions
always included the defaults. To keep them, include them in your list along with
any new markers.

```c
char* nulls[] = { "NA", "NULL", "\\N", "missing", "unknown" };
sv_set_option(t, SV_OPTION_NULL_VALUES, nulls, 5);
```

To read all nonempty fields as text, pass a count of zero. This used to restore
the defaults.

```c
sv_set_option(t, SV_OPTION_NULL_VALUES, (char**)NULL, 0);
```

When writing, a `NULL` field pointer ends the row. Pass an empty string to write
an empty field.

### Quoting and escaping

A quote inside a quoted field is written as two quotes. Setting
`SV_OPTION_QUOTE_CHAR` to anything other than `"` turns this doubling off, so
set `SV_OPTION_DOUBLE_QUOTE` or `SV_OPTION_ESCAPE_CHAR` after it. With neither
set, writing a field that contains the quote character returns
`SV_STATUS_FAILED`.

Setting `SV_OPTION_QUOTE_CHAR` to 0 disables quoting. Separators and line breaks
in fields are then written with the escape character, or return
`SV_STATUS_FAILED` if it is not set.

A row with one empty field is written as `""`, because blank lines are skipped
when reading. With quoting disabled this also returns `SV_STATUS_FAILED`.

`SV_OPTION_QUOTED_FIELDS` is deprecated and ignored. Use `SV_OPTION_QUOTE_CHAR`
instead.

## Standards

There is no formal standard for CSV. libsv follows the format described in [RFC
4180][rfc4180], which is informational, and by default differs from it as shown
below. The [W3C tabular data model][w3c-model] uses the same quoting rules.

| Topic                     | RFC 4180                     | libsv                                                                  |
|:--------------------------|:-----------------------------|:-----------------------------------------------------------------------|
| Quoting                   | `"` around field, `""` in it | Same                                                                   |
| Line endings when reading | CRLF                         | CRLF, LF or CR                                                         |
| Line endings when writing | CRLF                         | LF                                                                     |
| Line break at end of file | Optional                     | Same                                                                   |
| Spaces around fields      | Part of the field            | Same, unless `SV_OPTION_STRIP_WHITESPACE` is set                       |
| Fields per row            | Should be the same           | Not checked                                                            |
| Quote in unquoted field   | Not allowed                  | Accepted as text; error with `SV_OPTION_BAD_DATA_ERROR`                |
| Text after closing quote  | Not allowed                  | Accepted and added to the field; error with `SV_OPTION_BAD_DATA_ERROR` |
| `NA`, `NULL` and `\N`     | Ordinary text                | [Treated as null by default](#null-values)                             |
| Blank lines               | Not described                | Skipped                                                                |

TSV has a short definition in its [IANA media type registration][iana-tsv],
which does not allow tabs in fields and has no quoting. libsv reads and writes
TSV with the same quoting as CSV, so other TSV readers may see the quotes as
data.

Output from libsv has been compared with the Python `csv` module, pandas and
polars, and files written by Python have been read with libsv. See
[TESTING.md](TESTING.md) for what was checked and how to run it.

### Known limitations

- Only `,` and tab are accepted as separators.
- There is no character encoding support. Input is handled as bytes, so UTF-8
  works but UTF-16 does not. A UTF-8 byte order mark is kept as part of the
  first field.
- NUL bytes in the input are ignored.

## Building

Standalone:

```shell
make -f GNUMakefile
make -f GNUMakefile check
```

### Embedding in an automake package

```shell
git submodule add --name libsv https://github.com/dajobe/libsv.git libsv
git submodule update --init libsv
```

Add these lines to your library `Makefile.am`. The last line must start with a
tab:

```makefile
AM_CFLAGS += -DSV_CONFIG -I$(top_srcdir)/libsv
libexample_la_LIBADD += $(top_builddir)/libsv/libsv.la
libexample_la_DEPENDENCIES += $(top_builddir)/libsv/libsv.la

$(top_builddir)/libsv/libsv.la:
<tab>cd $(top_builddir)/libsv && $(MAKE) libsv.la
```

Then add a file `sv_config.h` in the include path which defines `HAVE_STDLIB_H`
and similar as needed. It can also rename the public symbols to avoid clashes:

```c
#define sv_new example_sv_new
#define sv_free example_sv_free
#define sv_reset example_sv_reset
#define sv_set_option example_sv_set_option
#define sv_get_line example_sv_get_line
#define sv_get_header example_sv_get_header
#define sv_parse_chunk example_sv_parse_chunk
#define sv_write_fields example_sv_write_fields
```

[Rasqal](https://github.com/dajobe/rasqal) uses libsv this way.

## Design

The parser in `read.c` is a state machine that takes one character at a time, so
quoted fields, escapes and line endings can be split across chunks. The states
are listed in `sv_internal.h`. At the end of each row it passes the fields to
the header or data callback; the first row is the header unless
`SV_OPTION_SAVE_HEADER` is turned off. The writer in `write.c` keeps no state
between rows.

## Ideas

- Reading: detect a byte order mark and support UTF-16; accept `;` and the ASCII
  separator characters 28-31; warn when a row and the header have different
  numbers of fields; skip or select columns; skip rows where all fields are
  empty; skip lines matching a pattern; report original row numbers; set headers
  from the caller; convert the case of fields.
- Writing: optionally write `NULL` as an empty field; make the flush after each
  row optional.
- Options: allow the comment prefix to be cleared; return an error when the
  quote character is the same as the separator, which is currently ignored.
- Development: enable compiler warnings by default; run the static analyzer and
  a short fuzzing job in CI; use OSS-Fuzz.

## References

- [RFC 4180][rfc4180]: Common Format and MIME Type for CSV Files. An update,
  [rfc4180-bis][rfc4180bis], expired as a draft in 2025.
- [IANA registration of text/tab-separated-values][iana-tsv]
- W3C [Model for Tabular Data and Metadata on the Web][w3c-model] and [Metadata
  Vocabulary for Tabular Data][w3c-metadata]
- Frictionless Data [CSV Dialect][csv-dialect] and [Tabular Data
  Package][data-package]
- [csv-spectrum](https://github.com/maxogden/csv-spectrum) test files

Dave Beckett <https://www.dajobe.org/>

[rfc4180]: https://www.rfc-editor.org/rfc/rfc4180
[rfc4180bis]: https://datatracker.ietf.org/doc/draft-shafranovich-rfc4180-bis/
[iana-tsv]: https://www.iana.org/assignments/media-types/text/tab-separated-values
[w3c-model]: https://www.w3.org/TR/tabular-data-model/
[w3c-metadata]: https://www.w3.org/TR/tabular-metadata/
[csv-dialect]: https://specs.frictionlessdata.io/csv-dialect/
[data-package]: https://specs.frictionlessdata.io/tabular-data-package/
