
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <sys/types.h>
#include <math.h>
#include <limits.h>
#include <time.h>

#include "grid-gen.h"

int getCF(const FixedGrid *grid, size_t x, size_t y,
          Direction dir, int a)
{
    int nx = x;
    int ny = y;

    switch (dir)
    {
    case g:
        ny -= a;
        break;
    case d:
        ny += a;
        break;
    case b:
        nx += a;
        break;
    case h:
        nx -= a;
        break;
    case hg:
        nx -= a;
        ny -= a;
        break;
    case hd:
        nx -= a;
        ny += a;
        break;
    case bg:
        nx += a;
        ny -= a;
        break;
    case bd:
        nx += a;
        ny += a;
        break;
    default:
        return -1;
    }

    if (nx < 0 || nx >= grid->height ||
        ny < 0 || ny >= grid->width)
        return -1;

    return grid->grille[nx * grid->width + ny];
}

int setCF(const FixedGrid *grid, size_t x, size_t y,
          Direction dir, int a, char c)
{
    int nx = x;
    int ny = y;

    switch (dir)
    {
    case g:
        ny -= a;
        break;
    case d:
        ny += a;
        break;
    case b:
        nx += a;
        break;
    case h:
        nx -= a;
        break;
    case hg:
        nx -= a;
        ny -= a;
        break;
    case hd:
        nx -= a;
        ny += a;
        break;
    case bg:
        nx += a;
        ny -= a;
        break;
    case bd:
        nx += a;
        ny += a;
        break;
    default:
        return -1;
    }

    if (nx < 0 || nx >= grid->height ||
        ny < 0 || ny >= grid->width)
        return -1;

    grid->grille[nx * grid->width + ny] = c;
    return 1;
}

int can_fit_word(const FixedGrid *grid, size_t x, size_t y, Direction dir, char *word, size_t word_size)
{
    for (size_t i = 0; i < word_size; i++)
    {
        int r = getCF(grid, x, y, dir, i);
        if (r == -1)
            return 0;
        if (r != 0 && (char)r != word[i])
            return 0;
    }
    return 1;
}

int fitWordInThisDir(FixedGrid *grid, char *word, size_t x, size_t y, Direction dir)
{
    size_t len = strlen(word);

    if (can_fit_word(grid, x, y, dir, word, len))
    {
        for (size_t i = 0; i < len; i++)
        {
            setCF(grid, x, y, dir, i, word[i]);
        }
        return 1;
    }
    return 0;
}

int tryFitAllDir(FixedGrid *grid, char *word, size_t x, size_t y, GridDifficulty gridDifficulty, Direction *dir)
{
    int base_dir = rand() % 8;
    for (size_t i = 0; i < 8; i++)
    {
        int current_dir = (base_dir + i) % 8;

        if (gridDifficulty == GridEasy && (current_dir != d && current_dir != b))
            continue;
        if (gridDifficulty == GridNormal && (current_dir != bd && current_dir != hd))
            continue;

        if (fitWordInThisDir(grid, word, x, y, current_dir) == 1)
        {
            *dir = current_dir;
            return 1;
        }
    }
    return 0;
}

char get_rand_letter()
{
    return rand() % 26 + 'A';
}

void freeFixedGrid(FixedGrid *grid)
{
    free(grid->grille);
    grid->grille = NULL;
    grid->height = 0;
    grid->width = 0;
}

void freeGeneratedGrid(GeneratedGrid *generated)
{
    freeFixedGrid(generated->grid);
    free(generated->grid);
    generated->grid = NULL;
    for (int i = 0; i < generated->word_amount; i++)
    {
        free(generated->words[i].word);
    }
    free(generated->words);
    generated->words = NULL;
    generated->word_amount = 0;
}

GeneratedGrid *genGrid(GridSize gridSize, char **words, int word_amount, GridDifficulty gridDifficulty)
{
    srand(time(NULL)); // Initialization, should only be called once.
    /*int r = rand();  // Returns a pseudo-random integer between 0 and RAND_MAX.*/

    FixedGrid *res = calloc(1, sizeof(FixedGrid));
    res->height = gridSize;
    res->width = gridSize;
    res->grille = calloc(gridSize * gridSize, sizeof(char));

    GeneratedGrid *generated = calloc(1, sizeof(GeneratedGrid));
    generated->grid = res;
    generated->words = calloc(word_amount, sizeof(PlacedWord));
    generated->word_amount = word_amount;

    for (size_t i = 0; i < word_amount; i++)
    {
        int x_start = rand();
        int y_start = rand();
        int word_placed = 0;
        for (size_t x = 0; x < gridSize; x++)
        {
            int pos_x = (x + x_start) % gridSize;
            for (size_t y = 0; y < gridSize; y++)
            {
                int pos_y = (y + y_start) % gridSize;

                Direction dir;

                if (tryFitAllDir(res, words[i], pos_x, pos_y, gridDifficulty, &dir) == 1)
                {
                    PlacedWord *placed = &generated->words[i];
                    placed->word = calloc(strlen(words[i]) + 1, sizeof(char));
                    strcpy(placed->word, words[i]);
                    placed->x = pos_x;
                    placed->y = pos_y;
                    placed->direction = dir;
                    word_placed = 1;
                    break;
                }
            }
            if (word_placed)
                break;
        }
        if (word_placed)
            continue;
        freeGeneratedGrid(generated);
        free(generated);
        return NULL;
    }
    for (size_t x = 0; x < gridSize; x++)
    {
        for (size_t y = 0; y < gridSize; y++)
        {
            if(res->grille[x * gridSize + y] == '\0')
            {
                res->grille[x * gridSize + y] = get_rand_letter();
            }
        }
        
    }
    
    return generated;
}
