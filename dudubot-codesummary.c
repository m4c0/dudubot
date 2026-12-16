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
  if (argc < 2) return log_error("Expected usage: %s <files-to-add-to-summary>...", argv[0]);

  enc_reasoning = "low";
  enc_tokens = "20000";

  if (msg_load("@chats/code-summary.chat")) return 1;

  lin_t * src = lin_from_file("summary.md");
  if (!src) src = lin_empty();
  msg_alloc_user(lin_to_str(src, "summary.md"));

  for (int i = 1; i < argc; i++) {
    msg_alloc_user(lin_str_from_file(argv[i]));
  }

  cht_loop(utl_tmp_filename());

  tll_purge();

  if (lin_apply_replaces(src, str_bld_flush(&resp), 0)) return 1;

  return lin_to_file(src, "summary.md");
}

