# Install
BIN = nuklear_console_demo_sdl

# Flags
CFLAGS += -std=c99 -pedantic -O0 -g
CFLAGS += `sdl2-config --cflags`

SRC = main.c
DEPS = $(SRC) ../common/nuklear_console_demo.c $(wildcard ../../*.h)

ifeq ($(OS),Windows_NT)
BIN := $(BIN).exe
LIBS = `sdl2-config --libs` -lm
else
	UNAME_S := $(shell uname -s)
	ifeq ($(UNAME_S),Darwin)
		LIBS = `sdl2-config --libs` -lm
	else
		LIBS += -lm -ldl `sdl2-config --libs`
	endif
endif

$(BIN): $(DEPS)
	$(CC) $(SRC) $(CFLAGS) -o $(BIN) $(LIBS)

clean:
	rm -f $(BIN)

test: $(BIN)
	./$(BIN)

.PHONY: test clean
