#ifndef SEGMENT_SAVE_H
#define SEGMENT_SAVE_H

#include "segment.h"

// Saves what the segmentation found as PNG files, to look at it
// -> return 1 on success and 0 on failure

// directory/grid_ROW_COL.png
int letter_grid_save(const LetterGrid *grid, const char *directory);

// directory/word_WORD_LETTER.png
int word_list_save(const WordList *list, const char *directory);

// directory/words.png
int word_list_debug_save(const Image *image, const WordList *list,
                         const char *directory);

// directory/component_INDEX_xX_yY.png
int component_list_save(const ComponentList *list, const char *directory);

#endif
