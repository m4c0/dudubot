#include "cht.h"

void log_v(const char * msg, va_list args) {
  vfprintf(stderr, msg, args);
  fprintf(stderr, "\n");
}
void wrt_log_cont(const char * str) {
  fprintf(stdout, "%s", str);
  fflush(stdout);
}
void wrt_log_reas(const char * str) {}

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
  if (msg_alloc_system_from_file("@prompts/brainstorm.md")) return 1;

  for (int i = 1; i < argc; i++) {
    msg_alloc_user(lin_str_from_file(argv[i]));
  }

  const char * session = utl_tmp_filename();
  while (1) {
    if (read_msg()) return 0;
    if (!cht_loop(session)) break;
  } 

  tll_purge();
  return 0;
}
