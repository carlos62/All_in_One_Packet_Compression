CC           ?= gcc
CFLAGS        = -std=c11 -Wall -Wextra -Wpedantic -fno-strict-aliasing
OPTFLAGS64   ?= -O3 -march=native -DNDEBUG
OPTFLAGS32   ?= -O3 -m32 -march=i686 -DNDEBUG
DBGFLAGS      = -O0 -g3 -fsanitize=address,undefined

LIB_SRCS      = pihc/pihc.c utfc/utfc.c lic/LIC.c aioc.c
SOVER         = 0
VERSION       = 0.1.0
LIB_BASE      = libAiOC.so
LIB_SONAME    = $(LIB_BASE).$(SOVER)
LIB_REAL      = $(LIB_BASE).$(VERSION)

TEST_SRC      = aioc_test.c
TARGET64      = aioc_test
TARGET32      = aioc_test32

PREFIX       ?= /usr/local
INCDIR       ?= $(PREFIX)/include/aioc

UNAME_M      := $(shell uname -m)
HAS_32BIT    := $(shell printf 'int main(){return 0;}' | $(CC) -m32 -x c - -o /dev/null 2>/dev/null && echo 1 || echo 0)

ifeq ($(UNAME_M),x86_64)
  ifeq ($(shell test -d /usr/lib64 && echo 1 || echo 0),1)
    LIBDIR64 ?= $(PREFIX)/lib64
    LIBDIR32 ?= $(PREFIX)/lib
  else ifeq ($(shell test -d /usr/lib/x86_64-linux-gnu && echo 1 || echo 0),1)
    LIBDIR64 ?= $(PREFIX)/lib/x86_64-linux-gnu
    LIBDIR32 ?= $(PREFIX)/lib/i386-linux-gnu
  else
    LIBDIR64 ?= $(PREFIX)/lib64
    LIBDIR32 ?= $(PREFIX)/lib
  endif
else
  LIBDIR64   ?= $(PREFIX)/lib
  LIBDIR32   ?= $(PREFIX)/lib
endif

# Lokal mit RPATH, im OBS per "make RPATH_FLAGS=" leer übersteuerbar!
RPATH64      ?= -Wl,-rpath,'$$ORIGIN/build64:$(LIBDIR64)'
RPATH32      ?= -Wl,-rpath,'$$ORIGIN/build32:$(LIBDIR32)'
RPATH_FLAGS  ?= 1

ifeq ($(RPATH_FLAGS),)
  USE_RPATH64 =
  USE_RPATH32 =
else
  USE_RPATH64 = $(RPATH64)
  USE_RPATH32 = $(RPATH32)
endif

ifeq ($(UNAME_M)_$(HAS_32BIT),x86_64_1)
  ALL_LIBS    = build64/$(LIB_REAL) build32/$(LIB_REAL)
  ALL_BINS    = $(TARGET64) $(TARGET32)
else
  ALL_LIBS    = build64/$(LIB_REAL)
  ALL_BINS    = $(TARGET64)
endif

.PHONY: all lib release debug check install uninstall clean

all: release

lib: $(ALL_LIBS)

release: $(ALL_LIBS) $(ALL_BINS)

# --- 64-Bit ---
build64/$(LIB_REAL): $(LIB_SRCS) aioc.h
	mkdir -p build64
	$(CC) $(CFLAGS) $(OPTFLAGS64) -fPIC -shared -Wl,-soname,$(LIB_SONAME) $(LIB_SRCS) -o $@
	ln -sf $(LIB_REAL) build64/$(LIB_SONAME)
	ln -sf $(LIB_SONAME) build64/$(LIB_BASE)
	ln -sf build64/$(LIB_SONAME) $(LIB_SONAME)
	ln -sf build64/$(LIB_BASE) $(LIB_BASE)

$(TARGET64): build64/$(LIB_REAL) $(TEST_SRC)
	$(CC) $(CFLAGS) $(OPTFLAGS64) $(TEST_SRC) -Lbuild64 $(USE_RPATH64) -lAiOC -o $@

# --- 32-Bit ---
build32/$(LIB_REAL): $(LIB_SRCS) aioc.h
	mkdir -p build32
	$(CC) $(CFLAGS) $(OPTFLAGS32) -fPIC -shared -Wl,-soname,$(LIB_SONAME) $(LIB_SRCS) -o $@
	ln -sf $(LIB_REAL) build32/$(LIB_SONAME)
	ln -sf $(LIB_SONAME) build32/$(LIB_BASE)

$(TARGET32): build32/$(LIB_REAL) $(TEST_SRC)
	$(CC) $(CFLAGS) $(OPTFLAGS32) $(TEST_SRC) -Lbuild32 $(USE_RPATH32) -lAiOC -o $@

# --- Debug & Check ---
debug: $(LIB_SRCS) $(TEST_SRC) aioc.h
	$(CC) $(CFLAGS) $(DBGFLAGS) $(LIB_SRCS) $(TEST_SRC) -o $(TARGET64)_dbg

check: $(LIB_SRCS) aioc.h
	$(CC) $(CFLAGS) -O2 -fsyntax-only $(LIB_SRCS)

# --- Install ---
install: release
	install -d $(DESTDIR)$(INCDIR)/pihc $(DESTDIR)$(INCDIR)/utfc $(DESTDIR)$(INCDIR)/lic
	install -m 0644 aioc.h $(DESTDIR)$(INCDIR)/
	install -m 0644 pihc/pihc.h $(DESTDIR)$(INCDIR)/pihc/
	install -m 0644 utfc/utfc.h $(DESTDIR)$(INCDIR)/utfc/
	install -m 0644 lic/LIC.h $(DESTDIR)$(INCDIR)/lic/
	install -m 0644 lic/prng.h $(DESTDIR)$(INCDIR)/lic/
	install -d $(DESTDIR)$(LIBDIR64) $(DESTDIR)$(PREFIX)/bin
	install -m 0755 build64/$(LIB_REAL) $(DESTDIR)$(LIBDIR64)/$(LIB_REAL)
	ln -sf $(LIB_REAL) $(DESTDIR)$(LIBDIR64)/$(LIB_SONAME)
	ln -sf $(LIB_SONAME) $(DESTDIR)$(LIBDIR64)/$(LIB_BASE)
	install -m 0755 $(TARGET64) $(DESTDIR)$(PREFIX)/bin/$(TARGET64)
ifeq ($(UNAME_M)_$(HAS_32BIT),x86_64_1)
	install -d $(DESTDIR)$(LIBDIR32)
	install -m 0755 build32/$(LIB_REAL) $(DESTDIR)$(LIBDIR32)/$(LIB_REAL)
	ln -sf $(LIB_REAL) $(DESTDIR)$(LIBDIR32)/$(LIB_SONAME)
	ln -sf $(LIB_SONAME) $(DESTDIR)$(LIBDIR32)/$(LIB_BASE)
	install -m 0755 $(TARGET32) $(DESTDIR)$(PREFIX)/bin/$(TARGET32)
endif
	-ldconfig

uninstall:
	rm -f $(DESTDIR)$(LIBDIR64)/$(LIB_BASE)* $(DESTDIR)$(LIBDIR32)/$(LIB_BASE)*
	rm -f $(DESTDIR)$(PREFIX)/bin/$(TARGET64) $(DESTDIR)$(PREFIX)/bin/$(TARGET32)
	rm -rf $(DESTDIR)$(INCDIR)
	-ldconfig

clean:
	rm -rf build64 build32 $(LIB_BASE)* $(TARGET64) $(TARGET32) $(TARGET64)_dbg *.o
