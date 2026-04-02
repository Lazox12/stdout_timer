CC = gcc
CFLAGS = -Wall -Wextra -O2
TARGET = stdout_timer
PREFIX ?= /usr/local
BINDIR = $(PREFIX)/bin

all: $(TARGET)

$(TARGET): stdout_timer.c
	$(CC) $(CFLAGS) -o $(TARGET) stdout_timer.c

install: $(TARGET)
	install -d $(DESTDIR)$(BINDIR)
	install -m 755 $(TARGET) $(DESTDIR)$(BINDIR)

uninstall:
	rm -f $(DESTDIR)$(BINDIR)/$(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all install uninstall clean
