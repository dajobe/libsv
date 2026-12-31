/* -*- Mode: c; c-basic-offset: 2 -*-
 *
 * svtest.c - SV tests
 *
 * Copyright (C) 2014-2025, Dave Beckett http://www.dajobe.org/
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

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#ifdef HAVE_ERRNO_H
#include <errno.h>
#endif

#include <sv.h>


char* program;


typedef struct 
{
  char sep;
  unsigned int option;
  const char* data;
  const char** const expected;
  int columns_count;
  int rows_count;
} svtest_data_set;


/* structure used for user data callback */
typedef struct 
{
  int test_index;
  /* expected results */
  const svtest_data_set *expected;

  /* raw line */
  char* line;
  size_t line_len;
  /* processed counts */
  int columns_count;
  int rows_count;
  /* errors seen */
  int header_errors;
  int data_errors;
} svtest_context;


#define N_TESTS 42
static const char* const expected_0[4] = {"a", "b", "1", "2" };
static const char* const expected_1[4] = {"c", "d", "3", "4" };
static const char* const expected_2[4] = {"e", "f", "5", "6" };

/* test.csv */
static const char* const expected_3[6] = {"a", "b", "c", "cat", "sat", "mat" };
static const char* const expected_4[6] = {"a", "b", "c", "", "sat", "mat" };
static const char* const expected_5[6] = {"a", "b", "c", "this is", "a", "test" };
static const char* const expected_6[6] = {"a", "b", "c", "this", "is a", "test" };
static const char* const expected_7[6] = {"a", "b", "c", "this", "is", "a test" };
static const char* const expected_8[6] = {"a", "b", "c", "this,is", "a", "test" };
static const char* const expected_9[6] = {"a", "b", "c", "this", "is,a", "test" };
static const char* const expected_10[6] = {"a", "b", "c", "this", "is", "a,test" };
static const char* const expected_11[6] = {"a", "b", "c", "\"", "\"", "\"" };
static const char* const expected_12[6] = {"a", "b", "c", "\"\"", "\"\"", "\"\"" };
static const char* const expected_13[6] = {"a", "b", "c", "\"\"\"", "\"\"\"", "\"\"\"" };
static const char* const expected_14[6] = {"a", "b", "c", "quoting", "can \"be\"", "fun" };
/* https://news.ycombinator.com/item?id=7795451 */
static const char* const expected_15[15] = {"a", "b", "c", "d", "e",
   "x","\"x\"","","x\nx","x",
   "y","","","","123" };
/* inspired by https://github.com/knrz/CSV.js/blob/master/test.js */
static const char* const expected_16[8] = {"a", "b", "c", "d", "1", "2", "3,4"};
static const char* const expected_17[8] = {"a", "b", "c", "d", "1", "2", "\"3,4\""};
static const char* const expected_18[8] = {"a", "b", "c", "d", "1", "2", "3\n4"};

/* Null handling tests */
static const char* const expected_null_1[6] = {"a", "b", "c", "", "sat", "mat" };
static const char* const expected_null_2[6] = {"a", "b", "c", "", "sat", "mat" };
static const char* const expected_null_3[6] = {"a", "b", "c", "", "sat", "mat" };
static const char* const expected_null_4[6] = {"a", "b", "c", "", "sat", "mat" };
/* inspired by https://github.com/d3/d3-dsv/blob/master/test/csv-test.js */
static const char* const expected_19[6] = {"a", "b", "c",  "1",  "2", "3" };
static const char* const expected_20[6] = {"a", "b", "c", " 1", " 2", "3" };
static const char* const expected_21[6] = {"a", "b", "c",  "1",  "2", "3" };
static const char* const expected_22[6] = {"a", "b", "c",  "1",  "2", "3" };
static const char* const expected_23[2] = {"a", "\"hello\"" };
static const char* const expected_24[2] = {"a", "new\nline" };
static const char* const expected_25[2] = {"a", "new\rline" };
static const char* const expected_26[2] = {"a", "new\r\nline" };
static const char* const expected_27[12] = {"a", "b", "c",  "1",  "2", "3", "4", "5", "6", "7", "8", "9" };
static const char* const expected_28[12] = {"a", "b", "c",  "1",  "2", "3", "4", "5", "6", "7", "8", "9" };
static const char* const expected_29[12] = {"a", "b", "c",  "1",  "2", "3", "4", "5", "6", "7", "8", "9" };
static const char* const expected_30[8] = {"a", "b", "c", "d", "col 1.1", "col 1.2\\", "col 1.3\\", "col\n1.4" };
static const char* const expected_31[6] = {"a", "b", "c", "cat", "sat", "mat" };
static const char* expected_custom_A1[] = {"h", "1", NULL};
static const char* expected_custom_B2[] = {"h", "x'y", "z"};
static const char* expected_custom_B7[] = {"hdr1", "hdr2", "\"a", "b\"", "c"};
static const char* expected_custom_delimiters_only[] = {"", "", "", ""};
static const char* expected_custom_ends_with_delimiter[] = {"header1", "header2", ""};
static const char* expected_custom_crlf_eol[] = {"h1", "h2", "d1", "d2"};
static const char* expected_custom_strip_ws_empty[] = {"h1", "h2", "h3", "", "", "xyz"};
static const char* expected_custom_skip_comment_interaction[] = {"Header1", "Header2", "Data1", "Data2"};
/* Regression: header null handling with SV_OPTION_NULL_HANDLING enabled
 * Expect empty string for null header field
 */
static const char* expected_custom_header_null_enhanced[] = {"a", "", "c", "x", "y", "z"};


static const svtest_data_set svtest_data[N_TESTS + 1] = {
  { ',',  0, "a,b\n",        (const char** const)expected_0, 2, 0 },
  { '\t', 0, "a\tb",         (const char** const)expected_0, 2, 0 },
  { ',',  0, "a,b\n1,2\n",   (const char** const)expected_0, 2, 1 },
  { '\t', 0, "a\tb\n1\t2",   (const char** const)expected_0, 2, 1 },
  { '\t', 0, "c\td\n3\t4\n", (const char** const)expected_1, 2, 1 },
  { ',', SV_OPTION_STRIP_WHITESPACE, "  e\t , \tf  \n  5\t , \t 6\n", (const char** const)expected_2, 2, 1 },
  { '\t', 0, "c\td\n\n\n3\t4\n\n\n", (const char** const)expected_1, 2, 1 },
  { ',',  0, "c,d\n3,4",         (const char** const)expected_1, 2, 1 },

  /* test.csv */
  { ',',  0, "a,b,c\ncat,sat,mat\n", (const char** const)expected_3, 3, 1 },
  { ',',  0, "a,b,c\n,sat,mat\n", (const char** const)expected_4, 3, 1 },
  { ',',  0, "a,b,c\n\"this is\",a,test\n", (const char** const)expected_5, 3, 1 },
  { ',',  0, "a,b,c\nthis,\"is a\",test\n", (const char** const)expected_6, 3, 1 },
  { ',',  0, "a,b,c\nthis,is,\"a test\"\n", (const char** const)expected_7, 3, 1 },
  { ',',  0, "a,b,c\n\"this,is\",a,test\n", (const char** const)expected_8, 3, 1 },
  { ',',  0, "a,b,c\nthis,\"is,a\",test\n", (const char** const)expected_9, 3, 1 },
  { ',',  0, "a,b,c\nthis,is,\"a,test\"\n", (const char** const)expected_10, 3, 1 },
  { ',',  0, "a,b,c\n\"\"\"\",\"\"\"\",\"\"\"\"\n", (const char** const)expected_11, 3, 1 },
  { ',',  0, "a,b,c\n\"\"\"\"\"\",\"\"\"\"\"\",\"\"\"\"\"\"\n", (const char** const)expected_12, 3, 1 },
  { ',',  0, "a,b,c\n\"\"\"\"\"\"\"\",\"\"\"\"\"\"\"\",\"\"\"\"\"\"\"\"\n", (const char** const)expected_13, 3, 1 },
  { ',',  0, "a,b,c\nquoting,\"can \"\"be\"\"\",fun\n", (const char** const)expected_14, 3, 1 },
  /* https://news.ycombinator.com/item?id=7795451 */
  { ',', 0, "a,b,c,d,e\n\"x\",\"\"\"x\"\"\",,\"x\nx\",\"x\"\n\"y\",,,,123\n", (const char** const)expected_15, 5, 2 },
  /* inspired by https://github.com/knrz/CSV.js/blob/master/test.js */
  { ',', 0, "a,b,c,d\n1,2,\"3,4\"", (const char** const)expected_16, 4, 1 },
  { ',', 0, "a,b,c,d\n1,2,\"\"\"3,4\"\"\"", (const char** const)expected_17, 4, 1 },
  { ',', 0, "a,b,c,d\n1,2,\"3\n4\"", (const char** const)expected_18, 4, 1 },

  /* Inspired by https://github.com/d3/d3-dsv/blob/master/test/csv-test.js */
  /* returns the expected objects */
  { ',', 0, "a,b,c\n1,2,3\n", (const char** const)expected_19, 3, 1 },
  /* does not strip whitespace */
  { ',', 0, "a,b,c\n 1, 2,3\n", (const char** const)expected_20, 3, 1 },
  /* quoted values */
  { ',', 0, "a,b,c\n\"1\",2,3", (const char** const)expected_21, 3, 1 },
  { ',', 0, "a,b,c\n\"1\",2,3\n", (const char** const)expected_22, 3, 1 },
  /* quoted values with quotes */
  { ',', 0, "a\n\"\"\"hello\"\"\"", (const char** const)expected_23, 1, 1 },
  /* quoted values with newlines */
  { ',', 0, "a\n\"new\nline\"", (const char** const)expected_24, 1, 1 },
  { ',', 0, "a\n\"new\rline\"", (const char** const)expected_25, 1, 1 },
  { ',', 0, "a\n\"new\r\nline\"", (const char** const)expected_26, 1, 1 },
  /* Unix newlines */
  { ',', 0, "a,b,c\n1,2,3\n4,5,\"6\"\n7,8,9", (const char** const)expected_27, 3, 3 },
  /* Mac newlines */
  { ',', 0, "a,b,c\r1,2,3\r4,5,\"6\"\r7,8,9", (const char** const)expected_28, 3, 3 },
  /* DOS newlines */
  { ',', 0, "a,b,c\r\n1,2,3\r\n4,5,\"6\"\r\n7,8,9", (const char** const)expected_29, 3, 3 },

  /* \ is not a special character by default */
  { ',', 0, "a,b,c,d\ncol 1.1,col 1.2\\,\"col 1.3\\\",\"col\n1.4\"", (const char** const)expected_30, 4, 1 },

  { ',', SV_OPTION_COMMENT_PREFIX, "a,b,c\n#this is a comment\ncat,sat,mat\n", (const char** const)expected_31, 3, 1 },
  { ',', SV_OPTION_SKIP_ROWS, "skip this row\na,b,c\ncat,sat,mat\n", (const char** const)expected_3, 3, 1 },

  /* Null handling tests */
  { ',', 0, "a,b,c\n,sat,mat\n", (const char** const)expected_null_1, 3, 1 },
  { ',', 0, "a,b,c\n\"\",sat,mat\n", (const char** const)expected_null_2, 3, 1 },
  { ',', 0, "a,b,c\n\\N,sat,mat\n", (const char** const)expected_null_3, 3, 1 },
  { ',', 0, "a,b,c\nNA,sat,mat\n", (const char** const)expected_null_4, 3, 1 },

  { '\0', 0, NULL,           NULL,       0, 0 }
};


#define EXPECTED_HEADER_IX(col) (col)
#define EXPECTED_DATA_IX(row, col) (((1+row) * c->expected->columns_count) + col)


static sv_status_t
svtest_line_callback(sv *t, void *user_data, const char* line, size_t length)
{
  svtest_context *c = (svtest_context*)user_data;

  if(c->line)
    free(c->line);
  c->line = (char*)malloc(length + 1);
  if(c->line)
    memcpy(c->line, line, length + 1);

  /* This code always succeeds */
  return SV_STATUS_OK;
}



static sv_status_t
svtest_header_callback(sv *t, void *user_data,
                       char** fields, size_t *widths, size_t count)
{
  unsigned int column_i;
  svtest_context *c = (svtest_context*)user_data;

  c->columns_count = (int)count;

  for(column_i = 0; column_i < count; column_i++) {
    const char* header = fields[column_i];
    unsigned int ix = EXPECTED_HEADER_IX(column_i);
    const char* expected_header = c->expected->expected[ix];

    if(header == NULL) {
      fprintf(stderr,
              "%s: Test %d FAIL '%s' - got NULL header at column %d\n",
              program, c->test_index, c->line, column_i);
      c->header_errors++;
    } else if(strcmp(header, expected_header)) {
      fprintf(stderr,
              "%s: Test %d FAIL '%s' - got header '%s' expected '%s'\n",
              program, c->test_index, c->line, header, expected_header);
      c->header_errors++;
    }
  }

  return SV_STATUS_OK;
}


static sv_status_t
svtest_fields_callback(sv *t, void *user_data,
                       char** fields, size_t *widths, size_t count)
{
  unsigned int column_i;
  svtest_context *c = (svtest_context*)user_data;

  for(column_i = 0; column_i < count; column_i++) {
    const char* data = fields[column_i];
    unsigned int ix = EXPECTED_DATA_IX(c->rows_count, column_i);
    const char* expected_data = c->expected->expected[ix];
    unsigned int header_ix = EXPECTED_HEADER_IX(column_i);
    const char* expected_header = c->expected->expected[header_ix];

    if(!expected_data && data) {
      fprintf(stderr,
              "%s: Test %d FAIL '%s' row %d got %s value >>>%s<<< expected no data\n",
              program, c->test_index, c->line, c->rows_count,
              expected_header,
              data);
      c->data_errors++;
    } else if(data == NULL && expected_data != NULL) {
      fprintf(stderr,
              "%s: Test %d FAIL '%s' row %d got NULL value for %s expected >>>%s<<<\n",
              program, c->test_index, c->line, c->rows_count,
              expected_header,
              expected_data);
      c->data_errors++;
    } else if(data != NULL && expected_data == NULL) {
      fprintf(stderr,
              "%s: Test %d FAIL '%s' row %d got %s value >>>%s<<< expected NULL\n",
              program, c->test_index, c->line, c->rows_count,
              expected_header,
              data);
      c->data_errors++;
    } else if(data != NULL && expected_data != NULL && strcmp(data, expected_data)) {
      fprintf(stderr,
              "%s: Test %d FAIL '%s' row %d got %s value >>>%s<<< expected >>>%s<<<\n",
              program, c->test_index, c->line, c->rows_count,
              expected_header,
              data, expected_data);
      c->data_errors++;
    }
    /* If both data and expected_data are NULL, that's a success case - do nothing */
  }

  c->rows_count++;

  /* This code always succeeds */
  return SV_STATUS_OK;
}


