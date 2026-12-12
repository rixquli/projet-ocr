#ifndef GENERATE_LETTERS_H
#define GENERATE_LETTERS_H

#include <stdlib.h>
#include <stdio.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_image.h>

char *build_charset(void);
char *label_name(const char character);
SDL_Surface *render_glyph(const char character, TTF_Font *font);

#endif /* ! GENERATE_LETTERS_H */