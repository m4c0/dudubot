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

typedef struct line_s {
  int n;
  const char * str;
  struct line_s * next;
} line_t;
static void list_append(line_t ** h, line_t ** t, int n, const char * str) {
  line_t * l = malloc(sizeof(line_t));
  l->n    = n;
  l->str  = str;
  l->next = NULL;

  if (*t) (*t)->next = l;
  *t = l;

  if (!*h) *h = l;
}
static line_t * break_lines(char * file) {
  line_t * head = NULL;
  line_t * tail = NULL;

  int line = 1;
  char * cur = file;
  char * nxt;
  while ((nxt = strchr(cur, '\n')) != NULL) {
    *nxt = 0;
    list_append(&head, &tail, line++, cur);
    cur = nxt + 1;
  }

  if (*cur) list_append(&head, &tail, line++, cur);

  return head;
}

char * merge_lines_counting(line_t * lines) {
  str_bld_t * str = NULL;

  for (line_t * n = lines; n; n = n->next) {
    char buf[128];
    snprintf(buf, sizeof(buf), "%d | ", n->n);
    str_bld_cat(&str, buf);
    str_bld_cat(&str, n->str);
    str_bld_cat(&str, "\n");
  }

  return str_bld_flush(&str);
}

static int apply_replacements(line_t * src) {
  str_bld_t * str = NULL;
  line_t * node = NULL;
  char * resp_str = str_bld_flush(&resp);
  for (line_t * n = break_lines(resp_str); n; n = n->next) {
    const char * p = n->str;
    while (*p && *p == ' ') p++;
    if (0 == strncmp(p, "///", 3)) {
      if (str) str_bld_cat(&str, "\n");
      str_bld_cat(&str, n->str);
      continue;
    }

    if (node) node->str = str_bld_flush(&str);

    if (0 == strcmp(n->str, "END")) break;

    int from, to;
    if (2 != sscanf(n->str, "REPLACE %d-%d", &from, &to)) {
      return log_error("LLM returned invalid response: %s", n->str);
    }

    for (node = src; node; node = node->next) if (node->n == from) break;
    if (!node) return log_error("LLM returned invalid start of range: %s", n->str);

    line_t * end;
    for (end = node; end; end = end->next) if (end->n == to) break;
    if (!end) return log_error("LLM returned invalid end of range: %s", n->str);

    node->next = end->next; // Let it leak
  }

  return 0;
}

int main(int argc, char ** argv) {
  if (argc != 2) return log_error("Expected usage: %s <file-to-document>", argv[0]);

  str_bld_t * str = NULL;
  if (str_bld_slurp(&str, argv[1])) return 1;
  char * file = str_bld_flush(&str);

  line_t * src = break_lines(file);

  msg_t * m = msg_alloc();
  m->role = strdup("user");
  m->cont = merge_lines_counting(src);

  if (load_system_prompt()) return 1;

  cht_loop(utl_tmp_filename());

  tll_purge();

  if (apply_replacements(src)) return 1;

  FILE * f = fopen(argv[1], "wb");
  if (!f) return log_error("Failed to open file for writing: %s", argv[1]);
  for (line_t * n = src; n; n = n->next) fprintf(f, "%s\n", n->str);
  fclose(f);
  return 0;
}

