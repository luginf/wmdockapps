CFLAGS  += -D_DEFAULT_SOURCE $(shell pkg-config --cflags $(PKG_DEPS)) #-DDEBUG
LDFLAGS += -lpulse -lX11 -lXpm -lXext -lm
DESTDIR =
PREFIX = /usr/local

CC = cc
OBJS = wmdsample.o pulse.o
TARGET = wmdsample

XPMS = XPM/chars.xpm \
       XPM/digits.xpm \
       XPM/icons.xpm \
       XPM/muted.xpm \
       XPM/tile.xpm \
       XPM/wmpulsemixer.xpm

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) -o $@ $^ $(LDFLAGS)

pulse.o: pulse.c pulse.h
wmdsample.o: wmdsample.c $(XPMS)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET)

install: $(TARGET)
	install -Dm755 $(TARGET) $(DESTDIR)$(PREFIX)/bin/$(TARGET)

.PHONY: clean distclean install
