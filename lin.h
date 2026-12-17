#ifndef LIN_H
#define LIN_H

#include "log.h"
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

/// Splits `str` in place at newline characters and returns a linked list of
/// numbered line copies; a trailing newline does not add an empty final line.
/// An empty input yields a single empty line numbered 1.
lin_t * lin_break(char * str) {
  lin_t * head = NULL;
  lin_t * tail = NULL;

  if (!*str) {
    lin_append(&head, &tail, 1, "");
    return head;
  }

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

/// Reads `fname` into a string builder and returns its lines via
/// `lin_break`, or NULL if the file cannot be read.
lin_t * lin_from_file(const char * fname) {
  str_bld_t * str = NULL;
  if (str_bld_slurp(&str, fname)) return NULL;

  char * src = str_bld_flush(&str);
  return lin_break(src);
}

/// Returns the line list for an empty string, a single empty line numbered 1.
lin_t * lin_empty(void) {
  return lin_break("");
}

/// Merges `lines` into a newly allocated string, formatting each entry as
/// `<N> | <text>` followed by a newline.
char * lin_merge(lin_t * lines) {
  str_bld_t * str = NULL;

  for (lin_t * n = lines; n; n = n->next) {
    char buf[128];
    snprintf(buf, sizeof(buf), "%d | ", n->n);
    str_bld_cat(&str, buf);
    str_bld_cat(&str, n->str);
    str_bld_cat(&str, "\n");
  }

  return str_bld_flush(&str);
}

/// Builds a string from `lines`: if `fname` is non-NULL, prepends a
/// `Filename: <fname>` header line, then appends the output of `lin_merge`.
char * lin_to_str(lin_t * lines, const char * fname) {
  str_bld_t * str = NULL;

  if (fname) {
    str_bld_cat(&str, "Filename: ");
    str_bld_cat(&str, fname);
    str_bld_cat(&str, "\n");
  }

  str_bld_cat(&str, lin_merge(lines));

  return str_bld_flush(&str);
}

/// Applies documentation replacements from `resp` to `src` by parsing
/// `REPLACE <from>-<to>` ranges and their following `///` blocks.
///
/// - Lines starting with `///` (after leading spaces) are collected and
///   assigned to the start node of the preceding replacement range.
/// - When `with_delim` is false, the leading `/// ` or `///` marker is
///   stripped from collected lines; otherwise the lines are kept as-is.
/// - `REPLACE <from>-<to>` finds the range, keeps the `from` node, and
///   unlinks the following lines through `to`, leaking them.
/// - A pending block is flushed when a non-`///` line is seen; `END`
///   stops processing at that point.
/// - Returns 0 on success or a logged error for invalid ranges or syntax.
int lin_apply_replaces(lin_t * src, char * resp, int with_delim) {
  str_bld_t * str = NULL;
  lin_t * node = NULL;
  for (lin_t * n = lin_break(resp); n; n = n->next) {
    const char * p = n->str;
    while (*p && *p == ' ') p++;
    if (0 == strncmp(p, "///", 3)) {
      if (str) str_bld_cat(&str, "\n");

      const char * s = n->str;
      if (!with_delim) {
        s += strncmp(s, "/// ", 4) == 0 ? 4 : 3;
      }
      str_bld_cat(&str, s);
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

    // TODO: dealloc from node->next to end
    node->next = end->next; // Let it leak
  }

  return 0;
}

/// Reads `fname` and returns its lines as a string, prefixed with a
/// `Filename: <fname>` header, or NULL if the file cannot be read.
char * lin_str_from_file(const char * fname) {
  // TODO: release nodes
  lin_t * src = lin_from_file(fname);
  if (!src) return NULL;
  return lin_to_str(src, fname);
}

/// Writes each line in `src` to `fname`, followed by a newline, returning 0
/// on success or a logged error if the file cannot be opened.
int lin_to_file(lin_t * src, const char * fname) {
  FILE * f = fopen(fname, "wb");
  if (!f) return log_error("Failed to open file for writing: %s", fname);
  for (lin_t * n = src; n; n = n->next) fprintf(f, "%s\n", n->str);
  fclose(f);
  return 0;
}

#endif
