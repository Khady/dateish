#include "dateish.h"

#include "internal/rename.h"
#include "internal/date.h"

#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

static int valid_arguments(const char *input, const void *output)
{
	return input && output;
}

static int offset_to_git(int offset_minutes, int *result)
{
	int absolute;
	int sign;

	if (offset_minutes <= -24 * 60 || offset_minutes >= 24 * 60)
		return DATEISH_RANGE;
	sign = offset_minutes < 0 ? -1 : 1;
	absolute = offset_minutes < 0 ? -offset_minutes : offset_minutes;
	*result = sign * ((absolute / 60) * 100 + absolute % 60);
	return DATEISH_OK;
}

static int copy_result(const char *source, char *output, size_t output_size,
		       size_t *required_size)
{
	size_t required = strlen(source) + 1;

	if (required_size)
		*required_size = required;
	if (!output || !output_size)
		return DATEISH_BUFFER_TOO_SMALL;
	if (output_size < required) {
		output[0] = '\0';
		return DATEISH_BUFFER_TOO_SMALL;
	}
	memcpy(output, source, required);
	return DATEISH_OK;
}

int dateish_parse(const char *input, struct dateish *result)
{
	timestamp_t timestamp;
	int offset;

	if (!valid_arguments(input, result))
		return DATEISH_INVALID;
	if (dateish_internal_parse_basic(input, &timestamp, &offset))
		return DATEISH_INVALID;
	result->timestamp = timestamp;
	result->offset_minutes = offset;
	return DATEISH_OK;
}

int dateish_parse_approx(const char *input,
			     dateish_timestamp *result)
{
	timestamp_t timestamp;
	int error = 0;

	if (!valid_arguments(input, result))
		return DATEISH_INVALID;
	timestamp = dateish_internal_approxidate(input, &error);
	if (error)
		return DATEISH_INVALID;
	*result = timestamp;
	return DATEISH_OK;
}

int dateish_parse_approx_at(const char *input,
				dateish_timestamp now,
				dateish_timestamp *result)
{
	timestamp_t timestamp;
	int error = 0;

	if (!valid_arguments(input, result))
		return DATEISH_INVALID;
	if (!dateish_timestamp_is_representable(now))
		return DATEISH_RANGE;
	timestamp = dateish_internal_approxidate_at(input, now, &error);
	if (error)
		return DATEISH_INVALID;
	*result = timestamp;
	return DATEISH_OK;
}

int dateish_parse_expiry(const char *input,
			     dateish_timestamp *result)
{
	timestamp_t timestamp;

	if (!valid_arguments(input, result))
		return DATEISH_INVALID;
	if (dateish_internal_parse_expiry(input, &timestamp))
		return DATEISH_INVALID;
	*result = timestamp;
	return DATEISH_OK;
}

int dateish_now(struct dateish *result)
{
	time_t now;
	struct tm local;
	time_t local_as_utc;

	if (!result)
		return DATEISH_INVALID;
	now = time(NULL);
	if (now < 0 || !localtime_r(&now, &local))
		return DATEISH_RANGE;
	local_as_utc = dateish_internal_tm_to_time_t(&local);
	if (local_as_utc < 0)
		return DATEISH_RANGE;
	result->timestamp = (dateish_timestamp)now;
	result->offset_minutes = (int)((local_as_utc - now) / 60);
	return DATEISH_OK;
}

int dateish_tm_to_timestamp(const struct tm *time,
				dateish_timestamp *result)
{
	time_t converted;

	if (!time || !result)
		return DATEISH_INVALID;
	converted = dateish_internal_tm_to_time_t(time);
	if (converted < 0)
		return DATEISH_RANGE;
	*result = (dateish_timestamp)converted;
	return DATEISH_OK;
}

