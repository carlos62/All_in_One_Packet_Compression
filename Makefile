CC          ?= gcc
CFLAGS       = -std=c11 -Wall -Wextra -Wpedantic -fno-strict-aliasing
OPTFLAGS    ?= -O3 -DNDEBUG
DBGFLAGS     = -O0 -g3 -fsanitize=address,undefined

LIB_SRCS     = pihc/pihc.c utfc/utfc.c lic/LIC.c aioc.c
SOVER        = 0
VERSION      = 0.1.0
LIB_REAL     = libAiOC.so.$(VERSION)
LIB_SONAME   = libAiOC.so.$(SOVER)
LIB_DEV      = libAiOC.so

TEST_SRC     = aioc_test.c
TARGET       = aioc_test

PREFIX      ?= /usr/local
LIBDIR      ?= $(PREFIX)/lib64
INCDIR      ?= $(PREFIX)/include/aioc

.PHONY: all lib release debug check install uninstall clean

all: release

lib: $(LIB_REAL)

$(LIB_REAL): $(LIB_SRCS) aioc.h
	$(CC) $(CFLAGS) $(OPTFLAGS) -fPIC -shared -Wl,-soname,$(LIB_SONAME) $(LIB_SRCS) -o $(LIB_REAL)
	ln -sf $(LIB_REAL) $(LIB_SONAME)
	ln -sf $(LIB_SONAME) $(LIB_DEV)

$(TARGET): $(LIB_REAL) $(TEST_SRC)
	$(CC) $(CFLAGS) $(OPTFLAGS) $(TEST_SRC) -L. -Wl,-rpath,'$$ORIGIN:$(LIBDIR)' -lAiOC -o $(TARGET)

release: $(LIB_REAL) $(TARGET)

debug: $(LIB_SRCS) $(TEST_SRC) aioc.h
	$(CC) $(CFLAGS) $(DBGFLAGS) $(LIB_SRCS) $(TEST_SRC) -o $(TARGET)_dbg

check: $(LIB_SRCS) aioc.h
	$(CC) $(CFLAGS) -O2 -fsyntax-only $(LIB_SRCS)

install: release
	install -d $(DESTDIR)$(INCDIR)/pihc $(DESTDIR)$(INCDIR)/utfc $(DESTDIR)$(INCDIR)/lic
	install -m 0644 aioc.h $(DESTDIR)$(INCDIR)/
	install -m 0644 pihc/pihc.h $(DESTDIR)$(INCDIR)/pihc/
	install -m 0644 utfc/utfc.h $(DESTDIR)$(INCDIR)/utfc/
	install -m 0644 lic/LIC.h $(DESTDIR)$(INCDIR)/lic/
	install -d $(DESTDIR)$(LIBDIR) $(DESTDIR)$(PREFIX)/bin
	install -m 0755 $(LIB_REAL) $(DESTDIR)$(LIBDIR)/$(LIB_REAL)
	ln -sf $(LIB_REAL) $(DESTDIR)$(LIBDIR)/$(LIB_SONAME)
	ln -sf $(LIB_SONAME) $(DESTDIR)$(LIBDIR)/$(LIB_DEV)
	install -m 0755 $(TARGET) $(DESTDIR)$(PREFIX)/bin/$(TARGET)
ifeq ($(DESTDIR),)
	-ldconfig
endif

uninstall:
	rm -f $(DESTDIR)$(LIBDIR)/libAiOC.so*
	rm -f $(DESTDIR)$(PREFIX)/bin/$(TARGET)
	rm -rf $(DESTDIR)$(INCDIR)
ifeq ($(DESTDIR),)
	-ldconfig
endif

clean:
	rm -f libAiOC.so* $(TARGET) $(TARGET)_dbg *.o
