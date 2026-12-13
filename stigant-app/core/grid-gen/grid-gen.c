
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <sys/types.h>
#include <math.h>
#include <limits.h>
#include <time.h>

#include "grid-gen.h"

int getCF(const FixedGrid *grid, size_t x, size_t y, Direction dir, int a)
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

    if (nx < 0 || nx >= grid->height || ny < 0 || ny >= grid->width)
        return -1;

    return grid->grille[nx * grid->width + ny];
}

int setCF(const FixedGrid *grid, size_t x, size_t y, Direction dir, int a,
          char c)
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

    if (nx < 0 || nx >= grid->height || ny < 0 || ny >= grid->width)
        return -1;

    grid->grille[nx * grid->width + ny] = c;
    return 1;
}

int can_fit_word(const FixedGrid *grid, size_t x, size_t y, Direction dir,
                 char *word, size_t word_size)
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

int isDirAllowed(GridDifficulty gridDifficulty, Direction dir)
{
    if (gridDifficulty == GridEasy)
        return dir == d || dir == b;
    if (gridDifficulty == GridNormal)
        return dir == d || dir == b || dir == bd || dir == hd;
    return 1;
}

int placeWords(GeneratedGrid *generated, int *order, int index,
               GridDifficulty gridDifficulty, int *steps)
{
    if (index == generated->word_amount)
        return 1;
    if (*steps <= 0)
        return 0;
    (*steps)--;

    FixedGrid *grid = generated->grid;
    PlacedWord *placed = &generated->words[order[index]];
    int len = strlen(placed->word);
    int cells = grid->height * grid->width;
    int start = rand() % cells;
    int base_dir = rand() % 8;
    char saved[Gridx15];

    for (int i = 0; i < cells; i++)
    {
        int x = (start + i) % cells / grid->width;
        int y = (start + i) % cells % grid->width;

        for (int j = 0; j < 8; j++)
        {
            Direction dir = (base_dir + j) % 8;

            if (!isDirAllowed(gridDifficulty, dir) ||
                !can_fit_word(grid, x, y, dir, placed->word, len))
                continue;

            for (int k = 0; k < len; k++)
            {
                saved[k] = getCF(grid, x, y, dir, k);
                setCF(grid, x, y, dir, k, placed->word[k]);
            }
            placed->x = x;
            placed->y = y;
            placed->direction = dir;

            if (placeWords(generated, order, index + 1, gridDifficulty, steps))
                return 1;

            for (int k = 0; k < len; k++)
            {
                setCF(grid, x, y, dir, k, saved[k]);
            }
            if (*steps <= 0)
                return 0;
        }
    }
    return 0;
}

int placeAllWords(GeneratedGrid *generated, GridDifficulty gridDifficulty)
{
    int amount = generated->word_amount;
    int *order = calloc(amount, sizeof(int));

    for (int i = 0; i < amount; i++)
    {
        int j = i;
        while (j > 0 && strlen(generated->words[order[j - 1]].word) <
                            strlen(generated->words[i].word))
        {
            order[j] = order[j - 1];
            j--;
        }
        order[j] = i;
    }

    int res = 0;
    if (amount == 0 || strlen(generated->words[order[0]].word) <=
                           (size_t)generated->grid->width)
    {
        for (int i = 0; i < MAX_RESTARTS && !res; i++)
        {
            int steps = MAX_STEPS;
            res = placeWords(generated, order, 0, gridDifficulty, &steps);
            if (steps > 0)
                break;
        }
    }
    free(order);
    return res;
}

GeneratedGrid *genGrid(GridSize gridSize, char **words, int word_amount,
                       GridDifficulty gridDifficulty)
{
    FixedGrid *res = calloc(1, sizeof(FixedGrid));
    res->height = gridSize;
    res->width = gridSize;
    res->grille = calloc(gridSize * gridSize, sizeof(char));

    GeneratedGrid *generated = calloc(1, sizeof(GeneratedGrid));
    generated->grid = res;
    generated->words = calloc(word_amount, sizeof(PlacedWord));
    generated->word_amount = word_amount;

    for (int i = 0; i < word_amount; i++)
    {
        generated->words[i].word = calloc(strlen(words[i]) + 1, sizeof(char));
        strcpy(generated->words[i].word, words[i]);
    }

    if (!placeAllWords(generated, gridDifficulty))
    {
        freeGeneratedGrid(generated);
        free(generated);
        return NULL;
    }
    for (size_t x = 0; x < gridSize; x++)
    {
        for (size_t y = 0; y < gridSize; y++)
        {
            if (res->grille[x * gridSize + y] == '\0')
            {
                res->grille[x * gridSize + y] = get_rand_letter();
            }
        }
    }

    return generated;
}
