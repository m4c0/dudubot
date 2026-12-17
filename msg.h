#ifndef MSG_H
#define MSG_H

#include "lin.h"
#include "log.h"
#include "str.h"
#include "tll.h"

typedef struct msg_tool_call_s {
  const char * id;
  const char * name;
  const char * args;

  struct msg_tool_call_s * next;
} msg_tool_call_t;
typedef struct msg_s {
  const char * role;
  const char * call;
  const char * name;
  const char * fini;
  const char * cont;
  const char * reas;
  msg_tool_call_t * calls;

  struct msg_s * next;
} msg_t;

msg_t * msg_head = NULL;

msg_t * msg_alloc() {
  if (msg_head == NULL) {
    return msg_head = calloc(sizeof(msg_t), 1);
  }
  msg_t * m = msg_head;
  while (m->next) m = m->next;
  return m->next = calloc(sizeof(msg_t), 1);
}
msg_tool_call_t * msg_alloc_call(msg_t * msg) {
  if (msg->calls == NULL) {
    return msg->calls = calloc(sizeof(msg_tool_call_t), 1);
  }
  msg_tool_call_t * m = msg->calls;
  while (m->next) m = m->next;
  return m->next = calloc(sizeof(msg_tool_call_t), 1);
}

msg_t * msg_alloc_user(const char * txt) {
  msg_t * msg = msg_alloc();
  msg->role = "user";
  msg->cont = strdup(txt);
  return msg;
}
msg_t * msg_alloc_system(const char * txt) {
  msg_t * msg = msg_alloc();
  msg->role = "system";
  msg->cont = strdup(txt);
  return msg;
}

void msg_print_indented(FILE * f, const char * txt) {
  while (txt && *txt) {
    const char * c = strchr(txt, '\n');
    if (c == txt) {
      fprintf(f, "\n");
      txt++;
      continue;
    }
    int len = c ? (int)(c - txt) : strlen(txt);
    fprintf(f, "  %.*s\n", len, txt);
    txt = c ? c + 1 : NULL;
  }
  fprintf(f, ".\n");
}

int msg_save(const char * name) {
  FILE * f = fopen(name, "wb");
  if (!f) return log_error("could not save messages in file named: %s\n", name);

  for (tll_t * t = tll_head; t; t = t->next) fprintf(f, "tool %s\n", t->name);
  if (tll_head) fprintf(f, "\n");

  for (msg_t * m = msg_head; m; m = m->next) {
    fprintf(f, "role %s\n", m->role);
    if (m->call) fprintf(f, "call %s\n", m->call);
    if (m->name) fprintf(f, "name %s\n", m->name);
    if (m->fini) fprintf(f, "fini %s\n", m->fini);
    if (m->reas) {
      fprintf(f, "reas\n");
      msg_print_indented(f, m->reas);
    }
    for (msg_tool_call_t * t = m->calls; t; t = t->next) {
      fprintf(f, "calls %s %s\n", t->id, t->name);
      msg_print_indented(f, t->args);
    }
    if (m->cont) {
      fprintf(f, "cont\n");
      msg_print_indented(f, m->cont);
    }
    fprintf(f, "\n");
  }
  fclose(f);
  return 0;
}

static const char * msg_exe_path(void) {
  static const char * path = NULL;
  if (path) return path;

  str_bld_t * str = NULL;

  char buffer[PATH_MAX] = {0};

#if _WIN32
  DWORD len = GetModuleFileNameA(NULL, buffer, PATH_MAX);
  if (len > 0 && len < MAX_PATH) {
    for (int i = 0; i < len; i++) if (buffer[i] == '\\') buffer[i] = '/';
    str_bld_cat(&str, buffer);
  }
#elif __APPLE__
  char tmp_path[PATH_MAX];
  int tmp_psize = PATH_MAX;
  if (_NSGetExecutablePath(tmp_path, &tmp_psize) == 0) {
    if (realpath(tmp_path, buffer)) str_bld_cat(&str, buffer);
  }
#else
  ssize_t len = readlink("/proc/self/exe", buffer, PATH_MAX);
  if (len > 0 && len < MAX_PATH) {
    buffer[len] = 0;
    str_bld_cat(&str, buffer);
  }
#endif

  if (!str) return NULL;

  char * p = strrchr(str->str, '/');
  if (p) {
    *p = 0;
    str->len = p - str->str;
  }

  path = str_bld_flush(&str);
  return path;
}
static const char * msg_resolve_file(const char * f) {
  if (0 == strncmp(f, "@chats/", 7) || 0 == strncmp(f, "@prompts/", 9)) {
    str_bld_t * str = NULL;
    str_bld_cat(&str, msg_exe_path());
    str_bld_cat(&str, "/");
    str_bld_cat(&str, f + 1);
    return str_bld_flush(&str);
  }
  return f;
}

