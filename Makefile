CFLAGS += $(shell pkg-config --cflags libevdev)
LIBS   += $(shell pkg-config --libs   libevdev)

DESTDIR ?= /usr/local

all: trawingpad

trawingpad: trawingpad.c
	$(CC) -o $@ $^ $(CFLAGS) $(LIBS)

install: trawingpad
	install -m 755 trawingpad $(DESTDIR)/bin/trawingpad

uninstall: trawingpad
	rm $(DESTDIR)/bin/trawingpad
