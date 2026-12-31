/* -*- Mode: c++; c-basic-offset: 2 -*-
 *
 * cxxtest.cc - Check that sv.h can be used from C++ with the C library
 *
 * Copyright (C) 2026, Dave Beckett http://www.dajobe.org/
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

#include <stdio.h>
#include <string.h>

#include <sv.h>
/* Included twice to check the include guard */
#include <sv.h>

struct counts {
  int rows;
  int lines;
  int errors;
};


static sv_status_t
data_callback(sv *, void *user_data, char** fields, size_t *widths,
              size_t count)
{
  counts *c = static_cast<counts*>(user_data);

  c->rows++;
  if(count != 2 || widths[0] != 3 || strcmp(fields[0], "cat") ||
     strcmp(fields[1], "sat, mat"))
    c->errors++;

  return SV_STATUS_OK;
}


static sv_status_t
line_callback(sv *, void *user_data, const char*, size_t)
{
  static_cast<counts*>(user_data)->lines++;

  return SV_STATUS_OK;
}


int
main()
{
  char input[] = "a,b\ncat,\"sat, mat\"\n";
  counts c = { 0, 0, 0 };
  sv_status_t status;

  sv *t = sv_new(&c, NULL, data_callback, ',');
  if(!t) {
    fprintf(stderr, "cxxtest: sv_new() failed\n");
    return 1;
  }

  status = sv_set_option(t, SV_OPTION_SAVE_HEADER, 1L);
  if(status == SV_STATUS_OK)
    status = sv_set_option(t, SV_OPTION_LINE_CALLBACK, line_callback);
  if(status == SV_STATUS_OK)
    status = sv_parse_chunk(t, input, strlen(input));
  if(status == SV_STATUS_OK)
    status = sv_parse_chunk(t, NULL, 0);
  sv_free(t);

  if(status != SV_STATUS_OK || c.rows != 1 || c.lines != 2 || c.errors) {
    fprintf(stderr,
            "cxxtest: FAIL status %d, %d rows, %d lines, %d bad rows\n",
            static_cast<int>(status), c.rows, c.lines, c.errors);
    return 1;
  }

  printf("cxxtest: OK\n");
  return 0;
}
