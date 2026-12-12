#ifndef SEGMENT_H
#define SEGMENT_H

#include <stddef.h>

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
    Rect *boxes;
} ListWord;

typedef struct
{
    int count;
    ListWord *words;
} WordList;

typedef struct
{
    Rect box;      // where the component is in the image
    Image *letter; // 28x28 letter
} ComponentLetter;

typedef struct
{
    size_t count;
    ComponentLetter *items;
} ComponentList;

Image *image_letter(const Image *image, int x, int y, int width, int height);

LetterGrid *segment_grid(const Image *image);
void letter_grid_free(LetterGrid *grid);

ComponentList *segment_components(const Image *image, Rect area);
void component_list_free(ComponentList *list);

WordList *segment_word_list(const Image *image, Rect grid);
void word_list_free(WordList *list);

int segment_grid_box(const Image *image, Rect *grid);
LetterGrid *segment_grid_letters(const Image *image, Rect grid);
WordList *segment_words(const Image *image, Rect grid);

// Saving as PNG is in segment_save.h (needs SDL)

#endif
