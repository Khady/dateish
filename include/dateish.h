#ifndef DATEISH_H
#define DATEISH_H

#include <stddef.h>
#include <stdint.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) && defined(DATEISH_SHARED)
# if defined(DATEISH_BUILD)
#  define DATEISH_API __declspec(dllexport)
# else
#  define DATEISH_API __declspec(dllimport)
# endif
#elif defined(__GNUC__) || defined(__clang__)
# define DATEISH_API __attribute__((visibility("default")))
#else
# define DATEISH_API
#endif

typedef uint64_t dateish_timestamp;

enum dateish_error {
	DATEISH_OK = 0,
	DATEISH_INVALID = -1,
	DATEISH_RANGE = -2,
	DATEISH_NO_MEMORY = -3,
	DATEISH_BUFFER_TOO_SMALL = -4,
	DATEISH_INVALID_FORMAT = -5
};

enum dateish_format_type {
	DATEISH_FORMAT_NORMAL = 0,
	DATEISH_FORMAT_HUMAN,
	DATEISH_FORMAT_RELATIVE,
	DATEISH_FORMAT_SHORT,
	DATEISH_FORMAT_ISO8601,
	DATEISH_FORMAT_ISO8601_STRICT,
	DATEISH_FORMAT_RFC2822,
	DATEISH_FORMAT_STRFTIME,
	DATEISH_FORMAT_RAW,
	DATEISH_FORMAT_UNIX
};

struct dateish {
	dateish_timestamp timestamp;
	/* Minutes east of UTC, for example -300 for -0500. */
	int offset_minutes;
};

struct dateish_format_options {
	enum dateish_format_type type;
	int local;
	/* Required only for DATEISH_FORMAT_STRFTIME. Not owned. */
	const char *strftime_format;
};

#define DATEISH_FORMAT_OPTIONS_INIT \
	{ DATEISH_FORMAT_NORMAL, 0, NULL }

/*
 * Parse Git's strict date syntax. This accepts RFC 2822, ISO 8601 and
 * Git's "<timestamp> <offset>" object-header representation.
 */
DATEISH_API int dateish_parse(const char *input,
				      struct dateish *result);

/*
 * Parse Git's human-oriented approxidate syntax, such as "yesterday",
 * "2 weeks ago", or "last Friday at noon".
 */
DATEISH_API int dateish_parse_approx(const char *input,
					     dateish_timestamp *result);

/*
 * Deterministic form of dateish_parse_approx(). "now" is interpreted
 * in the process's local timezone, matching Git.
 */
DATEISH_API int dateish_parse_approx_at(
	const char *input,
	dateish_timestamp now,
	dateish_timestamp *result);

/*
 * Parse Git's expiry-date syntax. "never"/"false" produce zero and
 * "all"/"now" produce UINT64_MAX.
 */
DATEISH_API int dateish_parse_expiry(
	const char *input,
	dateish_timestamp *result);

/* Get the current timestamp and local timezone offset. */
DATEISH_API int dateish_now(struct dateish *result);

/*
 * Convert a broken-down UTC time to a timestamp. This intentionally matches
 * Git's conversion range (1970 through 2099) and does not normalize fields.
 */
DATEISH_API int dateish_tm_to_timestamp(
	const struct tm *time,
	dateish_timestamp *result);

/*
 * Parse a Git date-format name: default, human, relative, short, iso8601,
 * iso8601-strict, rfc2822, raw, unix, format:<strftime>, and their -local
 * forms. For a custom strftime format, storage points inside "input".
 */
DATEISH_API int dateish_format_options_parse(
	const char *input,
	struct dateish_format_options *result);

/*
 * Format a timestamp. offset_minutes is ignored when options.local is set.
 * If output is NULL or output_size is zero, the required size is still
 * returned through required_size. required_size includes the trailing NUL.
 */
DATEISH_API int dateish_format(
	dateish_timestamp timestamp,
	int offset_minutes,
	const struct dateish_format_options *options,
	char *output,
	size_t output_size,
	size_t *required_size);

/* Allocating convenience form. Release the result with dateish_free(). */
DATEISH_API char *dateish_format_alloc(
	dateish_timestamp timestamp,
	int offset_minutes,
	const struct dateish_format_options *options);

/*
 * Format a relative age using an explicit reference time. This is the
 * deterministic counterpart to DATEISH_FORMAT_RELATIVE.
 */
DATEISH_API int dateish_format_relative_at(
	dateish_timestamp timestamp,
	dateish_timestamp now,
	char *output,
	size_t output_size,
	size_t *required_size);

/* Return whether a timestamp can be handled by this platform's time_t. */
DATEISH_API int dateish_timestamp_is_representable(
	dateish_timestamp timestamp);

DATEISH_API const char *dateish_error_string(int error);
DATEISH_API void dateish_free(void *pointer);

#ifdef __cplusplus
}
#endif

#endif
