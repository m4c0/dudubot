/// String builder helpers that accumulate strings in a linked list, flush
/// them into a newly allocated buffer, and append file contents.

#ifndef STR_H
#define STR_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct str_bld_s {
  char * str;
  int len;
  struct str_bld_s * next;
} str_bld_t;

/// Appends a copy of `str` to the linked-list builder, creating the first
/// node when `*t` is NULL.
void str_bld_cat(str_bld_t ** t, const char * str) {
  if (!*t) {
    *t = calloc(sizeof(str_bld_t), 1);
    (*t)->str = strdup(str);
    (*t)->len = strlen(str);
    return;
  }

  str_bld_t * it = *t;
  while (it->next) it = it->next;

  it->next = calloc(sizeof(str_bld_t), 1);
  it->next->str = strdup(str);
  it->next->len = strlen(str);
}

/// Concatenates all stored strings in order into a newly allocated,
/// NUL-terminated string. Frees every node and resets `*t` to NULL; returns
/// NULL when the builder is empty. The caller owns the returned buffer.
char * str_bld_flush(str_bld_t ** t) {
  if (!*t) return NULL;

  int len = 1;
  for (str_bld_t * it = *t; it; it = it->next) len += it->len;

  char * str = malloc(len);
  str[len - 1] = 0;

  char * ptr = str;
  str_bld_t * it = *t;
  while (it) {
    strcpy(ptr, it->str);
    ptr += it->len;

    str_bld_t * n = it->next;
    free(it->str);
    free(it);
    it = n;
  }

  *t = NULL;
  return str;
}

/// Appends data from `file` in `fgets` chunks using a static 10 KiB buffer.
/// Returns 0 on success or 1 if the file cannot be opened, printing an error
/// to stderr.
int str_bld_slurp(str_bld_t ** t, const char * file) {
  static char buf[10240] = {0};

  FILE * ff = fopen(file, "rb");
  if (!ff) return (fprintf(stderr, "invalid file: %s\n", file), 1);

  while (fgets(buf, sizeof(buf), ff)) str_bld_cat(t, buf);

  // Ensures empty string for existing, empty files
  if (!*t) str_bld_cat(t, "");

  fclose(ff);
  return 0;
}

#endif
