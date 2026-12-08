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

static int load_system_prompt(void) {
  char buffer[PATH_MAX];
  str_bld_t * chat = NULL;

#if _WIN32
  DWORD len = GetModuleFileNameA(NULL, buffer, PATH_MAX);
  if (len > 0 && len < MAX_PATH) {
    for (int i = 0; i < len; i++) if (buffer[i] == '\\') buffer[i] = '/';
    str_bld_cat(&chat, buffer);
  }
#elif __APPLE__
  char tmp_path[PATH_MAX];
  if (_NSGetExecutablePath(tmp_path, PATH_MAX) == 0) {
    if (realpath(tmp_path, buffer)) {
      str_bld_cat(&chat, buffer);
    }
  }
#else
  ssize_t len = readlink("/proc/self/exe", buffer, PATH_MAX);
  if (len > 0 && len < MAX_PATH) {
    buffer[len] = 0;
    str_bld_cat(&chat, buffer);
  }
#endif
  if (!chat) return log_error("Failed to get executable path");

  char * p = strrchr(chat->str, '/');
  if (p) {
    *p = 0;
    chat->len = p - chat->str;
  }
  str_bld_cat(&chat, "/chats/code-docs.chat");

  msg_load(str_bld_flush(&chat));
  return 0;
}

int main(int argc, char ** argv) {
  if (argc != 2) return log_error("Expected usage: %s <file-to-document>", argv[0]);

  str_bld_t * str = NULL;
  if (str_bld_slurp(&str, argv[1])) return 1;

  if (load_system_prompt()) return 1;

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

