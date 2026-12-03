#ifndef SEGMENT_H
#define SEGMENT_H

#include "image.h"

typedef struct
{
    int rows;
    int columns;
    Rect area;
    Image ***letters;
} LetterGrid;

typedef struct
{
    int length;
    Rect box;
    Image **letters;
} ListWord;

typedef struct
{
    int count;
    ListWord *words;
} WordList;

Image *image_letter(const Image *image, int x, int y, int width, int height);

LetterGrid *segment_grid(const Image *image);
int letter_grid_save(const LetterGrid *grid, const char *directory);
void letter_grid_free(LetterGrid *grid);
int segment_components(const Image *image, Rect area, const char *directory);

WordList *segment_word_list(const Image *image, Rect grid);
int word_list_save(const WordList *list, const char *directory);
void word_list_free(WordList *list);

#endif
