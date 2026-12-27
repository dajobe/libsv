/*
 * fuzz_sv_parse.c - libFuzzer harness for libsv parser
 *
 * Purpose:
 *  - Exercise the CSV/TSV parser with mutated inputs to discover crashes,
 *    leaks, out-of-memory behaviors, and undefined behavior.
 *  - Derives parser options and callback failure modes from the first bytes
 *    of input, then feeds the rest as data in chunks.
 *
 * Notes:
 *  - Exercises both succeeding and failing header/line/data/comment callbacks,
 *    and both stopping on error and continuing to feed chunks after an error.
 *  - Build with Clang + libFuzzer and ASan/UBSan (see GNUMakefile targets).
 */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sv.h>

typedef struct {
  int fail_header;
  int fail_data;
  int fail_line;
  int fail_comment;
} fuzz_ctx;

static sv_status_t fuzz_header(sv* t, void* u, char** f, size_t* w, size_t c){
  fuzz_ctx* ctx = (fuzz_ctx*)u;
  (void)t; (void)f; (void)w; (void)c;
  return (ctx && ctx->fail_header) ? SV_STATUS_FAILED : SV_STATUS_OK;
}

static sv_status_t fuzz_data(sv* t, void* u, char** f, size_t* w, size_t c){
  fuzz_ctx* ctx = (fuzz_ctx*)u;
  (void)t; (void)f; (void)w; (void)c;
  return (ctx && ctx->fail_data) ? SV_STATUS_FAILED : SV_STATUS_OK;
}

static sv_status_t fuzz_line(sv* t, void* u, const char* line, size_t len){
  fuzz_ctx* ctx = (fuzz_ctx*)u;
  (void)t; (void)line; (void)len;
  return (ctx && ctx->fail_line) ? SV_STATUS_FAILED : SV_STATUS_OK;
}

static sv_status_t fuzz_comment(sv* t, void* u, const char* comment, size_t len){
  fuzz_ctx* ctx = (fuzz_ctx*)u;
  (void)t; (void)comment; (void)len;
  return (ctx && ctx->fail_comment) ? SV_STATUS_FAILED : SV_STATUS_OK;
}

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  fuzz_ctx ctx;
  int stop_on_error = 0;

  if (!data || size == 0) return 0;

  memset(&ctx, 0, sizeof(ctx));
  if (size > 2) {
    ctx.fail_header = (data[2] & 2) ? 1 : 0;
    ctx.fail_line = (data[2] & 4) ? 1 : 0;
    ctx.fail_data = (data[2] & 8) ? 1 : 0;
    ctx.fail_comment = (data[2] & 16) ? 1 : 0;
    stop_on_error = (data[2] & 32) ? 1 : 0;
  }

  /* Derive a separator from first byte; allow ',', '\t', or ';' */
  char sep = (data[0] % 3 == 0) ? ',' : (data[0] % 3 == 1) ? '\t' : ';';
  sv* t = sv_new(&ctx, fuzz_header, fuzz_data, sep);
  if (!t) return 0;

  /* Option toggles derived from next bytes when present */
  if (size > 1) {
    sv_set_option(t, SV_OPTION_STRIP_WHITESPACE, (long)(data[1] & 1));
    sv_set_option(t, SV_OPTION_SAVE_HEADER, (long)((data[1] & 2) ? 0 : 1));
    if (data[1] & 4)
      sv_set_option(t, SV_OPTION_LINE_CALLBACK, fuzz_line);
    if (data[1] & 8) {
      sv_set_option(t, SV_OPTION_COMMENT_PREFIX, "#");
      sv_set_option(t, SV_OPTION_COMMENT_CALLBACK, fuzz_comment);
    }
    if (data[1] & 16)
      sv_set_option(t, SV_OPTION_ESCAPE_CHAR, '\\');
    if (data[1] & 32)
      sv_set_option(t, SV_OPTION_BAD_DATA_ERROR, 1L);
  }
  if (size > 2)
    sv_set_option(t, SV_OPTION_NULL_HANDLING, (long)(data[2] & 1));

  /* Feed data in small chunks to exercise chunked parsing paths */
  size_t header = size > 4 ? 4 : size;
  const uint8_t* p = data + header;
  size_t remain = size - header;
  size_t chunk_seed = (size > 3 ? (size_t)data[3] : 17);
  sv_status_t status = SV_STATUS_OK;
  while (remain > 0) {
    size_t max_chunk = 32;
    size_t chunk = (remain > max_chunk) ? (chunk_seed % max_chunk) + 1 : remain;
    status = sv_parse_chunk(t, (char*)p, chunk);
    if (stop_on_error && status != SV_STATUS_OK)
      break;
    p += chunk;
    remain -= chunk;
  }
  if (!stop_on_error || status == SV_STATUS_OK)
    (void)sv_parse_chunk(t, NULL, 0);

  sv_free(t);
  return 0;
}
