/*
 * The system's u.h, for clang --target=...-plan9-kencc.
 *
 * Its va_start takes the address of the last named parameter, which in
 * clang is a copy somewhere else in the frame.  USED and SET are known to
 * the Plan 9 compilers themselves.
 */
#include_next <u.h>

#undef va_start
#define va_start(list, start) __builtin_va_start(list, start)

#define USED(...)	((void)(__VA_ARGS__))
#define SET(...)	((void)0)
