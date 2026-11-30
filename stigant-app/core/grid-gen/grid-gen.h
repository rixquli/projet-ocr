#ifndef GRID_GEN_H
#define GRID_GEN_H

#include "solver.h"

typedef enum {
    Gridx10 = 10,
    Gridx12 = 12,
    Gridx15 = 15,
} GridSize;

typedef enum {
    GridEasy,
    GridNormal,
    GridHard,
} GridDifficulty;

typedef struct {
    char (*grille);
    int height;
    int width;
} FixedGrid;

#endif