static int parse_named_format(const char *input,
			      enum dateish_format_type *type,
			      const char **remainder)
{
	struct mapping {
		const char *name;
		enum dateish_format_type type;
	};
	static const struct mapping mappings[] = {
		{ "relative", DATEISH_FORMAT_RELATIVE },
		{ "iso8601-strict", DATEISH_FORMAT_ISO8601_STRICT },
		{ "iso-strict", DATEISH_FORMAT_ISO8601_STRICT },
		{ "iso8601", DATEISH_FORMAT_ISO8601 },
		{ "iso", DATEISH_FORMAT_ISO8601 },
		{ "rfc2822", DATEISH_FORMAT_RFC2822 },
		{ "rfc", DATEISH_FORMAT_RFC2822 },
		{ "short", DATEISH_FORMAT_SHORT },
		{ "default", DATEISH_FORMAT_NORMAL },
		{ "human", DATEISH_FORMAT_HUMAN },
		{ "raw", DATEISH_FORMAT_RAW },
		{ "unix", DATEISH_FORMAT_UNIX },
		{ "format", DATEISH_FORMAT_STRFTIME }
	};
	size_t index;

	for (index = 0; index < sizeof(mappings) / sizeof(mappings[0]);
	     index++) {
		size_t length = strlen(mappings[index].name);
		if (!strncmp(input, mappings[index].name, length)) {
			*type = mappings[index].type;
			*remainder = input + length;
			return DATEISH_OK;
		}
	}
	return DATEISH_INVALID_FORMAT;
}

int dateish_format_options_parse(
	const char *input,
	struct dateish_format_options *result)
{
	const char *cursor;
	enum dateish_format_type type;
	int local = 0;

	if (!valid_arguments(input, result))
		return DATEISH_INVALID;
	if (!strncmp(input, "auto:", 5))
		input = isatty(STDOUT_FILENO) ? input + 5 : "default";
	if (!strcmp(input, "local"))
		input = "default-local";
	if (parse_named_format(input, &type, &cursor))
		return DATEISH_INVALID_FORMAT;
	if (!strncmp(cursor, "-local", 6)) {
		local = 1;
		cursor += 6;
	}
	if (type == DATEISH_FORMAT_STRFTIME) {
		if (*cursor != ':')
			return DATEISH_INVALID_FORMAT;
		cursor++;
	} else if (*cursor) {
		return DATEISH_INVALID_FORMAT;
	}

	result->type = type;
	result->local = local;
	result->strftime_format =
		type == DATEISH_FORMAT_STRFTIME ? cursor : NULL;
	return DATEISH_OK;
}

static int to_internal_mode(const struct dateish_format_options *options,
			    struct date_mode *mode)
{
	if (!options || !mode)
		return DATEISH_INVALID;
	if (options->type < DATEISH_FORMAT_NORMAL ||
	    options->type > DATEISH_FORMAT_UNIX)
		return DATEISH_INVALID_FORMAT;
	if (options->type == DATEISH_FORMAT_STRFTIME &&
	    !options->strftime_format)
		return DATEISH_INVALID_FORMAT;

	mode->type = (enum date_mode_type)options->type;
	mode->local = !!options->local;
	mode->strftime_fmt = options->strftime_format;
	return DATEISH_OK;
}

static int formatting_timestamp_is_valid(
	dateish_timestamp timestamp,
	int offset_minutes,
	const struct dateish_format_options *options)
{
	dateish_timestamp adjusted = timestamp;
	uint64_t seconds;

	if (options->type == DATEISH_FORMAT_RAW ||
	    options->type == DATEISH_FORMAT_UNIX ||
	    options->type == DATEISH_FORMAT_RELATIVE)
		return 1;
	if (options->local)
		return dateish_timestamp_is_representable(timestamp);

	if (offset_minutes < 0) {
		seconds = (uint64_t)(-offset_minutes) * 60;
		if (seconds > timestamp)
			return 0;
		adjusted -= seconds;
	} else {
		seconds = (uint64_t)offset_minutes * 60;
		if (UINT64_MAX - adjusted < seconds)
			return 0;
		adjusted += seconds;
	}
	return dateish_timestamp_is_representable(adjusted);
}

