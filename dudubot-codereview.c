#include "cht.h"

void log_v(const char * msg, va_list args) {}
void wrt_log_cont(const char * str) {
  fprintf(stdout, "%s", str);
  fflush(stdout);
}
void wrt_log_reas(const char * str) {}

int main(int argc, char ** argv) {
  if (argc != 2) return log_error("Expected usage: %s <file-to-review>", argv[0]);

  if (msg_load("@chats/code-review.chat")) return 1;

  msg_alloc_user(lin_str_from_file(argv[1]));

  cht_loop(utl_tmp_filename());

  tll_purge();
  return 0;
}

