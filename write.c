/* -*- Mode: c; c-basic-offset: 2 -*-
 *
 * write.c - Write SV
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


#ifdef SV_CONFIG
#include <sv_config.h>
#endif

#include <string.h>

#include <sv.h>
#include "sv_internal.h"


/**
 * sv_write_field:
 * @t: sv object
 * @fh: file handle to write to
 * @field: field to write
 * @width: width of @field
 *
 * INTERNAL: Write a SV formatted field to a file handle
 */
static sv_status_t
sv_write_field(sv* t, FILE* fh, const char* field, size_t width)
{
  int is_special = 0;
  const char *p;
  const char *end = field + width;

  /* The quote and escape chars are NUL when unset; do not match those
   * against NULs in the field.
   */
  for(p = field; p < end ; p++) {
    if(t->quote_char && *p == t->quote_char) {
      /* With no way to escape it, a quote char would end the field early */
      if(!(t->flags & SV_FLAGS_DOUBLE_QUOTE) && !t->escape_char)
        return SV_STATUS_FAILED;
      is_special = 1;
    } else if(*p == t->field_sep || *p == '\r' || *p == '\n') {
      /* These must be either quoted or escaped */
      if(!t->quote_char && !t->escape_char)
        return SV_STATUS_FAILED;
      is_special = 1;
    } else if(t->escape_char && *p == t->escape_char)
      is_special = 1;
  }

  if(!is_special) {
    if(fwrite(field, 1, width, fh) != width)
      return SV_STATUS_FAILED;
    return SV_STATUS_OK;
  }

  if(t->quote_char && fputc(t->quote_char, fh) == EOF)
    return SV_STATUS_FAILED;

  for(p = field; p < end ; p++) {
    char prefix = '\0';

    if(t->quote_char && *p == t->quote_char)
      /* Escape the quote char by doubling it or with the escape char */
      prefix = (t->flags & SV_FLAGS_DOUBLE_QUOTE) ? t->quote_char
                                                  : t->escape_char;
    else if(t->escape_char && *p == t->escape_char)
      prefix = t->escape_char;
    else if(!t->quote_char &&
            (*p == t->field_sep || *p == '\r' || *p == '\n'))
      /* Only needed when there are no quotes around the field */
      prefix = t->escape_char;

    if(prefix && fputc(prefix, fh) == EOF)
      return SV_STATUS_FAILED;
    if(fputc(*p, fh) == EOF)
      return SV_STATUS_FAILED;
  }

  if(t->quote_char && fputc(t->quote_char, fh) == EOF)
    return SV_STATUS_FAILED;

  return SV_STATUS_OK;
}



/**
 * sv_write_fields:
 * @t: sv object
 * @fh: FILE handle to write to
 * @fields: array of fields of length @count
 * @widths: array of widths of length @count (or NULL)
 * @count: number of fields
 *
 * Write a row of fields to a file handle with escaping
 *
 * A field containing the quote char cannot be written when
 * #SV_OPTION_DOUBLE_QUOTE is off and #SV_OPTION_ESCAPE_CHAR is unset.
 * A field containing the field separator or a newline cannot be written
 * when both the quote and escape chars are unset.  These are errors, and
 * any earlier fields in the row will already have been written.
 *
 * A row with one empty field is written as a quoted empty field, since a
 * blank line is skipped when read.  It cannot be written when the quote
 * char is unset, which is an error.
 *
 * Return value: #SV_STATUS_OK on success
 */
sv_status_t
sv_write_fields(sv *t, FILE* fh, char** fields, size_t *widths, size_t count)
{
  sv_status_t status = SV_STATUS_OK;
  size_t i;

  for(i = 0; i < count; i++) {
    char* field = fields[i];
    size_t width;
    if(!field)
      break;

    if(i > 0) {
      if(fputc(t->field_sep, fh) == EOF) {
        status = SV_STATUS_FAILED;
        break;
      }
    }

    width = widths ? widths[i] : strlen(field);
    if(!i && !width && (count == 1 || !fields[1])) {
      /* The only field is empty: quote it so the line is not blank */
      if(!t->quote_char ||
         fputc(t->quote_char, fh) == EOF || fputc(t->quote_char, fh) == EOF)
        status = SV_STATUS_FAILED;
    } else
      status = sv_write_field(t, fh, field, width);
    if(status != SV_STATUS_OK)
      break;
  }
  /* Only try to write newline if all previous operations were successful */
  if(status == SV_STATUS_OK) {
    if(fputc('\n', fh) == EOF) {
      status = SV_STATUS_FAILED;
    }
  }

  if(fflush(fh) == EOF)
    status = SV_STATUS_FAILED;

  return status;
}
