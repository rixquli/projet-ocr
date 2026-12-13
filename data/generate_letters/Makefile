CC = gcc
CFLAGS = -Wall -Wextra -Werror -g $(shell pkg-config --cflags sdl2 SDL2_ttf SDL2_image)
LDLIBS = $(shell pkg-config --libs sdl2 SDL2_ttf SDL2_image) -lm

EXE = generate_letters

all: $(EXE)

$(EXE): generate_letters.c generate_letters.h
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

clean:
	rm -f $(EXE) upper_*.png lower_*.png

.PHONY: all clean