int dateish_format(dateish_timestamp timestamp,
		       int offset_minutes,
		       const struct dateish_format_options *options,
		       char *output,
		       size_t output_size,
		       size_t *required_size)
{
	struct date_mode mode;
	const char *formatted;
	int git_offset;
	int error;

	error = to_internal_mode(options, &mode);
	if (error)
		return error;
	error = offset_to_git(offset_minutes, &git_offset);
	if (error)
		return error;
	if (!formatting_timestamp_is_valid(timestamp, offset_minutes, options))
		return DATEISH_RANGE;

	formatted = dateish_internal_show_date(timestamp, git_offset, mode);
	return copy_result(formatted, output, output_size, required_size);
}

char *dateish_format_alloc(
	dateish_timestamp timestamp,
	int offset_minutes,
	const struct dateish_format_options *options)
{
	size_t size = 0;
	char *result;

	if (dateish_format(timestamp, offset_minutes, options,
			       NULL, 0, &size) != DATEISH_BUFFER_TOO_SMALL)
		return NULL;
	result = malloc(size);
	if (!result)
		return NULL;
	if (dateish_format(timestamp, offset_minutes, options,
			       result, size, NULL)) {
		free(result);
		return NULL;
	}
	return result;
}

static int relative_text(dateish_timestamp timestamp,
			 dateish_timestamp now,
			 char *buffer, size_t size)
{
	uint64_t difference;
	uint64_t years;
	uint64_t months;

	if (now < timestamp)
		return snprintf(buffer, size, "in the future");
	difference = now - timestamp;
	if (difference < 90)
		return snprintf(buffer, size, "%" PRIu64 " second%s ago",
				difference, difference == 1 ? "" : "s");
	difference = (difference + 30) / 60;
	if (difference < 90)
		return snprintf(buffer, size, "%" PRIu64 " minute%s ago",
				difference, difference == 1 ? "" : "s");
	difference = (difference + 30) / 60;
	if (difference < 36)
		return snprintf(buffer, size, "%" PRIu64 " hour%s ago",
				difference, difference == 1 ? "" : "s");
	difference = (difference + 12) / 24;
	if (difference < 14)
		return snprintf(buffer, size, "%" PRIu64 " day%s ago",
				difference, difference == 1 ? "" : "s");
	if (difference < 70) {
		difference = (difference + 3) / 7;
		return snprintf(buffer, size, "%" PRIu64 " week%s ago",
				difference, difference == 1 ? "" : "s");
	}
	if (difference < 365) {
		difference = (difference + 15) / 30;
		return snprintf(buffer, size, "%" PRIu64 " month%s ago",
				difference, difference == 1 ? "" : "s");
	}
	if (difference < 1825) {
		months = (difference * 12 * 2 + 365) / (365 * 2);
		years = months / 12;
		months %= 12;
		if (months)
			return snprintf(buffer, size,
					"%" PRIu64 " year%s, %" PRIu64
					" month%s ago",
					years, years == 1 ? "" : "s",
					months, months == 1 ? "" : "s");
		return snprintf(buffer, size, "%" PRIu64 " year%s ago",
				years, years == 1 ? "" : "s");
	}
	years = (difference + 183) / 365;
	return snprintf(buffer, size, "%" PRIu64 " year%s ago",
			years, years == 1 ? "" : "s");
}

int dateish_format_relative_at(dateish_timestamp timestamp,
				   dateish_timestamp now,
				   char *output,
				   size_t output_size,
				   size_t *required_size)
{
	char temporary[128];
	int length = relative_text(timestamp, now, temporary,
				   sizeof(temporary));

	if (length < 0 || (size_t)length >= sizeof(temporary))
		return DATEISH_RANGE;
	return copy_result(temporary, output, output_size, required_size);
}

int dateish_timestamp_is_representable(
	dateish_timestamp timestamp)
{
	return !dateish_internal_overflows(timestamp);
}

const char *dateish_error_string(int error)
{
	switch (error) {
	case DATEISH_OK:
		return "success";
	case DATEISH_INVALID:
		return "invalid date or argument";
	case DATEISH_RANGE:
		return "date is outside the supported range";
	case DATEISH_NO_MEMORY:
		return "out of memory";
	case DATEISH_BUFFER_TOO_SMALL:
		return "output buffer is too small";
	case DATEISH_INVALID_FORMAT:
		return "invalid date format";
	default:
		return "unknown error";
	}
}

void dateish_free(void *pointer)
{
	free(pointer);
}
