CC ?= cc
TARGET ?= maldita_mascara
RAYLIB_CFLAGS := $(shell pkg-config --cflags raylib)
RAYLIB_LIBS := $(shell pkg-config --libs raylib)

CPPFLAGS += $(RAYLIB_CFLAGS)
CFLAGS ?= -std=c99 -O2 -Wall -Wextra -Wpedantic
LDLIBS += $(RAYLIB_LIBS) -lm

SOURCES = Maldita_mascara.c cinematica.c expresiones.c
HEADERS = cinematica.h expresiones.h rlights.h

.PHONY: all
all: $(TARGET)

$(TARGET): Makefile $(SOURCES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) $(SOURCES) -o $@ $(LDLIBS)