static int svtest_run_unclosed_quote_eof(void);
static int svtest_run_custom_quote_double_quote(void);
static int svtest_run_quote_char_disabled(void);
static int svtest_run_empty_file(void);
static int svtest_run_newlines_only_file(void);
static int svtest_run_delimiters_only_file(void);
static int svtest_run_ends_with_delimiter(void);
static int svtest_run_crlf_eol(void);
static int svtest_run_strip_whitespace_empty(void);
static int svtest_run_skip_comment_interaction(void);
static int svtest_run_skip_rows_gt_total(void);
static int svtest_run_null_handling_default(void);
static int svtest_run_null_handling_enhanced(void);
static int svtest_run_null_values(void);
static int svtest_run_field_size_limit(void);
static int svtest_run_callback_errors(void);
static int svtest_run_write_fields(void);
static int svtest_run_bad_data_error(void);


static int
svtest_run_test(unsigned int test_index)
{
  svtest_context c;
  size_t data_len;
  sv *t = NULL;
  const svtest_data_set *test = &svtest_data[test_index];
  sv_status_t status;
  int rc = 0;

  memset(&c, '\0', sizeof(c));
  c.test_index = test_index;
  c.columns_count = 0;
  c.rows_count = 0;
  c.expected = test;
  c.line = NULL;

  data_len = strlen(test->data);

  t = sv_new(&c, svtest_header_callback, svtest_fields_callback, test->sep);
  if(!t) {
    fprintf(stderr, "%s: Failed to init SV library", program);
    rc = 1;
    return rc;
  }

  sv_set_option(t, SV_OPTION_LINE_CALLBACK, svtest_line_callback);

  if(test->option != 0) {
    sv_option_t opt = (sv_option_t)test->option;
    switch(opt) {
      case SV_OPTION_COMMENT_PREFIX:
        sv_set_option(t, opt, "#");
        break;

      case SV_OPTION_STRIP_WHITESPACE:
      case SV_OPTION_SKIP_ROWS:
      case SV_OPTION_NULL_HANDLING:
      case SV_OPTION_NULL_VALUES:
        sv_set_option(t, opt, 1L);
        break;

      case SV_OPTION_NONE:
      case SV_OPTION_SAVE_HEADER:
      case SV_OPTION_BAD_DATA_ERROR:
      case SV_OPTION_QUOTED_FIELDS:
      case SV_OPTION_QUOTE_CHAR:
      case SV_OPTION_LINE_CALLBACK:
      case SV_OPTION_DOUBLE_QUOTE:
      case SV_OPTION_ESCAPE_CHAR:
      case SV_OPTION_COMMENT_CALLBACK:
      case SV_OPTION_FIELD_SIZE_LIMIT:
        break;

      default:
        fprintf(stderr, "%s: Test %d ignoring unknown option %d\n",
                program, test_index, test->option);
    }
  }

  status = sv_parse_chunk(t, (char*)test->data, data_len);
  if(status != SV_STATUS_OK) {
    fprintf(stderr, "%s: Test %d FAIL - sv_parse_chunk() returned %d\n",
            program, test_index, (int)status);
    rc = 1;
    goto end_test;
  }

  status = sv_parse_chunk(t, NULL, 0);
  if(status != SV_STATUS_OK) {
      fprintf(stderr, "%s: Test %d FAIL - final sv_parse_chunk() returned %d\n",
              program, test_index, (int)status);
      rc = 1;
      goto end_test;
  }

  if(c.header_errors) {
    fprintf(stderr, "%s: Test %d FAIL '%s' - header errors\n",
            program, test_index, test->data);
    rc = 1;
  } else if(c.data_errors) {
    fprintf(stderr, "%s: Test %d FAIL '%s' - data errors\n",
            program, test_index, test->data);
    rc = 1;
  } else if(test->rows_count != c.rows_count) {
    fprintf(stderr, "%s: Test %d FAIL '%s' - saw %d records - expected %d\n",
            program, test_index, test->data, c.rows_count, test->rows_count); 
    rc = 1;
  } else {
    fprintf(stderr, "%s: Test %d OK\n",
            program, test_index);
  }

  end_test:
  if(c.line)
    free(c.line);

  sv_free(t);

  return rc;
}


static int svtest_run_skip_rows_gt_total(void) {
  svtest_context c;
  sv *t = NULL;
  svtest_data_set current_test_data = {
      .sep = ',',
      .option = 0, /* Options set manually */
      .data = "Header1,Header2\nData1,Data2",
      .expected = NULL,
      .columns_count = 0, /* Expected header columns (none) */
      .rows_count = 0     /* Expected data rows (none) */
  };
  int rc = 0;

  /* Initialize context */
  memset(&c, '\0', sizeof(c));
  c.test_index = 131; /* Options and interactions: skip rows > total */
  c.expected = &current_test_data;

  fprintf(stderr, "Running Test: Skip Rows > Total Lines...\n");

  t = sv_new(&c, svtest_header_callback, svtest_fields_callback, current_test_data.sep);
  if (!t) {
    fprintf(stderr, "%s: Test Skip Rows > Total Lines FAIL - sv_new() failed\n", program);
    return 1;
  }

  sv_set_option(t, SV_OPTION_SKIP_ROWS, 3L); /* Skip 3 rows */

  sv_parse_chunk(t, (char*)current_test_data.data, strlen(current_test_data.data));
  sv_parse_chunk(t, NULL, 0);

  if (c.header_errors != 0) {
    fprintf(stderr, "%s: Test Skip Rows > Total Lines FAIL - header errors (%d)\n", program, c.header_errors);
    rc = 1;
  }
  if (c.data_errors != 0) {
    fprintf(stderr, "%s: Test Skip Rows > Total Lines FAIL - data errors (%d)\n", program, c.data_errors);
    rc = 1;
  }
  /* c.columns_count is from header_callback, should be 0 */
  if (c.columns_count != current_test_data.columns_count) {
    fprintf(stderr, "%s: Test Skip Rows > Total Lines FAIL - got %d header columns, expected %d\n", program, c.columns_count, current_test_data.columns_count);
    rc = 1;
  }
  /* c.rows_count is from fields_callback, should be 0 */
  if (c.rows_count != current_test_data.rows_count) {
     fprintf(stderr, "%s: Test Skip Rows > Total Lines FAIL - saw %d data records, expected %d\n", program, c.rows_count, current_test_data.rows_count);
     rc = 1;
  }

  if (rc == 0) {
    fprintf(stderr, "%s: Test Skip Rows > Total Lines OK\n", program);
  }

  if (c.line) free(c.line);
  sv_free(t);

  return rc;
}


static int svtest_run_skip_comment_interaction(void) {
  svtest_context c;
  sv *t = NULL;
  svtest_data_set current_test_data = {
      .sep = ',',
      .option = 0, /* Options set manually */
      .data = "# Comment line\nHeader1,Header2\nData1,Data2",
      .expected = expected_custom_skip_comment_interaction,
      .columns_count = 2, /* Expected header columns */
      .rows_count = 1     /* Expected data rows */
  };
  int rc = 0;

  /* Initialize context */
  memset(&c, '\0', sizeof(c));
  c.test_index = 130; /* Options and interactions: skip comment interaction */
  c.expected = &current_test_data;

  fprintf(stderr, "Running Test: Skip/Comment Interaction...\n");

  t = sv_new(&c, svtest_header_callback, svtest_fields_callback, current_test_data.sep);
  if (!t) {
    fprintf(stderr, "%s: Test Skip/Comment Interaction FAIL - sv_new() failed\n", program);
    return 1;
  }

  sv_set_option(t, SV_OPTION_COMMENT_PREFIX, "#");
  sv_set_option(t, SV_OPTION_SKIP_ROWS, 1L); /* Skip 1 row */

  sv_parse_chunk(t, (char*)current_test_data.data, strlen(current_test_data.data));
  sv_parse_chunk(t, NULL, 0);

  if (c.header_errors != 0) {
    fprintf(stderr, "%s: Test Skip/Comment Interaction FAIL - header errors (%d)\n", program, c.header_errors);
    rc = 1;
  }
  if (c.data_errors != 0) {
    fprintf(stderr, "%s: Test Skip/Comment Interaction FAIL - data errors (%d)\n", program, c.data_errors);
    rc = 1;
  }
  if (c.columns_count != current_test_data.columns_count) {
    fprintf(stderr, "%s: Test Skip/Comment Interaction FAIL - got %d header columns, expected %d\n", program, c.columns_count, current_test_data.columns_count);
    rc = 1;
  }
  if (c.rows_count != current_test_data.rows_count) {
     fprintf(stderr, "%s: Test Skip/Comment Interaction FAIL - saw %d data records, expected %d\n", program, c.rows_count, current_test_data.rows_count);
     rc = 1;
  }

  if (rc == 0) {
    fprintf(stderr, "%s: Test Skip/Comment Interaction OK\n", program);
  }

  if (c.line) free(c.line);
  sv_free(t);

  return rc;
}


static int svtest_run_strip_whitespace_empty(void) {
  svtest_context c;
  sv *t = NULL;
  svtest_data_set current_test_data = {
      .sep = ',',
      /* SV_OPTION_STRIP_WHITESPACE is set via sv_set_option directly in this test */
      .option = 0,
      .data = "h1,h2,h3\n\"   \",\"  \",xyz",
      .expected = expected_custom_strip_ws_empty,
      .columns_count = 3, /* Expected header columns */
      .rows_count = 1     /* Expected data rows */
  };
  int rc = 0;

  /* Initialize context */
  memset(&c, '\0', sizeof(c));
  c.test_index = 121; /* Format handling: strip whitespace to empty */
  c.expected = &current_test_data;

  fprintf(stderr, "Running Test: Strip Whitespace to Empty...\n");

  t = sv_new(&c, svtest_header_callback, svtest_fields_callback, current_test_data.sep);
  if (!t) {
    fprintf(stderr, "%s: Test Strip Whitespace to Empty FAIL - sv_new() failed\n", program);
    return 1;
  }

  /* Enable stripping whitespace */
  sv_set_option(t, SV_OPTION_STRIP_WHITESPACE, 1L);

  sv_parse_chunk(t, (char*)current_test_data.data, strlen(current_test_data.data));
  sv_parse_chunk(t, NULL, 0); /* Finalize parsing */

  if (c.header_errors != 0) {
    fprintf(stderr, "%s: Test Strip Whitespace to Empty FAIL - header errors (%d)\n", program, c.header_errors);
    rc = 1;
  }
  if (c.data_errors != 0) {
    fprintf(stderr, "%s: Test Strip Whitespace to Empty FAIL - data errors (%d)\n", program, c.data_errors);
    rc = 1;
  }
  if (c.columns_count != current_test_data.columns_count) {
    fprintf(stderr, "%s: Test Strip Whitespace to Empty FAIL - got %d header columns, expected %d\n", program, c.columns_count, current_test_data.columns_count);
    rc = 1;
  }
  if (c.rows_count != current_test_data.rows_count) {
     fprintf(stderr, "%s: Test Strip Whitespace to Empty FAIL - saw %d data records, expected %d\n", program, c.rows_count, current_test_data.rows_count);
     rc = 1;
  }

  if (rc == 0) {
    fprintf(stderr, "%s: Test Strip Whitespace to Empty OK\n", program);
  }

  if (c.line) free(c.line);
  sv_free(t);

  return rc;
}


static int svtest_run_crlf_eol(void) {
  svtest_context c;
  sv *t = NULL;
  svtest_data_set current_test_data = {
      .sep = ',',
      .option = 0,
      .data = "h1,h2\r\nd1,d2", /* Input with CRLF */
      .expected = expected_custom_crlf_eol,
      .columns_count = 2, /* Expected header columns */
      .rows_count = 1     /* Expected data rows */
  };
  int rc = 0;

  /* Initialize context */
  memset(&c, '\0', sizeof(c));
  c.test_index = 120; /* Format handling: CRLF EOL */
  c.expected = &current_test_data;

  fprintf(stderr, "Running Test: CRLF EOL...\n");

  t = sv_new(&c, svtest_header_callback, svtest_fields_callback, current_test_data.sep);
  if (!t) {
    fprintf(stderr, "%s: Test CRLF EOL FAIL - sv_new() failed\n", program);
    return 1;
  }

  sv_parse_chunk(t, (char*)current_test_data.data, strlen(current_test_data.data));
  sv_parse_chunk(t, NULL, 0); /* Finalize parsing */

  if (c.header_errors != 0) {
    fprintf(stderr, "%s: Test CRLF EOL FAIL - header errors (%d)\n", program, c.header_errors);
    rc = 1;
  }
  if (c.data_errors != 0) {
    fprintf(stderr, "%s: Test CRLF EOL FAIL - data errors (%d)\n", program, c.data_errors);
    rc = 1;
  }
  if (c.columns_count != current_test_data.columns_count) {
    fprintf(stderr, "%s: Test CRLF EOL FAIL - got %d header columns, expected %d\n", program, c.columns_count, current_test_data.columns_count);
    rc = 1;
  }
  if (c.rows_count != current_test_data.rows_count) {
     fprintf(stderr, "%s: Test CRLF EOL FAIL - saw %d data records, expected %d\n", program, c.rows_count, current_test_data.rows_count);
     rc = 1;
  }

  if (rc == 0) {
    fprintf(stderr, "%s: Test CRLF EOL OK\n", program);
  }

  if (c.line) free(c.line);
  sv_free(t);

  return rc;
}


