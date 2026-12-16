# Phosphor Saver for Linux (X11 + OpenGL).
#   Debian/Ubuntu:  sudo apt install build-essential libx11-dev libgl1-mesa-dev
#   Fedora:         sudo dnf install gcc make libX11-devel mesa-libGL-devel
#   make            builds ./phosphor-saver
#   sudo make install   installs it as an XScreenSaver module
CC      ?= cc
CFLAGS  ?= -O2
HACKDIR ?= $(shell for d in /usr/libexec/xscreensaver /usr/lib/xscreensaver /usr/lib64/xscreensaver /usr/lib/x86_64-linux-gnu/xscreensaver; do [ -d $$d ] && echo $$d && break; done)
CONFDIR ?= /usr/share/xscreensaver/config

phosphor-saver: phosphor_x11.c ../core/phosphor.c ../core/phosphor.h ../core/glapi.h ../shaders/shaders.h
	$(CC) -std=gnu99 $(CFLAGS) -Wall phosphor_x11.c ../core/phosphor.c -o $@ -lGL -lX11 -lm

install: phosphor-saver
	@[ -n "$(HACKDIR)" ] || { echo "XScreenSaver module folder not found; pass HACKDIR=/path"; exit 1; }
	install -m 755 phosphor-saver $(HACKDIR)/phosphor-saver
	install -d $(CONFDIR) && install -m 644 phosphor.xml $(CONFDIR)/phosphor-saver.xml
	@echo "Installed. Now add this line to the programs: list in ~/.xscreensaver, then pick it in xscreensaver-settings:"
	@echo '    GL:   phosphor-saver -root   \n\'

clean:
	rm -f phosphor-saver
.PHONY: install clean
