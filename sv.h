/* -*- Mode: c; c-basic-offset: 2 -*-
 *
 * sv.h - Header for libsv
 *
 * Copyright (C) 2009-2025, Dave Beckett http://www.dajobe.org/
 * 
 * This package is Free Software
 * 
 * It is licensed under the following three licenses as alternatives:
 *   1. GNU Lesser General Public License (LGPL) V2.1 or any newer version
 *   2. GNU General Public License (GPL) V2 or any newer version
 *   3. Apache License, V2.0 or any newer version
 * 
 * You may not use this file except in compliance with at least one of
 * the above three licenses.
 * 
 * See LICENSE.txt at the top of this package for the
 * complete terms and further detail along with the license texts for
 * the licenses in COPYING.LIB, COPYING and LICENSE-2.0.txt respectively.
 * 
 */

#ifndef SV_H
#define SV_H 1

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * sv_status_t:
 * @SV_STATUS_OK: OK
 * @SV_STATUS_FAILED: Failure
 * @SV_STATUS_NO_MEMORY: Out of memory
 * @SV_STATUS_LINE_FIELDS: Line had wrong number of fields
 *
 * Status / errors
*/
typedef enum {
  SV_STATUS_OK = 0,
  SV_STATUS_FAILED,
  SV_STATUS_NO_MEMORY,
  SV_STATUS_LINE_FIELDS,
  SV_STATUS_FIELD_TOO_LARGE
} sv_status_t;

typedef struct sv_s sv;

/**
 * @sv_fields_callback: 
 * @t: sv object
 * @user_data: user data
 * @fields: array of fields
 * @widths: array of field widths
 * @count: size of @fields and @widths
 *
 * Callback function for sv_new() header_callback and data_callback
 *
 * Return value: #SV_STATUS_OK or error code
 */
typedef sv_status_t (*sv_fields_callback)(sv *t, void *user_data, char** fields, size_t *widths, size_t count);

/**
 * @sv_line_callback: 
 * @t: sv object
 * @user_data: user data
 * @line: line buffer
 * @length: size of @line
 *
 * Callback function for lines set via sv_set_option() with #SV_OPTION_LINE_CALLBACK
 *
 * Return value: #SV_STATUS_OK or error code
 */
typedef sv_status_t (*sv_line_callback)(sv *t, void *user_data, const char* line, size_t length);


/**
 * sv_option_t:
 * 
 * @SV_OPTION_NONE: internal
 * @SV_OPTION_SAVE_HEADER: save header boolean; type long
 * @SV_OPTION_BAD_DATA_ERROR: return #SV_STATUS_FAILED at end of a row with
 *   malformed quoting (unescaped quote in an unquoted field, or non-separator
 *   text after a closing quote) or an unfinished escape at end of input;
 *   spaces and tabs after a closing quote are allowed when
 *   #SV_OPTION_STRIP_WHITESPACE is set; skipped rows and comment lines are
 *   not checked; type long
 * @SV_OPTION_QUOTED_FIELDS: deprecated and ignored; set
 *   #SV_OPTION_QUOTE_CHAR to NUL to disable quoting; type long
 * @SV_OPTION_STRIP_WHITESPACE: strip whitespace around fields boolean; type long
 * @SV_OPTION_QUOTE_CHAR: set field quote char; type int. NUL disables quoting (char)
 * @SV_OPTION_LINE_CALLBACK: Set line callback of type #sv_line_callback
 * @SV_OPTION_DOUBLE_QUOTE: Quote char is doubled to quote itself.
 * @SV_OPTION_ESCAPE_CHAR: set field escape char; type int. NUL disables escaping (char)
 * @SV_OPTION_COMMENT_PREFIX: set line comment prefix string; type char*. NUL disables comment (char*)
 * @SV_OPTION_SKIP_ROWS: set the number of rows to skip; type int.
 * @SV_OPTION_COMMENT_CALLBACK: Set comment callback of type #sv_line_callback
 * @SV_OPTION_NULL_HANDLING: enable null handling to return NULL pointers for missing data; type long
 * @SV_OPTION_NULL_VALUES: replace the default markers (NA, NULL and \N) or
 *   the previous list with a copy of a char** array and an int count.
 *   A count of zero disables all markers and allows a NULL array. Empty
 *   fields are always null. Negative counts are invalid. On failure the
 *   previous settings are unchanged.
 *
 * Option type
 */
typedef enum {
  SV_OPTION_NONE = 0,
  SV_OPTION_SAVE_HEADER,
  SV_OPTION_BAD_DATA_ERROR,
  SV_OPTION_QUOTED_FIELDS,
  SV_OPTION_STRIP_WHITESPACE,
  SV_OPTION_QUOTE_CHAR,
  SV_OPTION_LINE_CALLBACK,
  SV_OPTION_DOUBLE_QUOTE,
  SV_OPTION_ESCAPE_CHAR,
  SV_OPTION_COMMENT_PREFIX,
  SV_OPTION_SKIP_ROWS,
  SV_OPTION_COMMENT_CALLBACK,
  SV_OPTION_NULL_HANDLING,
  SV_OPTION_NULL_VALUES,
  SV_OPTION_FIELD_SIZE_LIMIT
} sv_option_t;

sv* sv_new(void *user_data, sv_fields_callback header_callback, sv_fields_callback data_callback, char field_sep);
void sv_free(sv *t);

void sv_reset(sv *t);

sv_status_t sv_set_option(sv *t, sv_option_t option, ...);

int sv_get_line(sv *t);

const char* sv_get_header(sv *t, unsigned int i, size_t *width_p);

sv_status_t sv_parse_chunk(sv *t, char *buffer, size_t len);

sv_status_t sv_write_fields(sv *t, FILE* fh, char** fields, size_t *widths, size_t count);

#ifdef __cplusplus
}
#endif

#endif