static int svtest_run_ends_with_delimiter(void) {
  svtest_context c;
  sv *t = NULL;
  svtest_data_set current_test_data = {
      .sep = ',',
      .option = 0,
      .data = "header1,header2,", /* Input ends with a delimiter */
      .expected = expected_custom_ends_with_delimiter,
      .columns_count = 3, /* Expected header columns */
      .rows_count = 0     /* Expected data rows */
  };
  int rc = 0;

  memset(&c, '\0', sizeof(c));
  c.test_index = 113; /* Unique ID */
  c.expected = &current_test_data;

  fprintf(stderr, "Running Test: Ends With Delimiter...\n");

  t = sv_new(&c, svtest_header_callback, svtest_fields_callback, current_test_data.sep);
  if (!t) {
    fprintf(stderr, "%s: Test Ends With Delimiter FAIL - sv_new() failed\n", program);
    return 1;
  }

  sv_parse_chunk(t, (char*)current_test_data.data, strlen(current_test_data.data));
  sv_parse_chunk(t, NULL, 0); /* Finalize parsing */

  if (c.header_errors != 0) {
    fprintf(stderr, "%s: Test Ends With Delimiter FAIL - header errors (%d)\n", program, c.header_errors);
    rc = 1;
  }
  if (c.data_errors != 0) {
    fprintf(stderr, "%s: Test Ends With Delimiter FAIL - data errors (%d)\n", program, c.data_errors);
    rc = 1;
  }
  if (c.columns_count != current_test_data.columns_count) {
    fprintf(stderr, "%s: Test Ends With Delimiter FAIL - got %d header columns, expected %d\n", program, c.columns_count, current_test_data.columns_count);
    rc = 1;
  }
  if (c.rows_count != current_test_data.rows_count) {
     fprintf(stderr, "%s: Test Ends With Delimiter FAIL - saw %d data records, expected %d\n", program, c.rows_count, current_test_data.rows_count);
     rc = 1;
  }

  if (rc == 0) {
    fprintf(stderr, "%s: Test Ends With Delimiter OK\n", program);
  }

  if (c.line) free(c.line);
  sv_free(t);

  return rc;
}


static int svtest_run_delimiters_only_file(void) {
  svtest_context c;
  sv *t = NULL;
  /* Initialize current_test_data at declaration */
  svtest_data_set current_test_data = {
      .sep = ',',
      .option = 0,
      .data = ",,,", /* Input: three commas, implying four empty fields */
      .expected = expected_custom_delimiters_only,
      .columns_count = 4, /* Expected header columns (all empty) */
      .rows_count = 0     /* Expected data rows (no data lines) */
  };
  int rc = 0;

  /* Initialize context */
  memset(&c, '\0', sizeof(c));
  c.test_index = 112; /* File handling: delimiters only file */
  c.expected = &current_test_data;

  fprintf(stderr, "Running Test: Delimiters Only File...\n");

  t = sv_new(&c, svtest_header_callback, svtest_fields_callback, current_test_data.sep);
  if (!t) {
    fprintf(stderr, "%s: Test Delimiters Only File FAIL - sv_new() failed\n", program);
    return 1;
  }

  /* Parse data */
  sv_parse_chunk(t, (char*)current_test_data.data, strlen(current_test_data.data));
  sv_parse_chunk(t, NULL, 0); /* Finalize parsing */

  /* Check results */
  if (c.header_errors != 0) {
    fprintf(stderr, "%s: Test Delimiters Only File FAIL - header errors (%d)\n", program, c.header_errors);
    rc = 1;
  }
  if (c.data_errors != 0) {
    fprintf(stderr, "%s: Test Delimiters Only File FAIL - data errors (%d)\n", program, c.data_errors);
    rc = 1;
  }
  /* c.columns_count is set by header_callback. */
  if (c.columns_count != current_test_data.columns_count) {
    fprintf(stderr, "%s: Test Delimiters Only File FAIL - got %d header columns, expected %d\n", program, c.columns_count, current_test_data.columns_count);
    rc = 1;
  }
  /* c.rows_count is set by fields_callback. */
  if (c.rows_count != current_test_data.rows_count) {
     fprintf(stderr, "%s: Test Delimiters Only File FAIL - saw %d data records, expected %d\n", program, c.rows_count, current_test_data.rows_count);
     rc = 1;
  }

  if (rc == 0) {
    fprintf(stderr, "%s: Test Delimiters Only File OK\n", program);
  }

  if (c.line) free(c.line);
  sv_free(t);

  return rc;
}


static int svtest_run_newlines_only_file(void) {
  svtest_context c;
  sv *t = NULL;
  /* Initialize current_test_data at declaration */
  svtest_data_set current_test_data = {
      .sep = ',',
      .option = 0,
      .data = "\n\n\n", /* Input: three newline characters */
      .expected = NULL,
      .columns_count = 0, /* Expected header columns */
      .rows_count = 0     /* Expected data rows (empty lines are not data rows) */
  };
  int rc = 0;

  /* Initialize context */
  memset(&c, '\0', sizeof(c));
  c.test_index = 111; /* File handling: newlines only file */
  c.expected = &current_test_data;

  fprintf(stderr, "Running Test: Newlines Only File...\n");

  t = sv_new(&c, svtest_header_callback, svtest_fields_callback, current_test_data.sep);
  if (!t) {
    fprintf(stderr, "%s: Test Newlines Only File FAIL - sv_new() failed\n", program);
    return 1;
  }

  /* Parse data */
  sv_parse_chunk(t, (char*)current_test_data.data, strlen(current_test_data.data));
  sv_parse_chunk(t, NULL, 0); /* Finalize parsing */

  /* Check results */
  if (c.header_errors != 0) {
    fprintf(stderr, "%s: Test Newlines Only File FAIL - header errors (%d)\n", program, c.header_errors);
    rc = 1;
  }
  if (c.data_errors != 0) {
    fprintf(stderr, "%s: Test Newlines Only File FAIL - data errors (%d)\n", program, c.data_errors);
    rc = 1;
  }
  if (c.columns_count != current_test_data.columns_count) {
    fprintf(stderr, "%s: Test Newlines Only File FAIL - got %d header columns, expected %d\n", program, c.columns_count, current_test_data.columns_count);
    rc = 1;
  }
  if (c.rows_count != current_test_data.rows_count) {
     fprintf(stderr, "%s: Test Newlines Only File FAIL - saw %d data records, expected %d\n", program, c.rows_count, current_test_data.rows_count);
     rc = 1;
  }

  if (rc == 0) {
    fprintf(stderr, "%s: Test Newlines Only File OK\n", program);
  }

  if (c.line) free(c.line);
  sv_free(t);

  return rc;
}


static int svtest_run_empty_file(void) {
  svtest_context c;
  sv *t = NULL;
  /* Initialize current_test_data at declaration */
  svtest_data_set current_test_data = {
      .sep = ',',
      .option = 0,
      .data = "", /* Empty string for empty file */
      .expected = NULL, /* Callbacks should not be invoked for header/data */
      .columns_count = 0, /* Expected header columns */
      .rows_count = 0     /* Expected data rows */
  };
  int rc = 0;

  /* Initialize context */
  memset(&c, '\0', sizeof(c));
  c.test_index = 110; /* File handling: empty file */
  c.expected = &current_test_data; /* Point to our specific configuration */

  fprintf(stderr, "Running Test: Empty File...\n");

  t = sv_new(&c, svtest_header_callback, svtest_fields_callback, current_test_data.sep);
  if (!t) {
    fprintf(stderr, "%s: Test Empty File FAIL - sv_new() failed\n", program);
    return 1;
  }

  /* Parse data (empty) */
  sv_parse_chunk(t, (char*)current_test_data.data, strlen(current_test_data.data));
  sv_parse_chunk(t, NULL, 0); /* Finalize parsing */

  /* Check results */
  if (c.header_errors != 0) {
    fprintf(stderr, "%s: Test Empty File FAIL - header errors (%d)\n", program, c.header_errors);
    rc = 1;
  }
  if (c.data_errors != 0) {
    fprintf(stderr, "%s: Test Empty File FAIL - data errors (%d)\n", program, c.data_errors);
    rc = 1;
  }
  /* c.columns_count is set by header_callback. If never called, it remains 0. */
  if (c.columns_count != current_test_data.columns_count) {
    fprintf(stderr, "%s: Test Empty File FAIL - got %d header columns, expected %d\n", program, c.columns_count, current_test_data.columns_count);
    rc = 1;
  }
  /* c.rows_count is set by fields_callback. If never called, it remains 0. */
  if (c.rows_count != current_test_data.rows_count) {
     fprintf(stderr, "%s: Test Empty File FAIL - saw %d data records, expected %d\n", program, c.rows_count, current_test_data.rows_count);
     rc = 1;
  }

  if (rc == 0) {
    fprintf(stderr, "%s: Test Empty File OK\n", program);
  }

  if (c.line) free(c.line); /* c.line might be allocated by svtest_line_callback if used */
  sv_free(t);

  return rc;
}


static int svtest_run_quote_char_disabled(void) {
  svtest_context c;
  sv *t = NULL;
  /* Initialize current_test_data at declaration */
  svtest_data_set current_test_data = {
      .sep = ',',
      .option = 0, /* Options are set manually below */
      .data = "hdr1,hdr2\n\"a,b\",c", /* Corrected Input: "a,b" (literal quotes), c */
      .expected = expected_custom_B7,
      .columns_count = 2, /* Expected header columns ("hdr1", "hdr2") */
      .rows_count = 1     /* Expected data rows (one row: ""a,b"", "c") */
  };
  int rc = 0;

  /* Initialize context */
  memset(&c, '\0', sizeof(c));
  c.test_index = 102; /* CSV parsing edge cases: quote char disabled */
  c.expected = &current_test_data;

  fprintf(stderr, "Running Test: Quote Char Disabled...\n");

  t = sv_new(&c, svtest_header_callback, svtest_fields_callback, current_test_data.sep);
  if (!t) {
    fprintf(stderr, "%s: Test Quote Char Disabled FAIL - sv_new() failed\n", program);
    return 1;
  }

  /* Set custom option: Disable quoting */
  sv_set_option(t, SV_OPTION_QUOTE_CHAR, '\0');

  /* Parse data */
  sv_parse_chunk(t, (char*)current_test_data.data, strlen(current_test_data.data));
  sv_parse_chunk(t, NULL, 0); /* Finalize parsing */

  /* Check results */
  if (c.header_errors != 0) {
    fprintf(stderr, "%s: Test Quote Char Disabled FAIL - header errors (%d)\n", program, c.header_errors);
    rc = 1;
  }
  if (c.data_errors != 0) {
    fprintf(stderr, "%s: Test Quote Char Disabled FAIL - data errors (%d)\n", program, c.data_errors);
    rc = 1;
  }
  if (c.columns_count != current_test_data.columns_count) {
    fprintf(stderr, "%s: Test Quote Char Disabled FAIL - got %d header columns, expected %d\n", program, c.columns_count, current_test_data.columns_count);
    rc = 1;
  }
  if (c.rows_count != current_test_data.rows_count) {
     fprintf(stderr, "%s: Test Quote Char Disabled FAIL - saw %d data records, expected %d\n", program, c.rows_count, current_test_data.rows_count);
     rc = 1;
  }

  if (rc == 0) {
    fprintf(stderr, "%s: Test Quote Char Disabled OK\n", program);
  }

  if (c.line) free(c.line);
  sv_free(t);

  return rc;
}


static int svtest_run_custom_quote_double_quote(void) {
  svtest_context c;
  sv *t = NULL;
  int rc = 0;
  /* Test data: header 'h', then one row with two fields: "x'y" and "z" */
  /* Quoted with ' and ' used as literal via '' */
  const char* test_data_str = "h\n'x''y','z'";

  svtest_data_set current_test_data = {
      .sep = ',',
      .option = 0, /* Options are set manually below */
      .data = test_data_str,
      .expected = expected_custom_B2,
      .columns_count = 1, /* Expected header columns ("h") */
      .rows_count = 1     /* Expected data rows (one row: "x'y", "z") */
  };

  /* Initialize context */
  memset(&c, '\0', sizeof(c));
  c.test_index = 101; /* CSV parsing edge cases: custom quote with double quote */
  c.expected = &current_test_data;

  fprintf(stderr, "Running Test: Quote Double Quote...\n");

  t = sv_new(&c, svtest_header_callback, svtest_fields_callback, ',');
  if (!t) {
    fprintf(stderr, "%s: Test Quote Double Quote FAIL - sv_new() failed\n", program);
    return 1;
  }

  /* Set custom options */
  sv_set_option(t, SV_OPTION_QUOTE_CHAR, '\'');
  sv_set_option(t, SV_OPTION_DOUBLE_QUOTE, 1L);

  /* Parse data */
  sv_parse_chunk(t, (char*)current_test_data.data, strlen(current_test_data.data));
  sv_parse_chunk(t, NULL, 0); /* Finalize parsing */

  /* Check results */
  if (c.header_errors != 0) {
    fprintf(stderr, "%s: Test Custom Quote Double Quote FAIL - header errors (%d)\n", program, c.header_errors);
    rc = 1;
  }
  if (c.data_errors != 0) {
    fprintf(stderr, "%s: Test Custom Quote Double Quote FAIL - data errors (%d)\n", program, c.data_errors);
    rc = 1;
  }
  if (c.columns_count != current_test_data.columns_count) {
    fprintf(stderr, "%s: Test Custom Quote Double Quote FAIL - got %d header columns, expected %d\n", program, c.columns_count, current_test_data.columns_count);
    rc = 1;
  }
  if (c.rows_count != current_test_data.rows_count) {
     fprintf(stderr, "%s: Test Custom Quote Double Quote FAIL - saw %d data records, expected %d\n", program, c.rows_count, current_test_data.rows_count);
     rc = 1;
  }

  if (rc == 0) {
    fprintf(stderr, "%s: Test Quote Double Quote OK\n", program);
  }

  if (c.line) free(c.line);
  sv_free(t);

  return rc;
}


static int
svtest_check_quote_eof(const char* name, const char* check, int actual,
                       int expected)
{
  if(actual == expected)
    return 0;

  fprintf(stderr, "%s: Quoted field EOF '%s' FAIL - %s got %d, expected %d\n",
          program, name, check, actual, expected);
  return 1;
}


