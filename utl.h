#ifndef UTL_H
#define UTL_H

#ifdef _WIN32
#  include <direct.h>
#  include <windows.h>
#  define getcwd _getcwd
#  define realpath(P, R) _fullpath(R, P, MAX_PATH)
#else
#  include <unistd.h>
#endif

#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

/// Allocates and returns a wide-character copy of a multibyte string.
wchar_t * utl_mbstowcs(const char * str) {
  int len = strlen(str);
  wchar_t * wc = calloc(len + 1, sizeof(wchar_t));
  mbstowcs(wc, str, len);
  return wc;
}

/// Returns a newly allocated copy of an environment variable's value,
/// falling back to def when the variable is unset.
char * utl_env(const char * name, const char * def) {
  char * env = getenv(name);
  return strdup(env ? env : def);
}
/// Returns a newly allocated wide-character copy of an environment
/// variable's value, falling back to def when the variable is unset.
wchar_t * utl_env_wc(const char * name, const char * def) {
  const char * env = getenv(name);
  return utl_mbstowcs(env ? env : def);
}

/// Checks that path is relative, that its resolved path has the current
/// working directory as a string prefix, and that it names an existing
/// non-directory. Returns NULL when safe, otherwise an error message.
const char * utl_safe_to_read(const char * path) {
  if (*path == '/' || *path == '\\')
    return "You cannot use absolute paths or paths starting with a '/'";

  char cwd[PATH_MAX];
  if (!getcwd(cwd, sizeof(cwd))) return "Tool failed to get CWD. Inform the user.";
  char real[PATH_MAX];
  if (!realpath(path, real)) return "Tool failed to resolve file.";

  if (0 != strncmp(cwd, real, strlen(cwd))) return "Access outside current directory is not permitted.";

  struct stat st;
  if (0 != stat(path, &st)) return "File not found.";
  if (st.st_mode & S_IFDIR) return "This is a directory.";

  return NULL;
}

/// Returns a newly allocated temporary chat filename using the current
/// time and the platform's temporary directory.
char * utl_tmp_filename(void) {
  char * name = malloc(PATH_MAX + 1);

#ifdef _WIN32
  char * tmp = getenv("TEMP");
#else
  char * tmp = getenv("TMPDIR");
  if (!tmp) tmp = "/tmp";
#endif

  snprintf(name, PATH_MAX, "%s/dudubot-%lld.chat", tmp, (long long)time(NULL));
  return name;
}

#endif
