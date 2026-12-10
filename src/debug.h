/* purely used for debug printing when debug is enabled
 * uses DEBUG definition. can be defined in compilation with flag -DDEBUG
 * OR by adding #define DEBUG <- but you don't want to do that ideally
 */

/* the one thing not defined by debug since its a static assert (to stop
 * shipping code not finished by explicitly marking TODOs when developing) */
#define TODO(message) _Static_assert(0, "**TODO:** " message)

#ifdef DEBUG

#include <stdarg.h>
#include <stdio.h>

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

#define DEBUG_PRINT(fmt, ...)                                                  \
  __debug_print(__FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define DEBUG_WARNING(fmt, ...)                                                \
  __debug_warning(__FILE__, __LINE__, fmt, ##__VA_ARGS__)

#else

#define DEBUG_PRINT(...) ((void)0)
#define DEBUG_WARNING(...) ((void)0)

#endif
