#
# Makefile to build TeamSpeak 3 Client Test Plugin
#

CFLAGS = -c -O2 -Wall -fPIC -D_GNU_SOURCE
INCLUDES = -Iinclude -Isrc


SRC = src/plugin.c src/ini_wrapper.c src/ini.c src/telegram.c src/str_helper.c

OBJS = plugin.o ini_wrapper.o ini.o telegram.o str_helper.o

PLUGINDIR = $(HOME)/.ts3client/plugins

TARBALL = lh2mqtt-plugin.tar.gz

all: clean lh2mqtt install

lh2mqtt: $(OBJS)
	gcc -shared -o lh2mqtt.so $(OBJS) -lpthread -ldl

plugin.o: src/plugin.c src/ini_wrapper.h src/telegram.h src/str_helper.h
	gcc $(INCLUDES) $(CFLAGS) src/plugin.c -o plugin.o

ini_wrapper.o: src/ini_wrapper.c src/ini_wrapper.h src/ini.h
	gcc $(INCLUDES) $(CFLAGS) src/ini_wrapper.c -o ini_wrapper.o

ini.o: src/ini.c src/ini.h
	gcc $(INCLUDES) $(CFLAGS) src/ini.c -o ini.o

telegram.o: src/telegram.c src/telegram.h
	gcc $(INCLUDES) $(CFLAGS) src/telegram.c -o telegram.o

str_helper.o: src/str_helper.c src/str_helper.h
	gcc $(INCLUDES) $(CFLAGS) src/str_helper.c -o str_helper.o

install: lh2mqtt
	@mkdir -p $(PLUGINDIR)
	cp lh2mqtt.so $(PLUGINDIR)/
	@echo "Plugin installiert nach $(PLUGINDIR)/"
	@mkdir -p $(PLUGINDIR)/lh2mqtt
	cp src/icons/lh2mqtt/*.png $(PLUGINDIR)/lh2mqtt/
	@echo "Icons installiert nach $(PLUGINDIR)/lh2mqtt/"

clean:
	rm -f *.o lh2mqtt.so

tarball: lh2mqtt
	@echo "Erstelle Tarball..."
	@mkdir -p dist/lh2mqtt-plugin/lh2mqtt

	cp lh2mqtt.so dist/lh2mqtt-plugin/
	cp src/icons/lh2mqtt/*.png dist/lh2mqtt-plugin/lh2mqtt/
	cp src/icons/lh2mqtt/*.crt dist/lh2mqtt-plugin/lh2mqtt/
	cp README.md dist/lh2mqtt-plugin/

	tar -czvf $(TARBALL) -C dist lh2mqtt-plugin

	@rm -rf dist
	@echo "Tarball $(TARBALL) erfolgreich erstellt."