static char msg_buf[102400];
int msg_load_file(FILE * f) {
  char * buf = msg_buf;
  msg_t * m = NULL;
  msg_tool_call_t * t = NULL;
  const char ** tgt = NULL;
  str_bld_t * tst = NULL;
  while (fgets(buf, sizeof(msg_buf), f)) {
    buf[strlen(buf) - 1] = 0;

    if (strcmp(buf, "end") == 0) { assert(!tgt); break; }

    if (strncmp(buf, "tool ", 5) == 0) {
      assert(!msg_head && "tools can only be defined in an empty conversation");
      if (tll_load(buf + 5)) return 1;
      continue;
    }

    if (strncmp(buf, "role ", 5) == 0) {
      m = msg_alloc();
      m->role = strdup(buf + 5);
      t = NULL;
      assert(!tgt);
      continue;
    }
    if (strncmp(buf, "call ", 5) == 0) { assert(!tgt); m->call = strdup(buf + 5); continue; }
    if (strncmp(buf, "name ", 5) == 0) { assert(!tgt); m->name = strdup(buf + 5); continue; }
    if (strncmp(buf, "fini ", 5) == 0) { assert(!tgt); m->fini = strdup(buf + 5); continue; }

    if (strncmp(buf, "cont ", 5) == 0) {
      assert(!tgt);

      str_bld_t * str = NULL;
      if (m->cont) str_bld_cat(&str, m->cont);
      
      str_bld_slurp(&str, msg_resolve_file(buf + 5));

      m->cont = str_bld_flush(&str);
      continue;
    }
    if (strncmp(buf, "file ", 5) == 0) {
      assert(!tgt);

      str_bld_t * str = NULL;
      if (m->cont) str_bld_cat(&str, m->cont);
      
      char * file = lin_str_from_file(buf + 5);
      if (!file) return 1;
      str_bld_cat(&str, file);

      m->cont = str_bld_flush(&str);
      continue;
    }

    if (strcmp(buf, "cont") == 0) { tgt = &m->cont; continue; }
    if (strcmp(buf, "reas") == 0) { tgt = &m->reas; continue; }

    if (strncmp(buf, "calls ", 6) == 0) {
      if (!t) t = msg_alloc_call(m);

      char * id = buf + 6;

      char * name = strchr(id, ' ');
      assert(name);
      *name++ = 0;

      t->id = strdup(id);
      t->name = strdup(name);

      tgt = &t->args;
      continue;
    }

    if (!tgt) {
      if (strlen(buf) == 0) continue; // ignore empty line outside multilines
      fprintf(stderr, "invalid command: %s\n", buf);
      return 1;
    }
    if (strlen(buf) == 0) {
      assert(tgt);
      str_bld_cat(&tst, "\n");
      continue;
    }
    if (strcmp(buf, ".") == 0) {
      *tgt = str_bld_flush(&tst);
      tgt = NULL;
      t = NULL;
      continue;
    }
    if (strncmp(buf, "  ", 2) != 0) {
      fprintf(stderr, "invalid indentation: [%s]\n", buf);
      return 1;
    }
    assert(tgt);
    str_bld_cat(&tst, buf + 2);
    str_bld_cat(&tst, "\n");
  }
  fclose(f);
  return 0;
}

int msg_load(const char * name) {
  const char * fname = msg_resolve_file(name);
  if (!fname) return log_error("Failed to resolve path: %s", name);
  FILE * f = fopen(fname, "rb"); 
  assert(f);
  if (msg_load_file(f)) return 1;
  return 0;
}

int msg_alloc_system_from_file(const char * name) {
  const char * fname = msg_resolve_file(name);
  if (!fname) return log_error("Failed to resolve path: %s", name);

  str_bld_t * md = NULL;
  str_bld_slurp(&md, fname);
  msg_alloc_system(str_bld_flush(&md));
  return 0;
}

#endif
