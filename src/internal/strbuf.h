#ifndef STRBUF_H
#define STRBUF_H

#include <stdarg.h>
#include <stddef.h>
#include <time.h>

struct strbuf {
	size_t alloc;
	size_t len;
	char *buf;
};

#define STRBUF_INIT { 0, 0, NULL }

void strbuf_release(struct strbuf *buffer);
void strbuf_reset(struct strbuf *buffer);
void strbuf_rtrim(struct strbuf *buffer);
void strbuf_addch(struct strbuf *buffer, int character);
void strbuf_addstr(struct strbuf *buffer, const char *string);
void strbuf_addf(struct strbuf *buffer, const char *format, ...)
	__attribute__((format(printf, 2, 3)));
void strbuf_addftime(struct strbuf *buffer, const char *format,
		     const struct tm *time, int timezone_offset,
		     int suppress_timezone_name);

#endif
