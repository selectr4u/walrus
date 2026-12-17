/* purely used for debug printing when debug is enabled
 * uses DEBUG definition. can be defined in compilation with flag -DDEBUG
 * OR by adding #define DEBUG <- but you don't want to do that ideally
 */

/* the one thing not defined by debug since its a static assert (to stop
 * shipping code not finished by explicitly marking TODOs when developing) */
#define TODO(message) _Static_assert(0, "**TODO:** " message)

#ifdef DEBUG

#include <lua.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

static int __debug_allocations_counter = 0;
static int __debug_frees_counter = 0;

static inline void __debug_allocations() {
  fprintf(stdout,
          "\033[33m**ALLOCATIONS:** allocations: %d | frees: %d\033[0m\n",
          __debug_allocations_counter, __debug_frees_counter);
  fflush(stdout);
}

static inline void __debug_warning(const char *file, int line, const char *fmt,
                                   ...) {
  va_list args;
  fprintf(stdout, "\033[33m**WARNING** ");

  va_start(args, fmt);
  vfprintf(stdout, fmt, args);
  va_end(args);

  fprintf(stdout, " [in:%s(%d)]\033[0m\n", file, line);
  fflush(stdout);
}

/* lua specific */
static inline void __debug_print_stack(lua_State *L, const char *file,
                                       int line) {
  int top = lua_gettop(L);
  fprintf(stdout, "\033[34m[DEBUG STACK] Stack depth is %d\n", top);
  for (int i = 1; i <= top; i++) {
    const char *tn = lua_typename(L, lua_type(L, i));
    fprintf(stdout, "-> %s\n", tn);
  }

  fprintf(stdout, "[in:%s(%d)]\033[0m\n", file, line);
  fflush(stdout);
}

static inline void __debug_print(const char *file, int line, const char *fmt,
                                 ...) {
  va_list args;
  fprintf(stdout, "\033[34m**DEBUG OUTPUT** ");

  va_start(args, fmt);
  vfprintf(stdout, fmt, args);
  va_end(args);

  fprintf(stdout, " [in:%s(%d)]\033[0m\n", file, line);
  fflush(stdout);
}

static inline void *__debug_malloc(size_t size, const char *file, int line) {
  __debug_allocations_counter++;
  return malloc(size);
}

static inline void __debug_free(void *ptr, const char *file, int line) {
  __debug_frees_counter++;
  return free(ptr);
}

#define DEBUG_PRINT(fmt, ...)                                                  \
  __debug_print(__FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define DEBUG_WARNING(fmt, ...)                                                \
  __debug_warning(__FILE__, __LINE__, fmt, ##__VA_ARGS__)

#define DEBUG_ALLOCATIONS() __debug_allocations()

#define DEBUG_STACK(lua_state)                                                 \
  __debug_print_stack(lua_state, __FILE__, __LINE__)

#define malloc(size) __debug_malloc(size, __FILE__, __LINE__)
#define free(ptr) __debug_free(ptr, __FILE__, __LINE__)

#else

#define DEBUG_PRINT(...) ((void)0)
#define DEBUG_WARNING(...) ((void)0)
#define DEBUG_ALLOCATIONS() ((void)0)
#define DEBUG_STACK(...) ((void)0)

#endif
