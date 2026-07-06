#ifndef DATE_H
#define DATE_H

#include "git-compat-util.h"

struct strbuf;

enum date_mode_type {
	DATE_NORMAL = 0,
	DATE_HUMAN,
	DATE_RELATIVE,
	DATE_SHORT,
	DATE_ISO8601,
	DATE_ISO8601_STRICT,
	DATE_RFC2822,
	DATE_STRFTIME,
	DATE_RAW,
	DATE_UNIX
};

struct date_mode {
	enum date_mode_type type;
	int local;
	const char *strftime_fmt;
};

#define DATE_MODE_INIT { .type = DATE_NORMAL }
#define DATE_MODE(t) date_mode_from_type(DATE_##t)

struct date_mode date_mode_from_type(enum date_mode_type type);
const char *show_date(timestamp_t time, int timezone, struct date_mode mode);
void parse_date_format(const char *format, struct date_mode *mode);
void date_mode_release(struct date_mode *mode);
void show_date_relative(timestamp_t time, struct strbuf *timebuf);
int parse_date(const char *date, struct strbuf *out);
int parse_date_basic(const char *date, timestamp_t *timestamp, int *offset);
int parse_expiry_date(const char *date, timestamp_t *timestamp);
void datestamp(struct strbuf *out);
#define approxidate(s) approxidate_careful((s), NULL)
timestamp_t approxidate_careful(const char *date, int *error);
timestamp_t dateish_internal_approxidate_at(const char *date,
						timestamp_t now,
						int *error);
int date_overflows(timestamp_t date);
time_t tm_to_time_t(const struct tm *time);

#endif