static int
svtest_run_quote_eof(const char* name, const char* first, const char* second,
                     int escape, int rows, sv_status_t expected_status)
{
  svtest_context c;
  sv *t = NULL;
  int rc = 0;
  sv_status_t status;

  svtest_data_set current_test_data = {
    .sep = ',',
    .option = 0,
    .data = first,
    .expected = expected_custom_A1,
    .columns_count = 1, /* Expected header columns */
    .rows_count = rows
  };

  /* Initialize context */
  memset(&c, '\0', sizeof(c));
  c.test_index = 100;
  /* The callbacks print this borrowed label in place of a raw input line. */
  c.line = (char*)name;
  c.expected = &current_test_data;

  t = sv_new(&c, svtest_header_callback, svtest_fields_callback, current_test_data.sep);
  if (!t) {
    fprintf(stderr, "%s: Quoted field EOF '%s' FAIL - sv_new() failed\n",
            program, name);
    return 1;
  }

  if(escape) {
    status = sv_set_option(t, SV_OPTION_ESCAPE_CHAR, escape);
    if(svtest_check_quote_eof(name, "escape option status", status, SV_STATUS_OK)) {
      sv_free(t);
      return 1;
    }
  }
  status = sv_parse_chunk(t, (char*)first, strlen(first));
  rc |= svtest_check_quote_eof(name, "first chunk status", status, SV_STATUS_OK);
  if(status == SV_STATUS_OK && second) {
    status = sv_parse_chunk(t, (char*)second, strlen(second));
    rc |= svtest_check_quote_eof(name, "second chunk status", status,
                                 SV_STATUS_OK);
  }
  if(status == SV_STATUS_OK) {
    status = sv_parse_chunk(t, NULL, 0);
    rc |= svtest_check_quote_eof(name, "EOF status", status, expected_status);
  }

  rc |= svtest_check_quote_eof(name, "header errors", c.header_errors, 0);
  rc |= svtest_check_quote_eof(name, "data errors", c.data_errors, 0);
  rc |= svtest_check_quote_eof(name, "column count", c.columns_count,
                               current_test_data.columns_count);
  rc |= svtest_check_quote_eof(name, "row count", c.rows_count,
                               current_test_data.rows_count);
  sv_free(t);

  return rc;
}

static int
svtest_run_unclosed_quote_eof(void)
{
  int rc = svtest_run_quote_eof("unclosed quote", "h\n\"abc", NULL,
                                0, 0, SV_STATUS_FAILED);
  rc += svtest_run_quote_eof("unclosed quote across chunks", "h\n1\n\"a", "bc",
                             0, 1, SV_STATUS_FAILED);
  rc += svtest_run_quote_eof("newline inside open quote", "h\n1\n\"\n", NULL,
                             0, 1, SV_STATUS_FAILED);
  rc += svtest_run_quote_eof("trailing escape", "h\n\"a\\", NULL,
                             '\\', 0, SV_STATUS_FAILED);
  rc += svtest_run_quote_eof("closed quote without newline", "h\n\"1", "\"",
                             0, 1, SV_STATUS_OK);
  return rc;
}

static int svtest_run_null_handling_default(void) {
  svtest_context c;
  sv *t = NULL;
  int rc = 0;
  const char* test_data_str = "a,b,c\n,sat,mat\n";
  
  /* Set up expected data structure that the callbacks need */
  const char* expected_all[] = {"a", "b", "c", "", "sat", "mat"};
  
  svtest_data_set current_test_data = {
    .sep = ',',
    .option = 0,
    .data = test_data_str,
    .expected = expected_all,
    .columns_count = 3,
    .rows_count = 1
  };

  fprintf(stderr, "Running Test: Null Handling (Default Behavior)...\n");

  /* Initialize context */
  memset(&c, '\0', sizeof(c));
  c.test_index = 140; /* Null handling: default behavior */
  c.expected = &current_test_data;

  t = sv_new(&c, svtest_header_callback, svtest_fields_callback, ',');
  if (!t) {
    fprintf(stderr, "%s: Test Null Handling (Default) FAIL - sv_new() failed\n", program);
    return 1;
  }

  /* Parse data */
  sv_parse_chunk(t, (char*)current_test_data.data, strlen(current_test_data.data));
  sv_parse_chunk(t, NULL, 0); /* Finalize parsing */

  /* Check results */
  if (c.header_errors != 0) {
    fprintf(stderr, "%s: Test Custom Null Handling FAIL - header errors (%d)\n", program, c.header_errors);
    rc = 1;
  }
  if (c.data_errors != 0) {
    fprintf(stderr, "%s: Test Custom Null Handling FAIL - data errors (%d)\n", program, c.data_errors);
    rc = 1;
  }
  if (c.columns_count != 3) {
    fprintf(stderr, "%s: Test Custom Null Handling FAIL - got %d header columns, expected 3\n", program, c.columns_count);
    rc = 1;
  }
  if (c.rows_count != 1) {
    fprintf(stderr, "%s: Test Custom Null Handling FAIL - saw %d data rows, expected 1\n", program, c.rows_count);
    rc = 1;
  }

  if (rc == 0) {
    fprintf(stderr, "%s: Test Null Handling (Default) OK\n", program);
  }

  if (c.line) free(c.line);
  sv_free(t);

  return rc;
}

static int svtest_run_null_handling_enhanced(void) {
  svtest_context c;
  sv *t = NULL;
  int rc = 0;
  const char* test_data_str = "a,b,c\n,sat,mat\n";
  
  /* Set up expected data structure that the callbacks need */
  const char* expected_all[] = {"a", "b", "c", NULL, "sat", "mat"};
  
  svtest_data_set current_test_data = {
    .sep = ',',
    .option = 0,
    .data = test_data_str,
    .expected = expected_all,
    .columns_count = 3,
    .rows_count = 1
  };
  
  fprintf(stderr, "Running Test: Null Handling (Enhanced Behavior)...\n");

  /* Initialize context */
  memset(&c, '\0', sizeof(c));
  c.test_index = 141; /* Null handling: enhanced behavior */
  c.expected = &current_test_data;

  t = sv_new(&c, svtest_header_callback, svtest_fields_callback, ',');
  if (!t) {
    fprintf(stderr, "%s: Test Null Handling (Enhanced) FAIL - sv_new() failed\n", program);
    return 1;
  }

  /* Enable new null handling */
  sv_set_option(t, SV_OPTION_NULL_HANDLING, 1L);

  /* Parse data */
  sv_parse_chunk(t, (char*)current_test_data.data, strlen(current_test_data.data));
  sv_parse_chunk(t, NULL, 0); /* Finalize parsing */

  /* Check results */
  if (c.header_errors != 0) {
    fprintf(stderr, "%s: Test Custom Null Handling New FAIL - header errors (%d)\n", program, c.header_errors);
    rc = 1;
  }
  if (c.data_errors != 0) {
    fprintf(stderr, "%s: Test Custom Null Handling New FAIL - data errors (%d)\n", program, c.data_errors);
    rc = 1;
  }
  if (c.columns_count != 3) {
    fprintf(stderr, "%s: Test Custom Null Handling New FAIL - got %d header columns, expected 3\n", program, c.columns_count);
    rc = 1;
  }
  if (c.rows_count != 1) {
    fprintf(stderr, "%s: Test Custom Null Handling New FAIL - saw %d data rows, expected 1\n", program, c.rows_count);
    rc = 1;
  }

  if (rc == 0) {
    fprintf(stderr, "%s: Test Null Handling (Enhanced) OK\n", program);
  }

  if (c.line) free(c.line);
  sv_free(t);

  return rc;
}

/* Regression: header null in first line with NULL_HANDLING enabled.
 * Expect header[1] == "" (empty), not a crash or NULL pointer.
 */
static int svtest_run_header_null_handling_enhanced(void) {
  svtest_context c;
  sv *t = NULL;
  int rc = 0;
  const char* test_data_str = "a,,c\n" "x,y,z\n"; /* Header has empty middle field */

  svtest_data_set current_test_data = {
    .sep = ',',
    .option = 0,
    .data = test_data_str,
    .expected = expected_custom_header_null_enhanced,
    .columns_count = 3,
    .rows_count = 1
  };

  fprintf(stderr, "Running Test: Header Null Handling (Enhanced)...\n");

  memset(&c, '\0', sizeof(c));
  c.test_index = 142; /* Regression test */
  c.expected = &current_test_data;

  t = sv_new(&c, svtest_header_callback, svtest_fields_callback, ',');
  if (!t) {
    fprintf(stderr, "%s: Test Header Null Handling (Enhanced) FAIL - sv_new() failed\n", program);
    return 1;
  }

  sv_set_option(t, SV_OPTION_NULL_HANDLING, 1L);

  sv_parse_chunk(t, (char*)current_test_data.data, strlen(current_test_data.data));
  sv_parse_chunk(t, NULL, 0);

  if (c.header_errors != 0) {
    fprintf(stderr, "%s: Test Header Null Handling (Enhanced) FAIL - header errors (%d)\n", program, c.header_errors);
    rc = 1;
  }
  if (c.data_errors != 0) {
    fprintf(stderr, "%s: Test Header Null Handling (Enhanced) FAIL - data errors (%d)\n", program, c.data_errors);
    rc = 1;
  }
  if (c.columns_count != 3) {
    fprintf(stderr, "%s: Test Header Null Handling (Enhanced) FAIL - got %d header columns, expected 3\n", program, c.columns_count);
    rc = 1;
  }
  if (c.rows_count != 1) {
    fprintf(stderr, "%s: Test Header Null Handling (Enhanced) FAIL - saw %d data rows, expected 1\n", program, c.rows_count);
    rc = 1;
  }

  if (rc == 0) {
    fprintf(stderr, "%s: Test Header Null Handling (Enhanced) OK\n", program);
  }

  if (c.line) free(c.line);
  sv_free(t);
  return rc;
}

static int
svtest_run_null_values(void)
{
  static char input[] = "NA,NULL,\\N,\"NA\",missing,\"missing\",other,,\"\"\n"
                        "NA,NULL,\\N,\"NA\",missing,\"missing\",other,,\"\"\n";
  static const char* custom[] = { "unknown", "missing" };
  static const char* replacement[] = { "other" };
  static const char* null_entry[] = { NULL, "missing" };
  static const char* empty_entry[] = { "", "other" };
  static const char* expected[18];
  static const svtest_data_set test = { ',', 0, input, expected, 9, 1 };
  static const struct {
    const char* name;
    const char** values;
    int count;
    sv_status_t expected_status;
    const char* fields[9];
  } cases[] = {
    { "defaults", NULL, 0, SV_STATUS_OK,
      { NULL, NULL, NULL, NULL, "missing", "missing", "other", NULL, NULL } },
    { "zero count", custom, 0, SV_STATUS_OK,
      { "NA", "NULL", "\\N", "NA", "missing", "missing", "other", NULL, NULL } },
    { "custom", custom, 2, SV_STATUS_OK,
      { "NA", "NULL", "\\N", "NA", NULL, NULL, "other", NULL, NULL } },
    { "replacement", replacement, 1, SV_STATUS_OK,
      { "NA", "NULL", "\\N", "NA", "missing", "missing", NULL, NULL, NULL } },
    { "negative count after reset", custom, -1, SV_STATUS_FAILED,
      { "NA", "NULL", "\\N", "NA", "missing", "missing", NULL, NULL, NULL } },
    { "missing array", NULL, 1, SV_STATUS_FAILED,
      { "NA", "NULL", "\\N", "NA", "missing", "missing", NULL, NULL, NULL } },
    { "NULL entry", null_entry, 2, SV_STATUS_OK,
      { "NA", "NULL", "\\N", "NA", NULL, NULL, "other", NULL, NULL } },
    { "empty string entry", empty_entry, 2, SV_STATUS_OK,
      { "NA", "NULL", "\\N", "NA", "missing", "missing", NULL, NULL, NULL } },
    { "empty", NULL, 0, SV_STATUS_OK,
      { "NA", "NULL", "\\N", "NA", "missing", "missing", "other", NULL, NULL } }
  };
  long handling;
  unsigned int i;
  int rc = 0;

  for(handling = 0; handling <= 1; handling++) {
    svtest_context c;
    sv *t = sv_new(&c, svtest_header_callback, svtest_fields_callback, ',');
    if(!t)
      return 1;
    sv_set_option(t, SV_OPTION_NULL_HANDLING, handling);
    sv_set_option(t, SV_OPTION_LINE_CALLBACK, svtest_line_callback);

    for(i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
      unsigned int j;
      int pass;
      sv_status_t status = SV_STATUS_OK;

      for(j = 0; j < 9; j++) {
        const char* field = cases[i].fields[j];
        expected[j] = field ? field : "";
        expected[9 + j] = handling ? field : expected[j];
      }

      if(i)
        status = sv_set_option(t, SV_OPTION_NULL_VALUES, (char**)cases[i].values,
                               cases[i].count);
      if(status != cases[i].expected_status) {
        fprintf(stderr, "%s: Test Null Values '%s' FAIL - option status %d\n",
                program, cases[i].name, (int)status);
        rc = 1;
      }

      /* Parse again after reset without reapplying the option. */
      for(pass = 0; pass < 2; pass++) {
        memset(&c, 0, sizeof(c));
        c.test_index = 143 + i;
        c.expected = &test;
        if(sv_parse_chunk(t, input, sizeof(input) - 1) ||
           sv_parse_chunk(t, NULL, 0) || c.header_errors || c.data_errors ||
           c.columns_count != 9 || c.rows_count != 1) {
          fprintf(stderr, "%s: Test Null Values '%s'%s (handling %ld) FAIL\n",
                  program, cases[i].name, pass ? " after reset" : "", handling);
          rc = 1;
        }
        free(c.line);
        sv_reset(t);
      }
    }
    sv_free(t);
  }
  if(!rc)
    fprintf(stderr, "%s: Test Null Values OK\n", program);
  return rc;
}

