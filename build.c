#ifdef _WIN32
#  define _CRT_SECURE_NO_WARNINGS
#  define _CRT_NONSTDC_NO_WARNINGS
#  include <process.h>
#elif __APPLE__
#  include <unistd.h>
#else
#  include <sys/wait.h>
#  include <unistd.h>
#endif

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static int run(char ** args) {
  assert(args && args[0]);
#ifdef _WIN32
  if (0 == _spawnvp(_P_WAIT, args[0], (const char * const *)args)) {
    return 0;
  }
#else
  pid_t pid = fork();
  if (pid == 0) {
    execvp(args[0], args);
    abort();
  } else if (pid > 0) {
    int sl = 0;
    assert(0 <= waitpid(pid, &sl, 0));
    if (WIFEXITED(sl)) return WEXITSTATUS(sl);
  }
#endif
  fprintf(stderr, "failed to run child process: %s\n", args[0]);
  return 1;
}
#define RUN(...) do { char * args[] = { __VA_ARGS__, 0 }; if (run(args)) return 1; } while (0)

#ifdef __APPLE__
#  define LIB "lib"
#  define SO ".dylib"
#  define EXE ""
#  define TOOL_CFLAGS "-DEXPORT="
#elif _WIN32
#  define LIB ""
#  define SO ".dll"
#  define EXE ".exe"
#  define TOOL_CFLAGS "-DEXPORT=__declspec(dllexport)", "-DPATH_MAX=MAX_PATH", "-D_CRT_SECURE_NO_WARNINGS", "-D_CRT_NONSTDC_NO_WARNINGS", "-DWIN32_MEAN_AND_LEAN"
#else
#  define LIB "lib"
#  define SO ".so"
#  define EXE ""
#  define TOOL_CFLAGS "-DEXPORT=", "-D_GNU_SOURCE"
#endif
#define TOOL(X) RUN("clang", "-shared", "-Wall", "-g", "-o", LIB X SO, "tools/"X".c", TOOL_CFLAGS, "-include-pch", "tll_impl.pch")

#ifdef _WIN32
#  define EXE_CFLAGS "-lwinhttp", TOOL_CFLAGS
#elif __APPLE__
#  define EXE_CFLAGS "-rpath", "@executable_path", "-lcurl"
#else
#  define EXE_CFLAGS "-rpath", "$ORIGIN", "-lcurl", "-D_GNU_SOURCE"
#endif
#define APP(X) RUN("clang", "-Wall", "-g", "-o", X EXE, X".c", EXE_CFLAGS, "-include-pch", "app.pch", getenv("CFLAGS"));

int main() {
  RUN("clang", "-Wall", "-x", "c-header", "-g", TOOL_CFLAGS, "-o", "app.pch", "cht.h");
  RUN("clang", "-Wall", "-x", "c-header", "-g", TOOL_CFLAGS, "-o", "tll_impl.pch", "tll_impl.h");

  APP("dudubot");
  APP("dudubot-agentbuilder");
  APP("dudubot-brainstorm");
  APP("dudubot-codedoc");
  APP("dudubot-codereview");
  APP("dudubot-codesummary");
  APP("dudubot-vim");
  APP("test-tool");

  TOOL("append_lines");
  TOOL("delete_lines");
  TOOL("find_local_file");
  TOOL("run_investigator");
  TOOL("view_local_file");
  TOOL("vim_getbufline");
  TOOL("vim_list_buffers");

  return 0;
}
