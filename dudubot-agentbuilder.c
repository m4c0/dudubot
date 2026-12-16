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

static int read_msg(void) {
  str_bld_t * str = NULL;

  printf("> "); fflush(stdout);
  while (1) {
    char buf[10240];
    if (!fgets(buf, 10240, stdin)) return 1;

    if (0 == strcmp(buf, ".\n")) {
      msg_alloc_user(str_bld_flush(&str));
      return 0;
    }

    str_bld_cat(&str, buf);

    printf(". "); fflush(stdout);
  }
}

int main(int argc, char ** argv) {
  if (argc != 2) return log_error("Expected usage: %s <file-to-generate>", argv[0]);

  if (msg_alloc_system_from_file("@prompts/agent-builder.md")) return 1;

  const char * session = utl_tmp_filename();
  while (1) {
    lin_t * src = lin_from_file(argv[1]);
    if (!src) src = lin_empty();
    msg_alloc_user(lin_to_str(src, argv[1]));
    puts(lin_merge(src));

    if (read_msg()) return 0;
    if (!cht_loop(session)) break;

    if (lin_apply_replaces(src, str_bld_flush(&resp), 0)) return 1;
    if (lin_to_file(src, argv[1])) return 1;
  } 

  tll_purge();
  return 0;
}