static int svtest_run_field_size_limit(void) {
  sv *t = NULL;
  int rc = 0;
  const char* test_data_str = "a,this_field_is_too_long,c";
  size_t data_len = strlen(test_data_str);
  sv_status_t status;

  fprintf(stderr, "Running Test: Field Size Limit...\n");

  t = sv_new(NULL, NULL, NULL, ',');
  if (!t) {
    fprintf(stderr, "%s: Test Field Size Limit FAIL - sv_new() failed\n", program);
    return 1;
  }

  /* 1. Test that parsing fails with a small limit */
  sv_set_option(t, SV_OPTION_FIELD_SIZE_LIMIT, (size_t)10);
  status = sv_parse_chunk(t, (char*)test_data_str, data_len);
  if (status != SV_STATUS_FIELD_TOO_LARGE) {
    fprintf(stderr, "%s: Test Field Size Limit FAIL - expected SV_STATUS_FIELD_TOO_LARGE, got %d\n", program, status);
    rc = 1;
  }
  sv_reset(t);

  /* 2. Test that parsing succeeds with a larger limit */
  sv_set_option(t, SV_OPTION_FIELD_SIZE_LIMIT, (size_t)100);
  status = sv_parse_chunk(t, (char*)test_data_str, data_len);
  if (status != SV_STATUS_OK) {
    fprintf(stderr, "%s: Test Field Size Limit FAIL - expected SV_STATUS_OK with larger limit, got %d\n", program, status);
    rc = 1;
  }
  sv_reset(t);

  /* 3. Test that parsing succeeds with limit disabled (0) */
  sv_set_option(t, SV_OPTION_FIELD_SIZE_LIMIT, (size_t)0);
  status = sv_parse_chunk(t, (char*)test_data_str, data_len);
  if (status != SV_STATUS_OK) {
    fprintf(stderr, "%s: Test Field Size Limit FAIL - expected SV_STATUS_OK with disabled limit, got %d\n", program, status);
    rc = 1;
  }

  sv_free(t);

  if (rc == 0) {
    fprintf(stderr, "%s: Test Field Size Limit OK\n", program);
  }

  return rc;
}


typedef struct {
  sv_status_t header_status;
  sv_status_t data_status;
  sv_status_t line_status;
  sv_status_t comment_status;
  int header_calls;
  int data_calls;
  int line_calls;
  int comment_calls;
} svtest_error_cb_context;


static sv_status_t
svtest_error_header_cb(sv *t, void *user_data,
                       char** fields, size_t *widths, size_t count)
{
  svtest_error_cb_context *ctx = (svtest_error_cb_context*)user_data;
  (void)t; (void)fields; (void)widths; (void)count;
  ctx->header_calls++;
  return ctx->header_status;
}


static sv_status_t
svtest_error_data_cb(sv *t, void *user_data,
                     char** fields, size_t *widths, size_t count)
{
  svtest_error_cb_context *ctx = (svtest_error_cb_context*)user_data;
  (void)t; (void)fields; (void)widths; (void)count;
  ctx->data_calls++;
  return ctx->data_status;
}


static sv_status_t
svtest_error_line_cb(sv *t, void *user_data,
                     const char* line, size_t length)
{
  svtest_error_cb_context *ctx = (svtest_error_cb_context*)user_data;
  (void)t; (void)line; (void)length;
  ctx->line_calls++;
  return ctx->line_status;
}


static sv_status_t
svtest_error_comment_cb(sv *t, void *user_data,
                        const char* comment, size_t length)
{
  svtest_error_cb_context *ctx = (svtest_error_cb_context*)user_data;
  (void)t; (void)comment; (void)length;
  ctx->comment_calls++;
  return ctx->comment_status;
}


static int
svtest_check_header_error_case(const char *name, char sep,
                               const char *data, size_t data_len,
                               int expect_on_eof)
{
  svtest_error_cb_context ctx;
  sv *t;
  sv_status_t status;
  int rc = 0;

  memset(&ctx, 0, sizeof(ctx));
  ctx.header_status = SV_STATUS_FAILED;
  ctx.data_status = SV_STATUS_OK;

  t = sv_new(&ctx, svtest_error_header_cb, svtest_error_data_cb, sep);
  if(!t) {
    fprintf(stderr, "%s: Test Callback Errors '%s' FAIL - sv_new() failed\n",
            program, name);
    return 1;
  }

  status = sv_parse_chunk(t, (char*)data, data_len);
  if(expect_on_eof) {
    if(status != SV_STATUS_OK) {
      fprintf(stderr, "%s: Test Callback Errors '%s' FAIL - chunk returned %d, expected SV_STATUS_OK\n",
              program, name, (int)status);
      rc = 1;
    }
    status = sv_parse_chunk(t, NULL, 0);
  }

  if(status != SV_STATUS_FAILED) {
    fprintf(stderr, "%s: Test Callback Errors '%s' FAIL - returned %d, expected SV_STATUS_FAILED\n",
            program, name, (int)status);
    rc = 1;
  }
  if(ctx.header_calls != 1) {
    fprintf(stderr, "%s: Test Callback Errors '%s' FAIL - header_calls=%d, expected 1\n",
            program, name, ctx.header_calls);
    rc = 1;
  }
  if(ctx.data_calls != 0) {
    fprintf(stderr, "%s: Test Callback Errors '%s' FAIL - data_calls=%d, expected 0\n",
            program, name, ctx.data_calls);
    rc = 1;
  }
  if(sv_get_line(t) != 1) {
    fprintf(stderr, "%s: Test Callback Errors '%s' FAIL - line=%d, expected 1\n",
            program, name, sv_get_line(t));
    rc = 1;
  }
  if(sv_get_header(t, 0, NULL) != NULL) {
    fprintf(stderr, "%s: Test Callback Errors '%s' FAIL - expected NULL header after failure\n",
            program, name);
    rc = 1;
  }

  /* Verify continuing to feed input/EOF after error does not leak or crash */
  status = sv_parse_chunk(t, (char*)"x\n", 2);
  if(status != SV_STATUS_FAILED) {
    fprintf(stderr, "%s: Test Callback Errors '%s' FAIL - follow-up chunk returned %d, expected SV_STATUS_FAILED\n",
            program, name, (int)status);
    rc = 1;
  }
  (void)sv_parse_chunk(t, NULL, 0);

  sv_free(t);
  return rc;
}


static int
svtest_run_callback_errors(void)
{
  int rc = 0;
  svtest_error_cb_context ctx;
  sv *t;
  sv_status_t status;
  const char in_cell_csv[] = "\xfb\n\xfb\r";
  const char start_cell_csv[] = ",\r\xff\r";
  const char in_cell_tsv[] = "\xfd\n\xfd\n";
  const char quoted_csv[] = "\"a\"\n\"b\"\n";
  const char eof_csv[] = "a,b";
  const char line_fail_csv[] = "a,b\n1,2\n";
  const char data_fail_csv[] = "a,b\n1,2\n3,4\n";
  const char comment_fail_csv[] = "#comment\na,b\n1,2\n";

  fprintf(stderr, "Running Test: Callback Errors...\n");

  /* Header callback failure across all sv_parse_generate_row() call sites */
  rc |= svtest_check_header_error_case("header fail SV_STATE_IN_CELL csv", ',',
                                       in_cell_csv, sizeof(in_cell_csv) - 1, 0);
  rc |= svtest_check_header_error_case("header fail SV_STATE_START_CELL csv", ',',
                                       start_cell_csv, sizeof(start_cell_csv) - 1, 0);
  rc |= svtest_check_header_error_case("header fail SV_STATE_IN_CELL tsv", '\t',
                                       in_cell_tsv, sizeof(in_cell_tsv) - 1, 0);
  rc |= svtest_check_header_error_case("header fail SV_STATE_QUOTE_IN_QUOTED_CELL", ',',
                                       quoted_csv, sizeof(quoted_csv) - 1, 0);
  rc |= svtest_check_header_error_case("header fail on EOF flush", ',',
                                       eof_csv, sizeof(eof_csv) - 1, 1);

  /* Line callback failure on line 1 (with SV_FLAGS_SAVE_HEADER) */
  memset(&ctx, 0, sizeof(ctx));
  ctx.line_status = SV_STATUS_FAILED;
  t = sv_new(&ctx, svtest_error_header_cb, svtest_error_data_cb, ',');
  if(!t) {
    fprintf(stderr, "%s: Test Callback Errors 'line fail' FAIL - sv_new() failed\n", program);
    return 1;
  }
  sv_set_option(t, SV_OPTION_LINE_CALLBACK, svtest_error_line_cb);
  status = sv_parse_chunk(t, (char*)line_fail_csv, sizeof(line_fail_csv) - 1);
  if(status != SV_STATUS_FAILED || ctx.line_calls != 1 ||
     ctx.header_calls != 0 || ctx.data_calls != 0 ||
     sv_get_line(t) != 1 || sv_get_header(t, 0, NULL) != NULL) {
    fprintf(stderr, "%s: Test Callback Errors 'line fail' FAIL - status=%d line_calls=%d header_calls=%d data_calls=%d line=%d\n",
            program, (int)status, ctx.line_calls, ctx.header_calls,
            ctx.data_calls, sv_get_line(t));
    rc = 1;
  }
  /* Follow-up chunk after line callback failure must also not leak */
  status = sv_parse_chunk(t, (char*)"c,d\n", 4);
  if(status != SV_STATUS_FAILED) {
    fprintf(stderr, "%s: Test Callback Errors 'line fail follow-up' FAIL - status=%d\n",
            program, (int)status);
    rc = 1;
  }
  sv_free(t);

  /* Data callback failure on line 2 */
  memset(&ctx, 0, sizeof(ctx));
  ctx.header_status = SV_STATUS_OK;
  ctx.data_status = SV_STATUS_LINE_FIELDS;
  t = sv_new(&ctx, svtest_error_header_cb, svtest_error_data_cb, ',');
  if(!t) {
    fprintf(stderr, "%s: Test Callback Errors 'data fail' FAIL - sv_new() failed\n", program);
    return 1;
  }
  status = sv_parse_chunk(t, (char*)data_fail_csv, sizeof(data_fail_csv) - 1);
  if(status != SV_STATUS_LINE_FIELDS || ctx.header_calls != 1 ||
     ctx.data_calls != 1 || sv_get_line(t) != 2 ||
     !sv_get_header(t, 0, NULL) || strcmp(sv_get_header(t, 0, NULL), "a")) {
    fprintf(stderr, "%s: Test Callback Errors 'data fail' FAIL - status=%d header_calls=%d data_calls=%d line=%d\n",
            program, (int)status, ctx.header_calls, ctx.data_calls, sv_get_line(t));
    rc = 1;
  }
  sv_free(t);

  /* Comment callback failure */
  memset(&ctx, 0, sizeof(ctx));
  ctx.comment_status = SV_STATUS_FAILED;
  t = sv_new(&ctx, svtest_error_header_cb, svtest_error_data_cb, ',');
  if(!t) {
    fprintf(stderr, "%s: Test Callback Errors 'comment fail' FAIL - sv_new() failed\n", program);
    return 1;
  }
  sv_set_option(t, SV_OPTION_COMMENT_PREFIX, "#");
  sv_set_option(t, SV_OPTION_COMMENT_CALLBACK, svtest_error_comment_cb);
  status = sv_parse_chunk(t, (char*)comment_fail_csv, sizeof(comment_fail_csv) - 1);
  if(status != SV_STATUS_FAILED || ctx.comment_calls != 1 ||
     ctx.header_calls != 0 || ctx.data_calls != 0) {
    fprintf(stderr, "%s: Test Callback Errors 'comment fail' FAIL - status=%d comment_calls=%d header_calls=%d data_calls=%d\n",
            program, (int)status, ctx.comment_calls, ctx.header_calls, ctx.data_calls);
    rc = 1;
  }
  sv_free(t);

  if(rc == 0) {
    fprintf(stderr, "%s: Test Callback Errors OK\n", program);
  }

  return rc;
}


#define SVTEST_WRITE_MAX_FIELDS 4

typedef struct
{
  const char *name;
  char sep;
  int double_quote;
  char escape_char;
  /* fields to write; widths are only passed when use_widths is set */
  const char *fields[SVTEST_WRITE_MAX_FIELDS];
  size_t widths[SVTEST_WRITE_MAX_FIELDS];
  int use_widths;
  size_t count;
  sv_status_t expected_status;
  /* expected bytes; only checked when the write should succeed */
  const char *expected;
  size_t expected_len;
  /* parse the output and compare it to the fields */
  int read_back;
  /* unset the quote char */
  int no_quote_char;
} svtest_write_case;

#define SVTEST_BYTES(s) s, sizeof(s) - 1

