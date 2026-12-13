#ifndef GRID_GEN_H
#define GRID_GEN_H

#include "solver.h"

#define MAX_STEPS 5000
#define MAX_RESTARTS 20

typedef enum
{
    Gridx10 = 10,
    Gridx12 = 12,
    Gridx15 = 15,
} GridSize;

typedef enum
{
    GridEasy,
    GridNormal,
    GridHard,
} GridDifficulty;

typedef struct
{
    char(*grille);
    int height;
    int width;
} FixedGrid;

typedef struct
{
    char *word;
    int x;
    int y;
    Direction direction;
} PlacedWord;

typedef struct
{
    FixedGrid *grid;
    PlacedWord *words;
    int word_amount;
} GeneratedGrid;

GeneratedGrid *genGrid(GridSize gridSize, char **words, int word_amount,
                       GridDifficulty gridDifficulty);
void freeGeneratedGrid(GeneratedGrid *generated);

#endif
