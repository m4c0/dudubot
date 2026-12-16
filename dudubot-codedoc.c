#include "cht.h"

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

  if (msg_load("@chats/code-docs.chat")) return 1;

  lin_t * src = lin_from_file(argv[1]);
  msg_alloc_user(lin_to_str(src, argv[1]));

  cht_loop(utl_tmp_filename());

  tll_purge();

  if (lin_apply_replaces(src, str_bld_flush(&resp), 1)) return 1;

  return lin_to_file(src, argv[1]);
}

