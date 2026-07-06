# dateish

`dateish` is a self-contained C extraction of Git's date parser and
formatter. It supports Git's strict date formats, human-oriented
`approxidate` expressions, relative dates, expiry dates, and all date output
formats supported by Git.

The only runtime dependency is the platform C/POSIX library.

## Build

```sh
make
make test
```

This produces `build/libdateish.a` and a versioned shared library.
`make install` also installs the public header and `dateish.pc`.

## Example

```c
#include <dateish.h>
#include <stdio.h>

int main(void)
{
    struct dateish date;
    struct dateish_format_options format =
        DATEISH_FORMAT_OPTIONS_INIT;
    char output[64];

    if (dateish_parse("Thu, 7 Apr 2005 15:14:13 -0700", &date))
        return 1;

    format.type = DATEISH_FORMAT_ISO8601_STRICT;
    if (dateish_format(date.timestamp, date.offset_minutes, &format,
                           output, sizeof(output), NULL))
        return 1;

    puts(output);
    return 0;
}
```

See [`include/dateish.h`](include/dateish.h) for the complete API.

## Compatibility and provenance

The parser is extracted from Git commit
`e9019fcafe0040228b8631c30f97ae1adb61bcdc`. The vendored source and the
small compatibility layer are maintained under the GPLv2 terms inherited
from Git. See [`ORIGIN.md`](ORIGIN.md) and [`LICENSE`](LICENSE).

The public API is independent of Git's internal `strbuf` and date types.
Timestamps are unsigned seconds since the Unix epoch; parsed timezone offsets
are minutes east of UTC.

Formatting uses a thread-local scratch buffer internally, so calls from
different threads do not share formatting state. Approximate dates and local
format modes follow the process's current timezone.
