#include "dateish.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int failures;

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "%s:%d: check failed: %s\n", \
			__FILE__, __LINE__, #condition); \
		failures++; \
	} \
} while (0)

static void check_parse(const char *input, uint64_t timestamp, int offset)
{
	struct dateish parsed;
	int error = dateish_parse(input, &parsed);

	if (error != DATEISH_OK) {
		fprintf(stderr, "parse failed for '%s': %s\n", input,
			dateish_error_string(error));
		failures++;
		return;
	}
	CHECK(parsed.timestamp == timestamp);
	CHECK(parsed.offset_minutes == offset);
}

static void check_invalid_parse(const char *input)
{
	struct dateish parsed;
	CHECK(dateish_parse(input, &parsed) == DATEISH_INVALID);
}

static void check_format(const char *format, uint64_t timestamp,
			 int offset, const char *expected)
{
	struct dateish_format_options options =
		DATEISH_FORMAT_OPTIONS_INIT;
	char output[256];
	size_t required = 0;
	int error;

	error = dateish_format_options_parse(format, &options);
	CHECK(error == DATEISH_OK);
	if (error)
		return;
	error = dateish_format(timestamp, offset, &options, output,
				   sizeof(output), &required);
	CHECK(error == DATEISH_OK);
	if (!error)
		CHECK(!strcmp(output, expected));
	CHECK(required == strlen(expected) + 1);
}

static void check_approx(const char *input, uint64_t expected)
{
	uint64_t result = 0;
	int error = dateish_parse_approx_at(input, 1251660000, &result);

	if (error != DATEISH_OK) {
		fprintf(stderr, "approxidate failed for '%s': %s\n", input,
			dateish_error_string(error));
		failures++;
		return;
	}
	if (result != expected) {
		fprintf(stderr,
			"approxidate mismatch for '%s': got %" PRIu64
			", expected %" PRIu64 "\n",
			input, result, expected);
		failures++;
	}
}

static void test_strict_parsing(void)
{
	check_parse("2008-02-14 20:30:45", 1203021045, 0);
	check_parse("2008-02-14 20:30:45 -0500", 1203039045, -300);
	check_parse("20080214T203045-04:00", 1203035445, -240);
	check_parse("20080214T20", 1203019200, 0);
	check_parse("2008.02.14 20:30:45 -0500", 1203039045, -300);
	check_parse("2008-02-14 20:30:45.019-04:00", 1203035445, -240);
	check_parse("2008-02-14 20:30:45 -0015", 1203021945, -15);
	check_parse("Thu, 7 Apr 2005 15:14:13 -0700", 1112912053, -420);
	check_parse("@0 +0000", 0, 0);
	check_parse("@99999999 +0000", 99999999, 0);
	check_invalid_parse("2008");
	check_invalid_parse("2008-02");
	check_invalid_parse("1969-12-31 23:59:59 Z");
	check_invalid_parse("1970-01-01 00:00:00 +01");
}

static void test_formatting(void)
{
	check_format("iso8601", 1466000000, 120,
		     "2016-06-15 16:13:20 +0200");
	check_format("iso8601-strict", 1466000000, 120,
		     "2016-06-15T16:13:20+02:00");
	check_format("iso8601-strict", 1466000000, 0,
		     "2016-06-15T14:13:20Z");
	check_format("rfc2822", 1466000000, 120,
		     "Wed, 15 Jun 2016 16:13:20 +0200");
	check_format("short", 1466000000, 120, "2016-06-15");
	check_format("default", 1466000000, 120,
		     "Wed Jun 15 16:13:20 2016 +0200");
	check_format("raw", 1466000000, 120, "1466000000 +0200");
	check_format("unix", 1466000000, 120, "1466000000");
	check_format("format:%Y-%m-%d %H:%M:%S", 1466000000, 120,
		     "2016-06-15 16:13:20");
	check_format("format:%s", 123456789, 754, "123456789");
	check_format("format:%z", 1466000000, 120, "+0200");
	check_format("format:%%z", 1466000000, 120, "%z");
	check_format("format:%Z", 1466000000, 120, "");
	check_format("iso-local", 1466000000, 120,
		     "2016-06-15 14:13:20 +0000");
	check_format("iso", 5758122296, -240,
		     "2152-06-19 18:24:56 -0400");
	check_format("raw", UINT64_MAX, 0,
		     "18446744073709551615 +0000");
}