static const svtest_write_case svtest_write_cases[] = {
  { "plain fields", ',', 1, '\0',
    { "a", "", "c d" }, { 0 }, 0, 3,
    SV_STATUS_OK, SVTEST_BYTES("a,,c d\n"), 1 },
  /* https://github.com/dajobe/libsv/issues/6 */
  { "separator with defaults", ',', 1, '\0',
    { "hello,world", "a\"b", "plain" }, { 0 }, 0, 3,
    SV_STATUS_OK, SVTEST_BYTES("\"hello,world\",\"a\"\"b\",plain\n"), 1 },
  { "tab separator with defaults", '\t', 1, '\0',
    { "a\tb", "c,d" }, { 0 }, 0, 2,
    SV_STATUS_OK, SVTEST_BYTES("\"a\tb\"\tc,d\n"), 1 },
  { "line breaks", ',', 1, '\0',
    { "a\nb", "c\r\nd" }, { 0 }, 0, 2,
    SV_STATUS_OK, SVTEST_BYTES("\"a\nb\",\"c\r\nd\"\n"), 1 },
  { "escape char with double quote", ',', 1, '\\',
    { "a,b", "c\\d", "e\"f" }, { 0 }, 0, 3,
    SV_STATUS_OK, SVTEST_BYTES("\"a,b\",\"c\\\\d\",\"e\"\"f\"\n"), 1 },
  { "escape char without double quote", ',', 0, '\\',
    { "a,b", "c\\d", "e\",f" }, { 0 }, 0, 3,
    SV_STATUS_OK, SVTEST_BYTES("\"a,b\",\"c\\\\d\",\"e\\\",f\"\n"), 1 },
  { "separator without double quote or escape", ',', 0, '\0',
    { "a,b", "c" }, { 0 }, 0, 2,
    SV_STATUS_OK, SVTEST_BYTES("\"a,b\",c\n"), 1 },
  { "quote without double quote or escape", ',', 0, '\0',
    { "a\",b" }, { 0 }, 0, 1,
    SV_STATUS_FAILED, NULL, 0, 0 },
  /* The parser ignores NULs in data so these cannot be read back */
  { "NUL in data", ',', 1, '\0',
    { "a\0b", "c\0,d" }, { 3, 4 }, 1, 2,
    SV_STATUS_OK, SVTEST_BYTES("a\0b,\"c\0,d\"\n"), 0 },
  { "no quote char, plain fields", ',', 0, '\0',
    { "a", "\"b\"" }, { 0 }, 0, 2,
    SV_STATUS_OK, SVTEST_BYTES("a,\"b\"\n"), 1, 1 },
  { "no quote char, escaped separator", ',', 0, '\\',
    { "a,b", ",", "c\\d" }, { 0 }, 0, 3,
    SV_STATUS_OK, SVTEST_BYTES("a\\,b,\\,,c\\\\d\n"), 1, 1 },
  { "no quote char, escaped line breaks", ',', 0, '\\',
    { "a\nb", "c\r\n", "\n" }, { 0 }, 0, 3,
    SV_STATUS_OK, SVTEST_BYTES("a\\\nb,c\\\r\\\n,\\\n\n"), 1, 1 },
  { "no quote char or escape, separator", ',', 0, '\0',
    { "a,b" }, { 0 }, 0, 1,
    SV_STATUS_FAILED, NULL, 0, 0, 1 },
  { "no quote char or escape, line break", ',', 0, '\0',
    { "a\nb" }, { 0 }, 0, 1,
    SV_STATUS_FAILED, NULL, 0, 0, 1 },
  /* https://github.com/dajobe/libsv/issues/16 */
  { "one empty field", ',', 1, '\0',
    { "" }, { 0 }, 0, 1,
    SV_STATUS_OK, SVTEST_BYTES("\"\"\n"), 1 },
  { "one empty field, tab separator", '\t', 1, '\0',
    { "" }, { 0 }, 0, 1,
    SV_STATUS_OK, SVTEST_BYTES("\"\"\n"), 1 },
  { "one empty field with width", ',', 1, '\0',
    { "a" }, { 0 }, 1, 1,
    SV_STATUS_OK, SVTEST_BYTES("\"\"\n"), 0 },
  { "one empty field without double quote or escape", ',', 0, '\0',
    { "" }, { 0 }, 0, 1,
    SV_STATUS_OK, SVTEST_BYTES("\"\"\n"), 1 },
  { "one empty field, escape char without double quote", ',', 0, '\\',
    { "" }, { 0 }, 0, 1,
    SV_STATUS_OK, SVTEST_BYTES("\"\"\n"), 1 },
  { "one empty field, then NULL", ',', 1, '\0',
    { "", NULL }, { 0 }, 0, 2,
    SV_STATUS_OK, SVTEST_BYTES("\"\"\n"), 0 },
  { "two empty fields", ',', 1, '\0',
    { "", "" }, { 0 }, 0, 2,
    SV_STATUS_OK, SVTEST_BYTES(",\n"), 1 },
  { "no fields", ',', 1, '\0',
    { NULL }, { 0 }, 0, 0,
    SV_STATUS_OK, SVTEST_BYTES("\n"), 0 },
  { "NULL only", ',', 1, '\0',
    { NULL }, { 0 }, 0, 1,
    SV_STATUS_OK, SVTEST_BYTES("\n"), 0 },
  { "no quote char, one empty field", ',', 0, '\0',
    { "" }, { 0 }, 0, 1,
    SV_STATUS_FAILED, NULL, 0, 0, 1 },
  { "no quote char, one empty field, escape char", ',', 0, '\\',
    { "" }, { 0 }, 0, 1,
    SV_STATUS_FAILED, NULL, 0, 0, 1 },
  { "no quote char, two empty fields", ',', 0, '\0',
    { "", "" }, { 0 }, 0, 2,
    SV_STATUS_OK, SVTEST_BYTES(",\n"), 1, 1 }
};

#define SVTEST_WRITE_CASES_COUNT \
  (sizeof(svtest_write_cases) / sizeof(svtest_write_cases[0]))


typedef struct
{
  const svtest_write_case *wc;
  int rows;
  int errors;
} svtest_write_context;


static sv_status_t
svtest_write_read_cb(sv *t, void *user_data,
                     char** fields, size_t *widths, size_t count)
{
  svtest_write_context *ctx = (svtest_write_context*)user_data;
  const svtest_write_case *wc = ctx->wc;
  size_t i;
  (void)t;

  ctx->rows++;
  if(count != wc->count) {
    fprintf(stderr, "%s: Test Write Fields '%s' FAIL - read back %d fields, expected %d\n",
            program, wc->name, (int)count, (int)wc->count);
    ctx->errors++;
    return SV_STATUS_OK;
  }

  for(i = 0; i < count; i++) {
    size_t len = strlen(wc->fields[i]);
    if(!fields[i] || widths[i] != len || memcmp(fields[i], wc->fields[i], len)) {
      fprintf(stderr, "%s: Test Write Fields '%s' FAIL - read back field %d as >>>%s<<<, expected >>>%s<<<\n",
              program, wc->name, (int)i, fields[i] ? fields[i] : "(NULL)",
              wc->fields[i]);
      ctx->errors++;
    }
  }

  return SV_STATUS_OK;
}


static int
svtest_check_write_case(const svtest_write_case *wc)
{
  svtest_write_context ctx;
  sv *t;
  FILE *fh;
  char buffer[256];
  size_t len;
  sv_status_t status;
  int rc = 0;

  ctx.wc = wc;
  ctx.rows = 0;
  ctx.errors = 0;

  t = sv_new(&ctx, NULL, svtest_write_read_cb, wc->sep);
  if(!t) {
    fprintf(stderr, "%s: Test Write Fields '%s' FAIL - sv_new() failed\n",
            program, wc->name);
    return 1;
  }
  sv_set_option(t, SV_OPTION_SAVE_HEADER, 0L);
  if(wc->no_quote_char)
    sv_set_option(t, SV_OPTION_QUOTE_CHAR, 0);
  sv_set_option(t, SV_OPTION_DOUBLE_QUOTE, (long)wc->double_quote);
  sv_set_option(t, SV_OPTION_ESCAPE_CHAR, (int)wc->escape_char);

  fh = tmpfile();
  if(!fh) {
    fprintf(stderr, "%s: Test Write Fields '%s' FAIL - tmpfile() failed\n",
            program, wc->name);
    sv_free(t);
    return 1;
  }

  status = sv_write_fields(t, fh, (char**)wc->fields,
                           wc->use_widths ? (size_t*)wc->widths : NULL,
                           wc->count);
  if(status != wc->expected_status) {
    fprintf(stderr, "%s: Test Write Fields '%s' FAIL - returned %d, expected %d\n",
            program, wc->name, (int)status, (int)wc->expected_status);
    rc = 1;
    goto tidy;
  }
  if(status != SV_STATUS_OK)
    goto tidy;

  rewind(fh);
  len = fread(buffer, 1, sizeof(buffer), fh);
  if(len != wc->expected_len || memcmp(buffer, wc->expected, len)) {
    size_t i;
    fprintf(stderr, "%s: Test Write Fields '%s' FAIL - wrote >>>",
            program, wc->name);
    for(i = 0; i < len; i++) {
      unsigned char c = (unsigned char)buffer[i];
      if(c < 0x20 || c > 0x7e)
        fprintf(stderr, "\\x%02x", c);
      else
        fputc(c, stderr);
    }
    fprintf(stderr, "<<< (%d bytes, expected %d)\n",
            (int)len, (int)wc->expected_len);
    rc = 1;
  }

  if(wc->read_back) {
    status = sv_parse_chunk(t, buffer, len);
    if(status == SV_STATUS_OK)
      status = sv_parse_chunk(t, NULL, 0);
    if(status != SV_STATUS_OK || ctx.rows != 1 || ctx.errors) {
      fprintf(stderr, "%s: Test Write Fields '%s' FAIL - read back status=%d rows=%d errors=%d\n",
              program, wc->name, (int)status, ctx.rows, ctx.errors);
      rc = 1;
    }
  }

 tidy:
  fclose(fh);
  sv_free(t);
  return rc;
}


static int
svtest_run_write_fields(void)
{
  int rc = 0;
  size_t i;

  fprintf(stderr, "Running Test: Write Fields...\n");

  for(i = 0; i < SVTEST_WRITE_CASES_COUNT; i++)
    rc |= svtest_check_write_case(&svtest_write_cases[i]);

  if(rc == 0)
    fprintf(stderr, "%s: Test Write Fields OK\n", program);

  return rc;
}


#define SVTEST_STRICT_MAX_FIELDS 8

typedef struct
{
  const char *name;
  char sep;
  int bad_data_error;
  /* -1 leaves option at default; 0 or 1 sets SV_OPTION_DOUBLE_QUOTE */
  int double_quote;
  int strip_whitespace;
  /* -1 leaves quote char at default '"'; 0 disables quoting; else char */
  int quote_char;
  char escape_char;
  const char *comment_prefix;
  int skip_rows;
  const char *data;
  sv_status_t expected_status;
  /* Expected rows/fields delivered before completion or failure */
  int expected_rows;
  size_t expected_fields_count;
  const char *expected_fields[SVTEST_STRICT_MAX_FIELDS];
  /* Expected comment callback invocations and first comment text (or NULL) */
  int expected_comments;
  const char *expected_comment;
} svtest_strict_case;

