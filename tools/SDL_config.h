/* Generic SDL configuration used for cross builds, in place of the one of the build machine. */
#ifndef SDL_config_h_
#define SDL_config_h_
#include "SDL_platform.h"
#define STDC_HEADERS 1
#define HAVE_LIBC 1
#define HAVE_STDINT_H 1
#define HAVE_INTTYPES_H 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_STDIO_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STDARG_H 1
#define HAVE_STDDEF_H 1
#define HAVE_STRING_H 1
#define HAVE_CTYPE_H 1
#define HAVE_MATH_H 1
#define HAVE_FLOAT_H 1
#endif
