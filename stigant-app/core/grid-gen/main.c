#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "grid-gen.h"

FixedGrid *genGrid(GridSize gridSize, char **words, int word_amount,
                   GridDifficulty gridDifficulty);
void freeFixedGrid(FixedGrid *grid);

static void print_grid(const FixedGrid *grid)
{
    for (int x = 0; x < grid->height; x++) {
        for (int y = 0; y < grid->width; y++) {
            char c = grid->grille[x * grid->width + y];
            printf("%c ", c ? c : '.');
        }
        printf("\n");
    }
}

static int find_word(const FixedGrid *grid, const char *word)
{
    static const int dx[8] = {0, 0, 1, -1, 1, 1, -1, -1};
    static const int dy[8] = {1, -1, 0, 0, 1, -1, 1, -1};
    int len = (int)strlen(word);

    for (int x = 0; x < grid->height; x++)
        for (int y = 0; y < grid->width; y++)
            for (int k = 0; k < 8; k++) {
                int i = 0;
                for (; i < len; i++) {
                    int nx = x + i * dx[k];
                    int ny = y + i * dy[k];
                    if (nx < 0 || nx >= grid->height || ny < 0 ||
                        ny >= grid->width ||
                        grid->grille[nx * grid->width + ny] != word[i])
                        break;
                }
                if (i == len) {
                    printf("  %-12s OK    (%d, %d) -> (%d, %d)\n", word, y, x,
                           y + (len - 1) * dy[k], x + (len - 1) * dx[k]);
                    return 1;
                }
            }
    printf("  %-12s MISSING\n", word);
    return 0;
}

int main(int argc, char *argv[])
{
    char *default_words[] = {"HELLO", "WORLD", "EPITA", "GRILLE",
                             "MOT",   "OCR",   "PIXEL", "RESEAU"};
    char **words = default_words;
    int word_amount = sizeof(default_words) / sizeof(default_words[0]);
    GridSize size = Gridx10;
    GridDifficulty difficulty = GridHard;
    const char *difficulty_name = "hard";

    if (argc > 1) {
        int n = atoi(argv[1]);
        if (n != Gridx10 && n != Gridx12 && n != Gridx15) {
            fprintf(stderr, "Invalid size : %s (10, 12 ou 15)\n", argv[1]);
            return 1;
        }
        size = (GridSize)n;
    }
    if (argc > 2) {
        difficulty_name = argv[2];
        if (strcmp(argv[2], "easy") == 0)
            difficulty = GridEasy;
        else if (strcmp(argv[2], "normal") == 0)
            difficulty = GridNormal;
        else if (strcmp(argv[2], "hard") == 0)
            difficulty = GridHard;
        else {
            fprintf(stderr, "Invalid difficulty : %s (easy, normal, hard)\n",
                    argv[2]);
            return 1;
        }
    }
    if (argc > 3) {
        words = argv + 3;
        word_amount = argc - 3;
    }

    printf("Grid %dx%d, difficulty %s, %d words\n\n", size, size,
           difficulty_name, word_amount);

    FixedGrid *grid = genGrid(size, words, word_amount, difficulty);
    if (grid == NULL || grid->grille == NULL) {
        fprintf(stderr, "genGrid return NULL\n");
        return 1;
    }

    print_grid(grid);

    printf("\nCheck: :\n");
    int found = 0;
    for (int i = 0; i < word_amount; i++)
        found += find_word(grid, words[i]);

    int empty = 0;
    for (int i = 0; i < grid->height * grid->width; i++)
        if (grid->grille[i] == 0)
            empty++;

    printf("\n%d / %d words placed, %d empty cases\n", found, word_amount,
           empty);

    freeFixedGrid(grid);
    free(grid);
    return found == word_amount ? 0 : 1;
}
