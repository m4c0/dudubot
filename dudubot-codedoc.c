#include "cht.h"

static str_bld_t * src = NULL;

void log_v(const char * msg, va_list args) {
  vfprintf(stderr, msg, args);
  fprintf(stderr, "\n");
}
void wrt_log_cont(const char * str) {
  str_bld_cat(&src, str);
}
void wrt_log_reas(const char * str) {
  fprintf(stderr, "%s", str);
  fflush(stderr);
}

int main(int argc, char ** argv) {
  if (argc != 2) return log_error("Expected usage: %s <file-to-document>", argv[0]);

  str_bld_t * str = NULL;
  if (str_bld_slurp(&str, argv[1])) return 1;

  msg_load("chats/code-docs.chat");

  msg_t * m = msg_alloc();
  m->role = strdup("user");
  m->cont = str_bld_flush(&str);

  cht_loop(utl_tmp_filename());

  tll_purge();

  FILE * f = fopen(argv[1], "wb");
  if (!f) return log_error("Failed to open file for writing: %s", argv[1]);
  fprintf(f, "%s", str_bld_flush(&src));
  fclose(f);
  return 0;
}