static const svtest_strict_case svtest_strict_cases[] = {
  /* Escape at end of input: https://github.com/dajobe/libsv/issues/10 */
  { "unfinished escape", ',', 0, -1, 0, -1, '\\', NULL, 0,
    "a,b\\", SV_STATUS_OK,
    1, 2, { "a", "b\n" }, 0, NULL },
  { "unfinished escape after a row", ',', 0, -1, 0, -1, '\\', NULL, 0,
    "a,b\n1,\\", SV_STATUS_OK,
    2, 4, { "a", "b", "1", "\n" }, 0, NULL },
  { "unfinished escape strict", ',', 1, -1, 0, -1, '\\', NULL, 0,
    "a,b\n1,2\\", SV_STATUS_FAILED,
    1, 2, { "a", "b" }, 0, NULL },
  { "unfinished escape in comment strict", ',', 1, -1, 0, -1, '\\', "#", 0,
    "a,b\n#c\\", SV_STATUS_OK,
    1, 2, { "a", "b" }, 1, "c\\" },
  { "unfinished escape in skipped row strict", ',', 1, -1, 0, -1, '\\', NULL, 1,
    "a,b\\", SV_STATUS_OK,
    0, 0, { NULL }, 0, NULL },
  { "escaped line break at end", ',', 0, -1, 0, -1, '\\', NULL, 0,
    "a,b\\\n", SV_STATUS_OK,
    1, 2, { "a", "b\n" }, 0, NULL },
  { "escaped line break at end strict", ',', 1, -1, 0, -1, '\\', NULL, 0,
    "a,b\\\n", SV_STATUS_OK,
    1, 2, { "a", "b\n" }, 0, NULL },
  /* Valid trailing line breaks with BAD_DATA_ERROR on */
  { "valid trailing CRLF", ',', 1, -1, 0, -1, '\0', NULL, 0,
    "a,b\r\n1,2\r\n", SV_STATUS_OK,
    2, 4, { "a", "b", "1", "2" }, 0, NULL },
  { "valid trailing LF", ',', 1, -1, 0, -1, '\0', NULL, 0,
    "a,b\n1,2\n", SV_STATUS_OK,
    2, 4, { "a", "b", "1", "2" }, 0, NULL },
  { "valid trailing CR", ',', 1, -1, 0, -1, '\0', NULL, 0,
    "a,b\r1,2\r", SV_STATUS_OK,
    2, 4, { "a", "b", "1", "2" }, 0, NULL },
  { "valid no trailing line break", ',', 1, -1, 0, -1, '\0', NULL, 0,
    "a,b\r\n1,2", SV_STATUS_OK,
    2, 4, { "a", "b", "1", "2" }, 0, NULL },
  { "valid blank lines at end LF", ',', 1, -1, 0, -1, '\0', NULL, 0,
    "a,b\n1,2\n\n\n", SV_STATUS_OK,
    2, 4, { "a", "b", "1", "2" }, 0, NULL },
  { "valid blank lines at end CRLF", ',', 1, -1, 0, -1, '\0', NULL, 0,
    "a,b\r\n1,2\r\n\r\n", SV_STATUS_OK,
    2, 4, { "a", "b", "1", "2" }, 0, NULL },
  { "valid blank lines only", ',', 1, -1, 0, -1, '\0', NULL, 0,
    "\n\r\n\r", SV_STATUS_OK,
    0, 0, { NULL }, 0, NULL },
  { "valid empty input", ',', 1, -1, 0, -1, '\0', NULL, 0,
    "", SV_STATUS_OK,
    0, 0, { NULL }, 0, NULL },
  { "valid comment line at end LF", ',', 1, -1, 0, -1, '\0', "#", 0,
    "a,b\n1,2\n# trailing comment\n", SV_STATUS_OK,
    2, 4, { "a", "b", "1", "2" }, 1, " trailing comment" },
  { "valid comment line at end CRLF", ',', 1, -1, 0, -1, '\0', "#", 0,
    "a,b\r\n1,2\r\n# trailing comment\r\n", SV_STATUS_OK,
    2, 4, { "a", "b", "1", "2" }, 1, " trailing comment" },
  { "valid comment line at end no EOL", ',', 1, -1, 0, -1, '\0', "#", 0,
    "a,b\n1,2\n# trailing comment", SV_STATUS_OK,
    2, 4, { "a", "b", "1", "2" }, 1, " trailing comment" },
  { "valid comment only", ',', 1, -1, 0, -1, '\0', "#", 0,
    "# only comment\n", SV_STATUS_OK,
    0, 0, { NULL }, 1, " only comment" },

  /* Comments and skipped rows with malformed quoting are never errors */
  { "valid comment with quotes no EOL", ',', 1, -1, 0, -1, '\0', "#", 0,
    "# it's \"x\"y", SV_STATUS_OK,
    0, 0, { NULL }, 1, " it's \"x\"y" },
  { "valid comment with quotes before header", ',', 1, -1, 0, -1, '\0', "#", 0,
    "#\"x\"\na,b", SV_STATUS_OK,
    1, 2, { "a", "b" }, 1, "\"x\"" },
  { "valid comment with sep and text after quote", ',', 1, -1, 0, -1, '\0', "#", 0,
    "#,\"x\"y\na,b", SV_STATUS_OK,
    1, 2, { "a", "b" }, 1, ",\"x\"y" },
  { "valid comment with quotes after header", ',', 1, -1, 0, -1, '\0', "#", 0,
    "a,b\n# note \"q\"\n", SV_STATUS_OK,
    1, 2, { "a", "b" }, 1, " note \"q\"" },
  { "valid comment prefix containing quote", ',', 1, -1, 0, -1, '\0', "a\"b", 0,
    "a\"b\na,b", SV_STATUS_OK,
    1, 2, { "a", "b" }, 1, "" },
  { "valid skipped row with unquoted quote", ',', 1, -1, 0, -1, '\0', NULL, 1,
    "x\"y\na,b", SV_STATUS_OK,
    1, 2, { "a", "b" }, 0, NULL },
  { "valid skipped row with text after quote", ',', 1, -1, 0, -1, '\0', NULL, 1,
    "\"x\"y\na,b", SV_STATUS_OK,
    1, 2, { "a", "b" }, 0, NULL },
  { "strict fail malformed data row after comment", ',', 1, -1, 0, -1, '\0', "#", 0,
    "a,b\n# note \"q\"\nx\"y,z\n", SV_STATUS_FAILED,
    1, 2, { "a", "b" }, 1, " note \"q\"" },
  { "strict fail malformed data row after comment before header", ',', 1, -1, 0, -1, '\0', "#", 0,
    "# note \"q\"\na,b\n\"x\"y,z\n", SV_STATUS_FAILED,
    1, 2, { "a", "b" }, 1, " note \"q\"" },
  { "strict fail malformed data row after quote comment prefix", ',', 1, -1, 0, -1, '\0', "a\"b", 0,
    "a\"b note\na,b\n1\"2,3\n", SV_STATUS_FAILED,
    1, 2, { "a", "b" }, 1, " note" },
  { "strict fail malformed data row after skipped row", ',', 1, -1, 0, -1, '\0', NULL, 1,
    "x\"y\na,b\n\"1\"2,3\n", SV_STATUS_FAILED,
    1, 2, { "a", "b" }, 0, NULL },
  { "strict fail malformed data row EOF after skipped row", ',', 1, -1, 0, -1, '\0', NULL, 1,
    "\"x\"y\na,b\n1\"2,3", SV_STATUS_FAILED,
    1, 2, { "a", "b" }, 0, NULL },

  /* Valid quoting and escaping with BAD_DATA_ERROR on */
  { "valid doubled quotes", ',', 1, 1, 0, -1, '\0', NULL, 0,
    "a,b\n\"x\"\"y\",\"\"\"\"\n", SV_STATUS_OK,
    2, 4, { "a", "b", "x\"y", "\"" }, 0, NULL },
  { "valid doubled quotes EOF", ',', 1, 1, 0, -1, '\0', NULL, 0,
    "a,b\n\"x\"\"y\",\"z\"", SV_STATUS_OK,
    2, 4, { "a", "b", "x\"y", "z" }, 0, NULL },
  { "valid empty quoted field double quote on", ',', 1, 1, 0, -1, '\0', NULL, 0,
    "a,b\n\"\",\"x\"\n", SV_STATUS_OK,
    2, 4, { "a", "b", "", "x" }, 0, NULL },
  { "valid empty quoted field double quote off", ',', 1, 0, 0, -1, '\0', NULL, 0,
    "a,b\n\"\",\"x\"\n", SV_STATUS_OK,
    2, 4, { "a", "b", "", "x" }, 0, NULL },
  { "valid quoted fields double quote off EOF", ',', 1, 0, 0, -1, '\0', NULL, 0,
    "a,b\n\"x\",\"y\"", SV_STATUS_OK,
    2, 4, { "a", "b", "x", "y" }, 0, NULL },
  { "valid escaped quote in quoted field double quote on", ',', 1, 1, 0, -1, '\\', NULL, 0,
    "a,b\n\"x\\\"y\",\"z\\\\w\"\n", SV_STATUS_OK,
    2, 4, { "a", "b", "x\"y", "z\\w" }, 0, NULL },
  { "valid escaped quote in quoted field double quote off", ',', 1, 0, 0, -1, '\\', NULL, 0,
    "a,b\n\"x\\\"y\",\"z\\\\w\"\n", SV_STATUS_OK,
    2, 4, { "a", "b", "x\"y", "z\\w" }, 0, NULL },
  { "valid escaped quote in unquoted field", ',', 1, 1, 0, -1, '\\', NULL, 0,
    "a,b\nx\\\"y,\\\"z\n", SV_STATUS_OK,
    2, 4, { "a", "b", "x\"y", "\"z" }, 0, NULL },
  { "valid custom quote char with double quote on", ',', 1, 1, 0, '\'', '\0', NULL, 0,
    "a,b\n'x''y',z\"w\n", SV_STATUS_OK,
    2, 4, { "a", "b", "x'y", "z\"w" }, 0, NULL },
  { "valid custom quote char with double quote off", ',', 1, 0, 0, '\'', '\0', NULL, 0,
    "a,b\n'x',y\"z\n", SV_STATUS_OK,
    2, 4, { "a", "b", "x", "y\"z" }, 0, NULL },

  /* Quoting disabled (quote char NUL): quotes are ordinary text */
  { "valid quoting disabled", ',', 1, -1, 0, 0, '\0', NULL, 0,
    "a,b\n\"x\"y,x\"y\n", SV_STATUS_OK,
    2, 4, { "a", "b", "\"x\"y", "x\"y" }, 0, NULL },
  { "valid quoting disabled unclosed quote", ',', 1, -1, 0, 0, '\0', NULL, 0,
    "a,b\n\"unclosed,1\n", SV_STATUS_OK,
    2, 4, { "a", "b", "\"unclosed", "1" }, 0, NULL },

  /* Whitespace around quoted fields with STRIP_WHITESPACE on */
  { "valid strip whitespace double quote on", ',', 1, 1, 1, -1, '\0', NULL, 0,
    "a,b\n \"x\" , \"y\" \n", SV_STATUS_OK,
    2, 4, { "a", "b", "x", "y" }, 0, NULL },
  { "valid strip whitespace double quote off", ',', 1, 0, 1, -1, '\0', NULL, 0,
    "a,b\n \"x\" , \"y\" \r\n", SV_STATUS_OK,
    2, 4, { "a", "b", "x", "y" }, 0, NULL },
  { "valid strip whitespace tabs EOF", ',', 1, 1, 1, -1, '\0', NULL, 0,
    "a,b\n\t\"x\"\t,\t\"y\"\t", SV_STATUS_OK,
    2, 4, { "a", "b", "x", "y" }, 0, NULL },
  { "valid strip whitespace TSV", '\t', 1, 1, 1, -1, '\0', NULL, 0,
    "a\tb\n \"x\" \t \"y\" \n", SV_STATUS_OK,
    2, 4, { "a", "b", "x", "y" }, 0, NULL },

  /* Malformed: text after closing quote (double quote on) */
  { "strict fail text after closing quote dq on", ',', 1, 1, 0, -1, '\0', NULL, 0,
    "a,b\n\"x\"y,z\n", SV_STATUS_FAILED,
    1, 2, { "a", "b" }, 0, NULL },
  { "nonstrict ok text after closing quote dq on", ',', 0, 1, 0, -1, '\0', NULL, 0,
    "a,b\n\"x\"y,z\n", SV_STATUS_OK,
    2, 4, { "a", "b", "xy", "z" }, 0, NULL },
  { "strict fail text after empty quoted field dq on", ',', 1, 1, 0, -1, '\0', NULL, 0,
    "a,b\n\"\"y,z\n", SV_STATUS_FAILED,
    1, 2, { "a", "b" }, 0, NULL },
  { "nonstrict ok text after empty quoted field dq on", ',', 0, 1, 0, -1, '\0', NULL, 0,
    "a,b\n\"\"y,z\n", SV_STATUS_OK,
    2, 4, { "a", "b", "y", "z" }, 0, NULL },
  { "strict fail space after closing quote no strip", ',', 1, 1, 0, -1, '\0', NULL, 0,
    "a,b\n\"x\" ,z\n", SV_STATUS_FAILED,
    1, 2, { "a", "b" }, 0, NULL },
  { "nonstrict ok space after closing quote no strip", ',', 0, 1, 0, -1, '\0', NULL, 0,
    "a,b\n\"x\" ,z\n", SV_STATUS_OK,
    2, 4, { "a", "b", "x ", "z" }, 0, NULL },
  { "strict fail text after closing quote EOF", ',', 1, 1, 0, -1, '\0', NULL, 0,
    "a,b\n\"x\"y", SV_STATUS_FAILED,
    1, 2, { "a", "b" }, 0, NULL },
  { "nonstrict ok text after closing quote EOF", ',', 0, 1, 0, -1, '\0', NULL, 0,
    "a,b\n\"x\"y", SV_STATUS_OK,
    2, 3, { "a", "b", "xy" }, 0, NULL },

  /* Malformed: text after closing quote (double quote off) */
  { "strict fail text after closing quote dq off", ',', 1, 0, 0, -1, '\0', NULL, 0,
    "a,b\n\"x\"y,z\n", SV_STATUS_FAILED,
    1, 2, { "a", "b" }, 0, NULL },
  { "nonstrict ok text after closing quote dq off", ',', 0, 0, 0, -1, '\0', NULL, 0,
    "a,b\n\"x\"y,z\n", SV_STATUS_OK,
    2, 4, { "a", "b", "xy", "z" }, 0, NULL },
  { "strict fail doubled quote when dq off", ',', 1, 0, 0, -1, '\0', NULL, 0,
    "a,b\n\"x\"\"y\",z\n", SV_STATUS_FAILED,
    1, 2, { "a", "b" }, 0, NULL },
  { "nonstrict ok doubled quote when dq off", ',', 0, 0, 0, -1, '\0', NULL, 0,
    "a,b\n\"x\"\"y\",z\n", SV_STATUS_OK,
    2, 4, { "a", "b", "x\"y\"", "z" }, 0, NULL },
  { "strict fail escape after closing quote dq off", ',', 1, 0, 0, -1, '\\', NULL, 0,
    "a,b\n\"x\"\\y,z\n", SV_STATUS_FAILED,
    1, 2, { "a", "b" }, 0, NULL },
  { "nonstrict ok escape after closing quote dq off", ',', 0, 0, 0, -1, '\\', NULL, 0,
    "a,b\n\"x\"\\y,z\n", SV_STATUS_OK,
    2, 4, { "a", "b", "xy", "z" }, 0, NULL },
  { "strict fail space after closing quote dq off no strip", ',', 1, 0, 0, -1, '\0', NULL, 0,
    "a,b\n\"x\" ,z\n", SV_STATUS_FAILED,
    1, 2, { "a", "b" }, 0, NULL },
  { "nonstrict ok space after closing quote dq off no strip", ',', 0, 0, 0, -1, '\0', NULL, 0,
    "a,b\n\"x\" ,z\n", SV_STATUS_OK,
    2, 4, { "a", "b", "x ", "z" }, 0, NULL },

  /* Malformed: text or quote after whitespace following closing quote */
  { "strict fail strip ws text after closing quote dq on", ',', 1, 1, 1, -1, '\0', NULL, 0,
    "a,b\n\"x\" y,z\n", SV_STATUS_FAILED,
    1, 2, { "a", "b" }, 0, NULL },
  { "nonstrict ok strip ws text after closing quote dq on", ',', 0, 1, 1, -1, '\0', NULL, 0,
    "a,b\n\"x\" y,z\n", SV_STATUS_OK,
    2, 4, { "a", "b", "x y", "z" }, 0, NULL },
  { "strict fail strip ws quote after closing quote dq on", ',', 1, 1, 1, -1, '\0', NULL, 0,
    "a,b\n\"x\" \"y\",z\n", SV_STATUS_FAILED,
    1, 2, { "a", "b" }, 0, NULL },
  { "nonstrict ok strip ws quote after closing quote dq on", ',', 0, 1, 1, -1, '\0', NULL, 0,
    "a,b\n\"x\" \"y\",z\n", SV_STATUS_OK,
    2, 4, { "a", "b", "x \"y\"", "z" }, 0, NULL },
  { "strict fail strip ws text after closing quote dq off", ',', 1, 0, 1, -1, '\0', NULL, 0,
    "a,b\n\"x\" y,z\n", SV_STATUS_FAILED,
    1, 2, { "a", "b" }, 0, NULL },
  { "nonstrict ok strip ws text after closing quote dq off", ',', 0, 0, 1, -1, '\0', NULL, 0,
    "a,b\n\"x\" y,z\n", SV_STATUS_OK,
    2, 4, { "a", "b", "x y", "z" }, 0, NULL },

  /* Malformed: unescaped quote inside unquoted field */
  { "strict fail quote in unquoted field dq on", ',', 1, 1, 0, -1, '\0', NULL, 0,
    "a,b\nx\"y,z\n", SV_STATUS_FAILED,
    1, 2, { "a", "b" }, 0, NULL },
  { "nonstrict ok quote in unquoted field dq on", ',', 0, 1, 0, -1, '\0', NULL, 0,
    "a,b\nx\"y,z\n", SV_STATUS_OK,
    2, 4, { "a", "b", "x\"y", "z" }, 0, NULL },
  { "strict fail quote in unquoted field dq off", ',', 1, 0, 0, -1, '\0', NULL, 0,
    "a,b\nx\"y,z\n", SV_STATUS_FAILED,
    1, 2, { "a", "b" }, 0, NULL },
  { "nonstrict ok quote in unquoted field dq off", ',', 0, 0, 0, -1, '\0', NULL, 0,
    "a,b\nx\"y,z\n", SV_STATUS_OK,
    2, 4, { "a", "b", "x\"y", "z" }, 0, NULL },
  { "strict fail quote at end of unquoted field", ',', 1, 1, 0, -1, '\0', NULL, 0,
    "a,b\nx\",z\n", SV_STATUS_FAILED,
    1, 2, { "a", "b" }, 0, NULL },
  { "nonstrict ok quote at end of unquoted field", ',', 0, 1, 0, -1, '\0', NULL, 0,
    "a,b\nx\",z\n", SV_STATUS_OK,
    2, 4, { "a", "b", "x\"", "z" }, 0, NULL },
  { "strict fail leading space before quote no strip", ',', 1, 1, 0, -1, '\0', NULL, 0,
    "a,b\n \"x\",z\n", SV_STATUS_FAILED,
    1, 2, { "a", "b" }, 0, NULL },
  { "nonstrict ok leading space before quote no strip", ',', 0, 1, 0, -1, '\0', NULL, 0,
    "a,b\n \"x\",z\n", SV_STATUS_OK,
    2, 4, { "a", "b", " \"x\"", "z" }, 0, NULL },
  { "strict fail unescaped quote in header", ',', 1, 1, 0, -1, '\0', NULL, 0,
    "a\"b,c\n1,2\n", SV_STATUS_FAILED,
    0, 0, { NULL }, 0, NULL },
  { "nonstrict ok unescaped quote in header", ',', 0, 1, 0, -1, '\0', NULL, 0,
    "a\"b,c\n1,2\n", SV_STATUS_OK,
    2, 4, { "a\"b", "c", "1", "2" }, 0, NULL },
  { "strict fail unescaped quote in single row EOF", ',', 1, 1, 0, -1, '\0', NULL, 0,
    "x\"y", SV_STATUS_FAILED,
    0, 0, { NULL }, 0, NULL },
  { "strict fail text after quote in single row EOF", ',', 1, 1, 0, -1, '\0', NULL, 0,
    "\"x\"y", SV_STATUS_FAILED,
    0, 0, { NULL }, 0, NULL },
  { "strict fail unescaped quote with escape char set", ',', 1, 1, 0, -1, '\\', NULL, 0,
    "a,b\nx\"y,z\n", SV_STATUS_FAILED,
    1, 2, { "a", "b" }, 0, NULL },
  { "nonstrict ok unescaped quote with escape char set", ',', 0, 1, 0, -1, '\\', NULL, 0,
    "a,b\nx\"y,z\n", SV_STATUS_OK,
    2, 4, { "a", "b", "x\"y", "z" }, 0, NULL },
  { "strict fail custom quote in unquoted field", ',', 1, 0, 0, '\'', '\0', NULL, 0,
    "a,b\nx'y,z\n", SV_STATUS_FAILED,
    1, 2, { "a", "b" }, 0, NULL },
  { "nonstrict ok custom quote in unquoted field", ',', 0, 0, 0, '\'', '\0', NULL, 0,
    "a,b\nx'y,z\n", SV_STATUS_OK,
    2, 4, { "a", "b", "x'y", "z" }, 0, NULL },
  { "strict fail custom quote text after closing quote", ',', 1, 0, 0, '\'', '\0', NULL, 0,
    "a,b\n'x'y,z\n", SV_STATUS_FAILED,
    1, 2, { "a", "b" }, 0, NULL },
  { "nonstrict ok custom quote text after closing quote", ',', 0, 0, 0, '\'', '\0', NULL, 0,
    "a,b\n'x'y,z\n", SV_STATUS_OK,
    2, 4, { "a", "b", "xy", "z" }, 0, NULL }
};

