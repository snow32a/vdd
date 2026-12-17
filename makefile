CFLAGS += -fPIC -Iinclude -Isrc/backends/gl/include
LDFLAGS += -shared
LDLIBS += -lGL -lm

SRC := $(wildcard src/*.c) \
       $(wildcard src/backends/*/*.c)

build/libvdd.so: $(SRC)
	$(CC) $(CFLAGS) $(SRC) $(LDFLAGS) $(LDLIBS) -o $@

PREFIX ?= /usr
DESTDIR ?=

INCLUDEDIR := $(PREFIX)/include/vdd
LIBDIR := $(PREFIX)/lib

install: build/libvdd.so
	install -Dm755 build/libvdd.so \
	    $(DESTDIR)$(LIBDIR)/libvdd.so
	install -Dm644 include/vdd.h \
	    $(DESTDIR)$(INCLUDEDIR)/vdd.h

uninstall:
	rm -f $(DESTDIR)$(LIBDIR)/libvdd.so
	rm -f $(DESTDIR)$(INCLUDEDIR)/vdd.h

.PHONY: install uninstall

# Tests
tests/glfw/glfw: build/libvdd.so tests/glfw/main.c
	$(CC) -Iinclude -Isrc/backends/gl/include \
		tests/glfw/main.c src/backends/gl/gl.c \
		-Lbuild -Wl,-rpath,'$$ORIGIN/../../build' \
		-lvdd -lglfw -o $@