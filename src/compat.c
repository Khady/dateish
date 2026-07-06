#include "internal/rename.h"
#include "internal/git-compat-util.h"
#include "internal/date.h"
#include "internal/strbuf.h"

static void out_of_memory(void)
{
	fputs("dateish: out of memory\n", stderr);
	abort();
}

void dateish_internal_die(const char *format, ...)
{
	va_list arguments;

	fputs("dateish: ", stderr);
	va_start(arguments, format);
	vfprintf(stderr, format, arguments);
	va_end(arguments);
	fputc('\n', stderr);
	abort();
}

void dateish_internal_bug(const char *format, ...)
{
	va_list arguments;

	fputs("dateish: internal error: ", stderr);
	va_start(arguments, format);
	vfprintf(stderr, format, arguments);
	va_end(arguments);
	fputc('\n', stderr);
	abort();
}

void *dateish_internal_xmalloc(size_t size)
{
	void *result = malloc(size ? size : 1);
	if (!result)
		out_of_memory();
	return result;
}

char *dateish_internal_xstrdup(const char *string)
{
	size_t length = strlen(string) + 1;
	char *result = dateish_internal_xmalloc(length);
	memcpy(result, string, length);
	return result;
}

static void strbuf_grow(struct strbuf *buffer, size_t extra)
{
	size_t required;
	size_t allocation;
	char *new_buffer;

	if (extra > SIZE_MAX - buffer->len - 1)
		out_of_memory();
	required = buffer->len + extra + 1;
	if (required <= buffer->alloc)
		return;

	allocation = buffer->alloc ? buffer->alloc : 64;
	while (allocation < required) {
		if (allocation > SIZE_MAX / 2)
			allocation = required;
		else
			allocation *= 2;
	}
	new_buffer = realloc(buffer->buf, allocation);
	if (!new_buffer)
		out_of_memory();
	buffer->buf = new_buffer;
	buffer->alloc = allocation;
	if (!buffer->len)
		buffer->buf[0] = '\0';
}

void strbuf_release(struct strbuf *buffer)
{
	free(buffer->buf);
	buffer->buf = NULL;
	buffer->len = 0;
	buffer->alloc = 0;
}

void strbuf_reset(struct strbuf *buffer)
{
	buffer->len = 0;
	if (buffer->buf)
		buffer->buf[0] = '\0';
}

void strbuf_rtrim(struct strbuf *buffer)
{
	while (buffer->len &&
	       isspace((unsigned char)buffer->buf[buffer->len - 1]))
		buffer->len--;
	if (buffer->buf)
		buffer->buf[buffer->len] = '\0';
}

void strbuf_addch(struct strbuf *buffer, int character)
{
	strbuf_grow(buffer, 1);
	buffer->buf[buffer->len++] = (char)character;
	buffer->buf[buffer->len] = '\0';
}

void strbuf_addstr(struct strbuf *buffer, const char *string)
{
	size_t length = strlen(string);
	strbuf_grow(buffer, length);
	memcpy(buffer->buf + buffer->len, string, length + 1);
	buffer->len += length;
}

static void strbuf_vaddf(struct strbuf *buffer, const char *format,
			 va_list arguments)
{
	va_list copy;
	int length;

	va_copy(copy, arguments);
	length = vsnprintf(NULL, 0, format, copy);
	va_end(copy);
	if (length < 0)
		dateish_internal_bug("vsnprintf failed");

	strbuf_grow(buffer, (size_t)length);
	va_copy(copy, arguments);
	if (vsnprintf(buffer->buf + buffer->len,
		      buffer->alloc - buffer->len, format, copy) != length) {
		va_end(copy);
		dateish_internal_bug("inconsistent vsnprintf result");
	}
	va_end(copy);
	buffer->len += (size_t)length;
}

void strbuf_addf(struct strbuf *buffer, const char *format, ...)
{
	va_list arguments;
	va_start(arguments, format);
	strbuf_vaddf(buffer, format, arguments);
	va_end(arguments);
}

static void append_strftime_directive(struct strbuf *format, const char **input,
				      const struct tm *time,
				      int timezone_offset,
				      int suppress_timezone_name)
{
	const char *cursor = *input;

	if (*cursor == '%') {
		strbuf_addstr(format, "%%");
		cursor++;
	} else if (*cursor == 's') {
		timestamp_t timestamp = (timestamp_t)tm_to_time_t(time);
		int offset_minutes = (timezone_offset / 100) * 60 +
			timezone_offset % 100;
		if (offset_minutes < 0)
			timestamp += (timestamp_t)(-offset_minutes) * 60;
		else
			timestamp -= (timestamp_t)offset_minutes * 60;
		strbuf_addf(format, "%" PRItime, timestamp);
		cursor++;
	} else if (*cursor == 'z') {
		strbuf_addf(format, "%+05d", timezone_offset);
		cursor++;
	} else if (*cursor == 'Z' && suppress_timezone_name) {
		cursor++;
	} else {
		strbuf_addch(format, '%');
	}
	*input = cursor;
}

void strbuf_addftime(struct strbuf *buffer, const char *format,
		     const struct tm *time, int timezone_offset,
		     int suppress_timezone_name)
{
	struct strbuf expanded = STRBUF_INIT;
	const char *cursor = format;
	size_t capacity = 128;
	size_t length;
	int added_sentinel = 0;

	while (*cursor) {
		if (*cursor != '%') {
			strbuf_addch(&expanded, *cursor++);
			continue;
		}
		cursor++;
		append_strftime_directive(&expanded, &cursor, time,
					  timezone_offset,
					  suppress_timezone_name);
	}

	for (;;) {
		strbuf_grow(buffer, capacity);
		length = strftime(buffer->buf + buffer->len,
				  buffer->alloc - buffer->len,
				  expanded.buf ? expanded.buf : "", time);
		if (length)
			break;
		if (!*format)
			break;
		if (!added_sentinel) {
			strbuf_addch(&expanded, ' ');
			added_sentinel = 1;
		}
		if (capacity > SIZE_MAX / 2)
			out_of_memory();
		capacity *= 2;
	}
	if (added_sentinel && length)
		length--;
	buffer->len += length;
	buffer->buf[buffer->len] = '\0';
	strbuf_release(&expanded);
}
