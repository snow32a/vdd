CFLAGS += -fPIC -Iinclude -Isrc/backends/gl/include -g -O0 -fno-omit-frame-pointer -fsanitize=address,undefined $(shell pkg-config --cflags freetype2)
LDFLAGS += -shared
LDLIBS += -lGL -lm $(shell pkg-config --libs freetype2)

SRC := $(wildcard src/*.c) \
       $(wildcard src/backends/*/*.c) \
       $(wildcard src/op/*/*.c)

build/libvdd.so: $(SRC)
	@mkdir -p build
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

clean:
	rm -rf build

.PHONY: install uninstall

# Tests
tests/glfw/glfw: build/libvdd.so tests/glfw/main.c
	xxd -i -n dejavusans tests/glfw/DejaVuSans.ttf > tests/glfw/fonts.h
	$(CC) -Iinclude $(shell pkg-config --cflags freetype2) -lm -Isrc/backends/gl/include \
		tests/glfw/main.c src/backends/gl/gl.c \
		-Lbuild \
		-g -O0 -fno-omit-frame-pointer -fsanitize=address,undefined \
		-lvdd -lglfw -g -o $@