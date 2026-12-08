#include "cht.h"
#include "lin.h"

static str_bld_t * resp = NULL;

void log_v(const char * msg, va_list args) {
  vfprintf(stderr, msg, args);
  fprintf(stderr, "\n");
}
void wrt_log_cont(const char * str) {
  str_bld_cat(&resp, str);
}
void wrt_log_reas(const char * str) {
  fprintf(stderr, "%s", str);
  fflush(stderr);
}

int main(int argc, char ** argv) {
  if (argc != 2) return log_error("Expected usage: %s <file-to-document>", argv[0]);

  str_bld_t * str = NULL;
  if (str_bld_slurp(&str, argv[1])) return 1;
  char * file = str_bld_flush(&str);

  if (msg_load_p("code-docs.chat")) return 1;

  lin_t * src = lin_break(file);

  lin_to_msg(src, argv[1]);

  cht_loop(utl_tmp_filename());

  tll_purge();

  if (lin_apply_replaces(src, str_bld_flush(&resp))) return 1;

  FILE * f = fopen(argv[1], "wb");
  if (!f) return log_error("Failed to open file for writing: %s", argv[1]);
  for (lin_t * n = src; n; n = n->next) fprintf(f, "%s\n", n->str);
  fclose(f);
  return 0;
}

