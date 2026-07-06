#ifndef GIT_COMPAT_UTIL_H
#define GIT_COMPAT_UTIL_H

#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

typedef uintmax_t timestamp_t;

#define PRItime PRIuMAX
#define parse_timestamp strtoumax
#define TIME_MAX UINTMAX_MAX
#define TIME_MIN 0
#define UNUSED __attribute__((unused))
#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))
#define unsigned_add_overflows(a, b) ((b) > UINTMAX_MAX - (a))

void dateish_internal_die(const char *format, ...)
	__attribute__((format(printf, 1, 2), noreturn));
void dateish_internal_bug(const char *format, ...)
	__attribute__((format(printf, 1, 2), noreturn));
void *dateish_internal_xmalloc(size_t size);
char *dateish_internal_xstrdup(const char *string);

#define die(...) dateish_internal_die(__VA_ARGS__)
#define BUG(...) dateish_internal_bug(__VA_ARGS__)
#define xstrdup(string) dateish_internal_xstrdup(string)

static inline int skip_prefix(const char *string, const char *prefix,
			      const char **remainder)
{
	size_t length = strlen(prefix);
	if (strncmp(string, prefix, length))
		return 0;
	if (remainder)
		*remainder = string + length;
	return 1;
}

#endif
