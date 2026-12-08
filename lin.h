#ifndef LIN_H
#define LIN_H

#include "msg.h"
#include "str.h"

typedef struct lin_s {
  int n;
  const char * str;
  struct lin_s * next;
} lin_t;

static void lin_append(lin_t ** h, lin_t ** t, int n, const char * str) {
  lin_t * l = malloc(sizeof(lin_t));
  l->n    = n;
  l->str  = strdup(str);
  l->next = NULL;

  if (*t) (*t)->next = l;
  *t = l;

  if (!*h) *h = l;
}

lin_t * lin_break(char * str) {
  lin_t * head = NULL;
  lin_t * tail = NULL;

  int line = 1;
  char * cur = str;
  char * nxt;
  while ((nxt = strchr(cur, '\n')) != NULL) {
    *nxt = 0;
    lin_append(&head, &tail, line++, cur);
    cur = nxt + 1;
  }

  if (*cur) lin_append(&head, &tail, line++, cur);

  return head;
}

lin_t * lin_from_file(const char * fname) {
  str_bld_t * str = NULL;
  if (str_bld_slurp(&str, fname)) return NULL;

  char * src = str_bld_flush(&str);
  return lin_break(src);
}

void lin_to_msg(lin_t * lines, const char * fname) {
  str_bld_t * str = NULL;

  if (fname) {
    str_bld_cat(&str, "Filename: ");
    str_bld_cat(&str, fname);
    str_bld_cat(&str, "\n");
  }

  for (lin_t * n = lines; n; n = n->next) {
    char buf[128];
    snprintf(buf, sizeof(buf), "%d | ", n->n);
    str_bld_cat(&str, buf);
    str_bld_cat(&str, n->str);
    str_bld_cat(&str, "\n");
  }

  msg_t * m = msg_alloc();
  m->role = strdup("user");
  m->cont = str_bld_flush(&str);
}

int lin_apply_replaces(lin_t * src, char * resp) {
  str_bld_t * str = NULL;
  lin_t * node = NULL;
  for (lin_t * n = lin_break(resp); n; n = n->next) {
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

    lin_t * end;
    for (end = node; end; end = end->next) if (end->n == to) break;
    if (!end) return log_error("LLM returned invalid end of range: %s", n->str);

    node->next = end->next; // Let it leak
  }

  return 0;
}

#endif
