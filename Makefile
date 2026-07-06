CC ?= cc
AR ?= ar
RANLIB ?= ranlib
INSTALL ?= install
PKG_CONFIG ?= pkg-config

PREFIX ?= /usr/local
LIBDIR ?= $(PREFIX)/lib
INCLUDEDIR ?= $(PREFIX)/include
PKGCONFIGDIR ?= $(LIBDIR)/pkgconfig

CPPFLAGS ?=
CFLAGS ?= -O2
LDFLAGS ?=

VERSION_MAJOR := 0
VERSION_MINOR := 1
VERSION_PATCH := 0
VERSION := $(VERSION_MAJOR).$(VERSION_MINOR).$(VERSION_PATCH)

WARNINGS := -Wall -Wextra -Wpedantic -Wconversion -Wshadow \
	-Wstrict-prototypes -Wmissing-prototypes
COMMON_FLAGS := -std=c11 -D_POSIX_C_SOURCE=200809L $(WARNINGS) \
	-fvisibility=hidden \
	-Iinclude -Isrc/internal -include src/internal/rename.h
VENDOR_FLAGS := -std=c11 -D_POSIX_C_SOURCE=200809L \
	-Wall -Wextra -Wpedantic -Wno-sign-compare \
	-fvisibility=hidden -Iinclude -Isrc/internal \
	-include src/internal/rename.h
LIB_SOURCES := src/dateish.c src/compat.c src/vendor/git-date.c
LIB_OBJECTS := $(LIB_SOURCES:%.c=build/%.o)

UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
SHARED_LIBRARY := build/libdateish.$(VERSION_MAJOR).dylib
SHARED_LINK_FLAGS := -dynamiclib \
	-Wl,-install_name,$(LIBDIR)/libdateish.$(VERSION_MAJOR).dylib \
	-Wl,-current_version,$(VERSION) -Wl,-compatibility_version,$(VERSION_MAJOR)
else
SHARED_LIBRARY := build/libdateish.so.$(VERSION)
SHARED_LINK_FLAGS := -shared -Wl,-soname,libdateish.so.$(VERSION_MAJOR)
endif

.PHONY: all clean test check install uninstall

all: build/libdateish.a $(SHARED_LIBRARY) build/dateish.pc

build/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(COMMON_FLAGS) -fPIC \
		-DDATEISH_BUILD -c $< -o $@

build/src/vendor/%.o: src/vendor/%.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VENDOR_FLAGS) -fPIC \
		-DDATEISH_BUILD -c $< -o $@

build/libdateish.a: $(LIB_OBJECTS)
	$(AR) rcs $@ $^
	$(RANLIB) $@

$(SHARED_LIBRARY): $(LIB_OBJECTS)
	$(CC) $(LDFLAGS) $(SHARED_LINK_FLAGS) -o $@ $^
ifeq ($(UNAME_S),Darwin)
	ln -sf libdateish.$(VERSION_MAJOR).dylib build/libdateish.dylib
else
	ln -sf libdateish.so.$(VERSION) \
		build/libdateish.so.$(VERSION_MAJOR)
	ln -sf libdateish.so.$(VERSION_MAJOR) build/libdateish.so
endif

build/dateish.pc: dateish.pc.in
	@mkdir -p $(@D)
	sed -e 's|@PREFIX@|$(PREFIX)|g' \
	    -e 's|@LIBDIR@|$(LIBDIR)|g' \
	    -e 's|@INCLUDEDIR@|$(INCLUDEDIR)|g' \
	    -e 's|@VERSION@|$(VERSION)|g' $< >$@

build/test-dateish: tests/test-dateish.c build/libdateish.a
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 -D_POSIX_C_SOURCE=200809L \
		$(WARNINGS) -Iinclude \
		$< build/libdateish.a $(LDFLAGS) -o $@

test check: build/test-dateish
	TZ=UTC ./build/test-dateish

install: all
	$(INSTALL) -d "$(DESTDIR)$(INCLUDEDIR)" "$(DESTDIR)$(LIBDIR)" \
		"$(DESTDIR)$(PKGCONFIGDIR)"
	$(INSTALL) -m 0644 include/dateish.h \
		"$(DESTDIR)$(INCLUDEDIR)/dateish.h"
	$(INSTALL) -m 0644 build/libdateish.a "$(DESTDIR)$(LIBDIR)/"
	$(INSTALL) -m 0755 $(SHARED_LIBRARY) "$(DESTDIR)$(LIBDIR)/"
	$(INSTALL) -m 0644 build/dateish.pc \
		"$(DESTDIR)$(PKGCONFIGDIR)/dateish.pc"
ifeq ($(UNAME_S),Darwin)
	cd "$(DESTDIR)$(LIBDIR)" && \
		ln -sf libdateish.$(VERSION_MAJOR).dylib \
			libdateish.dylib
else
	cd "$(DESTDIR)$(LIBDIR)" && \
		ln -sf libdateish.so.$(VERSION) \
			libdateish.so.$(VERSION_MAJOR) && \
		ln -sf libdateish.so.$(VERSION_MAJOR) libdateish.so
endif

uninstall:
	rm -f "$(DESTDIR)$(INCLUDEDIR)/dateish.h"
	rm -f "$(DESTDIR)$(LIBDIR)/libdateish.a"
	rm -f "$(DESTDIR)$(LIBDIR)/libdateish.so"*
	rm -f "$(DESTDIR)$(LIBDIR)/libdateish."*.dylib
	rm -f "$(DESTDIR)$(PKGCONFIGDIR)/dateish.pc"

clean:
	rm -rf build