#define SVTEST_STRICT_CASES_COUNT \
  (sizeof(svtest_strict_cases) / sizeof(svtest_strict_cases[0]))


typedef struct
{
  const svtest_strict_case *sc;
  int check_callbacks;
  int rows;
  int line_calls;
  int comments_seen;
  size_t fields_seen;
  int errors;
} svtest_strict_context;


static sv_status_t
svtest_strict_row_cb(sv *t, void *user_data,
                     char** fields, size_t *widths, size_t count)
{
  svtest_strict_context *ctx = (svtest_strict_context*)user_data;
  const svtest_strict_case *sc = ctx->sc;
  size_t i;
  (void)t;

  ctx->rows++;
  if(!ctx->check_callbacks)
    return SV_STATUS_OK;

  for(i = 0; i < count; i++) {
    size_t ix = ctx->fields_seen++;
    if(ix >= sc->expected_fields_count) {
      fprintf(stderr, "%s: Test Bad Data Error '%s' FAIL - extra field %d >>>%s<<<\n",
              program, sc->name, (int)ix, fields[i] ? fields[i] : "(NULL)");
      ctx->errors++;
      continue;
    }
    if(!fields[i] || widths[i] != strlen(sc->expected_fields[ix]) ||
       strcmp(fields[i], sc->expected_fields[ix])) {
      fprintf(stderr, "%s: Test Bad Data Error '%s' FAIL - field %d got >>>%s<<<, expected >>>%s<<<\n",
              program, sc->name, (int)ix, fields[i] ? fields[i] : "(NULL)",
              sc->expected_fields[ix]);
      ctx->errors++;
    }
  }

  return SV_STATUS_OK;
}


static sv_status_t
svtest_strict_line_cb(sv *t, void *user_data, const char* line, size_t length)
{
  svtest_strict_context *ctx = (svtest_strict_context*)user_data;
  (void)t;
  (void)line;
  (void)length;

  ctx->line_calls++;
  return SV_STATUS_OK;
}


static sv_status_t
svtest_strict_comment_cb(sv *t, void *user_data,
                         const char* comment, size_t length)
{
  svtest_strict_context *ctx = (svtest_strict_context*)user_data;
  const svtest_strict_case *sc = ctx->sc;
  (void)t;

  ctx->comments_seen++;
  if(!ctx->check_callbacks)
    return SV_STATUS_OK;

  if(ctx->comments_seen == 1 && sc->expected_comment) {
    if(length != strlen(sc->expected_comment) ||
       memcmp(comment, sc->expected_comment, length)) {
      fprintf(stderr, "%s: Test Bad Data Error '%s' FAIL - comment got >>>%.*s<<<, expected >>>%s<<<\n",
              program, sc->name, (int)length, comment, sc->expected_comment);
      ctx->errors++;
    }
  }

  return SV_STATUS_OK;
}


static int
svtest_check_strict_case(const svtest_strict_case *sc, int one_byte_chunks)
{
  svtest_strict_context ctx;
  sv *t;
  sv_status_t status = SV_STATUS_OK;
  size_t len = strlen(sc->data);
  const char *mode = one_byte_chunks ? "1-byte" : "whole";
  int rc = 0;

  memset(&ctx, 0, sizeof(ctx));
  ctx.sc = sc;
  ctx.check_callbacks = 1;

  t = sv_new(&ctx, svtest_strict_row_cb, svtest_strict_row_cb, sc->sep);
  if(!t) {
    fprintf(stderr, "%s: Test Bad Data Error '%s' (%s) FAIL - sv_new() failed\n",
            program, sc->name, mode);
    return 1;
  }

  sv_set_option(t, SV_OPTION_BAD_DATA_ERROR, (long)sc->bad_data_error);
  sv_set_option(t, SV_OPTION_LINE_CALLBACK, svtest_strict_line_cb);
  if(sc->quote_char >= 0)
    sv_set_option(t, SV_OPTION_QUOTE_CHAR, sc->quote_char);
  if(sc->double_quote >= 0)
    sv_set_option(t, SV_OPTION_DOUBLE_QUOTE, (long)sc->double_quote);
  if(sc->strip_whitespace)
    sv_set_option(t, SV_OPTION_STRIP_WHITESPACE, 1L);
  if(sc->escape_char)
    sv_set_option(t, SV_OPTION_ESCAPE_CHAR, (int)sc->escape_char);
  if(sc->comment_prefix) {
    sv_set_option(t, SV_OPTION_COMMENT_PREFIX, (char*)sc->comment_prefix);
    sv_set_option(t, SV_OPTION_COMMENT_CALLBACK, svtest_strict_comment_cb);
  }
  if(sc->skip_rows)
    sv_set_option(t, SV_OPTION_SKIP_ROWS, sc->skip_rows);

  if(one_byte_chunks && len > 0) {
    size_t i;
    for(i = 0; i < len && status == SV_STATUS_OK; i++)
      status = sv_parse_chunk(t, (char*)(sc->data + i), 1);
  } else if(len > 0) {
    status = sv_parse_chunk(t, (char*)sc->data, len);
  }

  if(status == SV_STATUS_OK)
    status = sv_parse_chunk(t, NULL, 0);

  if(status != sc->expected_status) {
    fprintf(stderr, "%s: Test Bad Data Error '%s' (%s) FAIL - returned %d, expected %d\n",
            program, sc->name, mode, (int)status, (int)sc->expected_status);
    rc = 1;
  }
  if(ctx.rows != sc->expected_rows ||
     ctx.line_calls != sc->expected_rows ||
     ctx.fields_seen != sc->expected_fields_count ||
     ctx.comments_seen != sc->expected_comments ||
     ctx.errors != 0) {
    fprintf(stderr, "%s: Test Bad Data Error '%s' (%s) FAIL - rows=%d (expected %d) lines=%d fields=%d (expected %d) comments=%d (expected %d) errors=%d\n",
            program, sc->name, mode, ctx.rows, sc->expected_rows,
            ctx.line_calls, (int)ctx.fields_seen,
            (int)sc->expected_fields_count, ctx.comments_seen,
            sc->expected_comments, ctx.errors);
    rc = 1;
  }

  if(sc->expected_status == SV_STATUS_FAILED && status == SV_STATUS_FAILED) {
    int rows_before_eof = ctx.rows;
    int lines_before_eof = ctx.line_calls;

    if(sc->expected_rows == 0 && sv_get_header(t, 0, NULL) != NULL) {
      fprintf(stderr, "%s: Test Bad Data Error '%s' (%s) FAIL - unexpected header saved after failure\n",
              program, sc->name, mode);
      rc = 1;
    }

    /* A follow-up EOF after a malformed row must not deliver that row */
    (void)sv_parse_chunk(t, NULL, 0);
    if(ctx.rows != rows_before_eof || ctx.line_calls != lines_before_eof) {
      fprintf(stderr, "%s: Test Bad Data Error '%s' (%s) FAIL - follow-up EOF delivered malformed row (rows %d->%d, lines %d->%d)\n",
              program, sc->name, mode, rows_before_eof, ctx.rows,
              lines_before_eof, ctx.line_calls);
      rc = 1;
    }

    /* Further calls after an error must not crash or leak, and reset works */
    ctx.check_callbacks = 0;
    (void)sv_parse_chunk(t, (char*)"more,data\n", 10);
    (void)sv_parse_chunk(t, NULL, 0);

    sv_reset(t);
    ctx.rows = 0;
    ctx.line_calls = 0;
    status = sv_parse_chunk(t, (char*)"h1,h2\n1,2\n3,4\n", 14);
    if(status == SV_STATUS_OK)
      status = sv_parse_chunk(t, NULL, 0);
    if(status != SV_STATUS_OK || ctx.rows != (3 - sc->skip_rows)) {
      fprintf(stderr, "%s: Test Bad Data Error '%s' (%s) FAIL - parse after reset status=%d rows=%d (expected %d)\n",
              program, sc->name, mode, (int)status, ctx.rows,
              3 - sc->skip_rows);
      rc = 1;
    }
  }

  sv_free(t);
  return rc;
}


static int
svtest_run_bad_data_error(void)
{
  int rc = 0;
  size_t i;

  fprintf(stderr, "Running Test: Bad Data Error...\n");

  for(i = 0; i < SVTEST_STRICT_CASES_COUNT; i++) {
    rc |= svtest_check_strict_case(&svtest_strict_cases[i], 0);
    rc |= svtest_check_strict_case(&svtest_strict_cases[i], 1);
  }

  if(rc == 0)
    fprintf(stderr, "%s: Test Bad Data Error OK\n", program);

  return rc;
}


#define MAX_TEST_INDEX (N_TESTS-1)

int
main(int argc, char *argv[])
{
  char *p;
  int rc = 0;
  unsigned int test_index;

  program = argv[0];
  if((p = strrchr(program, '/')))
    program = p + 1;
  else if((p = strrchr(program, '\\')))
    program = p + 1;
  argv[0] = program;

  if(argc < 1 || argc > 2) {
    fprintf(stderr, "USAGE: %s [TEST-INDEX 1..%d]\n", program, MAX_TEST_INDEX);
    rc = 1;
    goto tidy;
  }

  if(argc == 2) {
    test_index = atoi(argv[1]);
    if(test_index < 1 || test_index > MAX_TEST_INDEX) {
      fprintf(stderr, "%s: Test arg '%s' not in range 1..%d\n", program,
              argv[1], MAX_TEST_INDEX);
      rc = 1;
      goto tidy;
    }
    rc = svtest_run_test(test_index);
  } else {
    /* run all tests */

    for(test_index = 0; test_index < N_TESTS; test_index++) {
      int test_rc;

      test_rc = svtest_run_test(test_index);
      if(test_rc > 0) {
        /* error */
        rc++;
      } else if (test_rc < 0) {
        /* failure; do not run any more tests */
        rc = 1;
        break;
      }
    }
    /* Add the custom test call AFTER the loop */
    if (svtest_run_unclosed_quote_eof() != 0) {
      rc++;
    }
    if (svtest_run_custom_quote_double_quote() != 0) {
      rc++;
    }
    if (svtest_run_quote_char_disabled() != 0) {
      rc++;
    }
    if (svtest_run_empty_file() != 0) {
      rc++;
    }
    if (svtest_run_newlines_only_file() != 0) {
      rc++;
    }
    if (svtest_run_delimiters_only_file() != 0) {
      rc++;
    }
    if (svtest_run_ends_with_delimiter() != 0) {
      rc++;
    }
    if (svtest_run_crlf_eol() != 0) {
      rc++;
    }
    if (svtest_run_strip_whitespace_empty() != 0) {
      rc++;
    }
    if (svtest_run_skip_comment_interaction() != 0) {
      rc++;
    }
    if (svtest_run_skip_rows_gt_total() != 0) {
      rc++;
    }
    if (svtest_run_null_handling_default() != 0) {
      rc++;
    }
    if (svtest_run_null_handling_enhanced() != 0) {
      rc++;
    }
    if (svtest_run_header_null_handling_enhanced() != 0) {
      rc++;
    }
    if (svtest_run_null_values() != 0) {
      rc++;
    }
    if (svtest_run_field_size_limit() != 0) {
      rc++;
    }
    if (svtest_run_callback_errors() != 0) {
      rc++;
    }
    if (svtest_run_write_fields() != 0) {
      rc++;
    }
    if (svtest_run_bad_data_error() != 0) {
      rc++;
    }
  }

 tidy:

  return rc;
}
