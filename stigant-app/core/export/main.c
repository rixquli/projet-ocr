#include "export.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define MAX_SIDE 64
#define MAX_WORDS 64

static char grid[MAX_SIDE * MAX_SIDE];
static int rows, columns;

static int read_grid(const char *path)
{
    FILE *file = fopen(path, "r");
    if (!file)
        return 0;
    char line[MAX_SIDE + 3];
    rows = columns = 0;
    while (rows < MAX_SIDE && fgets(line, sizeof(line), file))
    {
        int length = (int)strcspn(line, "\r\n");
        if (length == 0)
            continue;
        if (columns == 0)
            columns = length;
        if (length != columns)
            break;
        for (int i = 0; i < length; i++)
            grid[rows * columns + i] = (char)toupper((unsigned char)line[i]);
        rows++;
    }
    fclose(file);
    return rows > 0;
}

static FoundWord find(const char *word)
{
    static const int moves[8][2] = {{0, 1}, {0, -1}, {1, 0}, {-1, 0},
                                    {1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
    FoundWord result = {word, -1, -1, -1, -1};
    int length = (int)strlen(word);
    for (int r = 0; r < rows; r++)
        for (int c = 0; c < columns; c++)
            for (int m = 0; m < 8; m++)
            {
                int i = 0, rr = r, cc = c;
                while (i < length && rr >= 0 && rr < rows && cc >= 0 &&
                       cc < columns &&
                       grid[rr * columns + cc] ==
                           toupper((unsigned char)word[i]))
                {
                    i++;
                    rr += moves[m][0];
                    cc += moves[m][1];
                }
                if (length > 0 && i == length)
                {
                    result.row0 = r;
                    result.col0 = c;
                    result.row1 = rr - moves[m][0];
                    result.col1 = cc - moves[m][1];
                    return result;
                }
            }
    return result;
}

int main(int argc, char **argv)
{
    if (argc < 3 || argc - 3 > MAX_WORDS)
    {
        fprintf(stderr, "Usage: %s OUTPUT.pdf GRID_FILE WORD...\n", argv[0]);
        return 1;
    }
    if (!read_grid(argv[2]))
    {
        fprintf(stderr, "Cannot read %s\n", argv[2]);
        return 1;
    }
    FoundWord words[MAX_WORDS];
    for (int i = 3; i < argc; i++)
        words[i - 3] = find(argv[i]);
    if (!export_pdf(argv[1], grid, rows, columns, words, argc - 3))
    {
        fprintf(stderr, "Cannot write %s\n", argv[1]);
        return 1;
    }
    return 0;
}
