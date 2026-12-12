#include "segment_save.h"
#include "image_io.h"

#include <stdio.h>

// Saves the letters of the grid as PNG -> returns 1 on success
int letter_grid_save(const LetterGrid *grid, const char *directory)
{
    for (int row = 0; row < grid->rows; row++)
        for (int col = 0; col < grid->columns; col++)
        {
            char path[1024];
            int length = snprintf(path, sizeof(path),
                                  "%s/grid_%03d_%03d.png",
                                  directory, row, col);
            if (length < 0 || (size_t)length >= sizeof(path) ||
                !image_save(grid->letters[row][col], path))
            {
                fprintf(stderr, "Could not save cell (%d, %d).\n", row, col);
                return 0;
            }
        }
    return 1;
}

// Saves the letters of the list as PNG -> returns 1 on success
int word_list_save(const WordList *list, const char *directory)
{
    for (int i = 0; i < list->count; i++)
        for (int j = 0; j < list->words[i].length; j++)
        {
            char path[1024];
            int length = snprintf(path, sizeof(path),
                                  "%s/word_%03d_%02d.png", directory, i, j);
            if (length < 0 || (size_t)length >= sizeof(path) ||
                !image_save(list->words[i].letters[j], path))
            {
                fprintf(stderr, "Could not save word %d letter %d.\n",
                        i, j);
                return 0;
            }
        }
    return 1;
}

// Saves the components as PNG -> returns 1 on success
int component_list_save(const ComponentList *list, const char *directory)
{
    int ok = 1;
    for (size_t i = 0; i < list->count; i++)
    {
        Rect box = list->items[i].box;
        char path[1024];
        int length = snprintf(path, sizeof(path),
                              "%s/component_%04zu_x%d_y%d.png",
                              directory, i, box.x, box.y);
        if (length < 0 || (size_t)length >= sizeof(path) ||
            !image_save(list->items[i].letter, path))
            ok = 0;
    }
    return ok;
}