static void test_approxidate(void)
{
	check_approx("now", 1251660000);
	check_approx("today", 1251590400);
	check_approx("5 seconds ago", 1251659995);
	check_approx("10.minutes.ago", 1251659400);
	check_approx("yesterday", 1251573600);
	check_approx("3.weeks.ago", 1249845600);
	check_approx("2.years.3.months.ago", 1180552800);
	check_approx("6pm yesterday", 1251568800);
	check_approx("last Friday at noon", 1251460800);
	check_approx("tea last saturday", 1251565200);
	check_approx("July 5th", 1246821600);
	check_approx("6AM, June 7, 2009", 1244354400);
	check_approx("@2000 +0000", 2000);
}

static void test_relative(void)
{
	char output[64];
	size_t required;

	CHECK(dateish_format_relative_at(1251659995, 1251660000,
					    output, sizeof(output),
					    &required) == DATEISH_OK);
	CHECK(!strcmp(output, "5 seconds ago"));
	CHECK(required == sizeof("5 seconds ago"));

	CHECK(dateish_format_relative_at(1251660001, 1251660000,
					    output, sizeof(output),
					    NULL) == DATEISH_OK);
	CHECK(!strcmp(output, "in the future"));

	CHECK(dateish_format_relative_at(1251660000 - 37500000,
					    1251660000, output,
					    sizeof(output),
					    NULL) == DATEISH_OK);
	CHECK(!strcmp(output, "1 year, 2 months ago"));
}

static void test_api_errors(void)
{
	struct dateish_format_options options =
		DATEISH_FORMAT_OPTIONS_INIT;
	char tiny[2] = { 'x', '\0' };
	size_t required = 0;
	uint64_t timestamp;

	CHECK(dateish_parse(NULL, NULL) == DATEISH_INVALID);
	CHECK(dateish_format_options_parse("nonsense", &options) ==
	      DATEISH_INVALID_FORMAT);
	CHECK(dateish_format(1466000000, 0, &options, tiny,
				 sizeof(tiny), &required) ==
	      DATEISH_BUFFER_TOO_SMALL);
	CHECK(tiny[0] == '\0');
	CHECK(required > sizeof(tiny));
	CHECK(dateish_parse_approx_at("not a date", 1251660000,
					  &timestamp) ==
	      DATEISH_INVALID);
}

static void test_conversions(void)
{
	struct tm time = { 0 };
	struct dateish now;
	uint64_t timestamp;

	time.tm_year = 70;
	time.tm_mon = 0;
	time.tm_mday = 1;
	CHECK(dateish_tm_to_timestamp(&time, &timestamp) ==
	      DATEISH_OK);
	CHECK(timestamp == 0);

	time.tm_year = 69;
	CHECK(dateish_tm_to_timestamp(&time, &timestamp) ==
	      DATEISH_RANGE);
	CHECK(dateish_now(&now) == DATEISH_OK);
	CHECK(now.offset_minutes == 0);
}

static void test_expiry_and_allocation(void)
{
	struct dateish_format_options options =
		DATEISH_FORMAT_OPTIONS_INIT;
	uint64_t timestamp;
	char *formatted;

	CHECK(dateish_parse_expiry("never", &timestamp) == DATEISH_OK);
	CHECK(timestamp == 0);
	CHECK(dateish_parse_expiry("all", &timestamp) == DATEISH_OK);
	CHECK(timestamp == UINT64_MAX);

	options.type = DATEISH_FORMAT_ISO8601_STRICT;
	formatted = dateish_format_alloc(1466000000, 0, &options);
	CHECK(formatted != NULL);
	if (formatted)
		CHECK(!strcmp(formatted, "2016-06-15T14:13:20Z"));
	dateish_free(formatted);
}

int main(void)
{
	tzset();
	test_strict_parsing();
	test_formatting();
	test_approxidate();
	test_relative();
	test_api_errors();
	test_conversions();
	test_expiry_and_allocation();

	if (failures) {
		fprintf(stderr, "%d test(s) failed\n", failures);
		return 1;
	}
	puts("all dateish tests passed");
	return 0;
}
