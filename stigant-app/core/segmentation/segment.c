#include "segment.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

// Finds the lines in the image by projecting the pixels onto the x or y axis
static int find_lines(const Image *image, int vertical, int *lines, int max)
{
    int length = vertical ? image->width : image->height;
    int other = vertical ? image->height : image->width;

    int *projection = calloc((size_t)length, sizeof(*projection));
    if (!projection)
        return -1;

    int peak = 0;
    for (int p = 0; p < length; p++)
    {
        for (int q = 0; q < other; q++)
        {
            int x = vertical ? p : q;
            int y = vertical ? q : p;
            if (image->pixels[(size_t)y * image->width + x] == 0)
                projection[p]++;
        }
        if (projection[p] > peak)
            peak = projection[p];
    }

    int limit = peak * 3 / 5;
    if (limit < 20)
        limit = 20;

    int count = 0;
    for (int p = 0; p < length; p++)
    {
        if (projection[p] < limit)
            continue;
        int start = p;
        while (p + 1 < length && projection[p + 1] >= limit)
            p++;
        if (count == max)
        {
            free(projection);
            return -1;
        }
        lines[count++] = (start + p) / 2;
    }
    free(projection);
    return count;
}

// Crops the letter in a rectangle, scales it to fit 20x20 and centers it
// in a 28x28 image -> returns NULL on failure or if the area is empty
Image *image_letter(const Image *image, int x, int y, int width, int height)
{
    if (!image_contains(image, (Rect){x, y, width, height}))
        return NULL;

    int left = x + width, right = x - 1, top = y + height, bottom = y - 1;
    for (int py = y; py < y + height; py++)
        for (int px = x; px < x + width; px++)
            if (image->pixels[(size_t)py * image->width + px] == 0)
            {
                if (px < left) left = px;
                if (px > right) right = px;
                if (py < top) top = py;
                if (py > bottom) bottom = py;
            }
    if (right < left)
        return NULL;

    int w = right - left + 1, h = bottom - top + 1;
    double scale = fmin(20.0 / w, 20.0 / h);
    int nw = (int)fmax(1, round(w * scale));
    int nh = (int)fmax(1, round(h * scale));

    Image *output = image_create(28, 28);
    if (!output)
        return NULL;

    int ox = (28 - nw) / 2, oy = (28 - nh) / 2;
    for (int py = 0; py < nh; py++)
        for (int px = 0; px < nw; px++)
        {
            int sx = left + px * w / nw;
            int sy = top + py * h / nh;
            output->pixels[(size_t)(oy + py) * 28 + ox + px] =
                image->pixels[(size_t)sy * image->width + sx];
        }
    return output;
}

// Saves a letter from the image as PNG -> returns 1 on success
static int write_letter(const Image *image, Rect box, const char *directory,
                        const char *name)
{
    Image *letter = image_letter(image, box.x, box.y, box.width, box.height);
    if (!letter)
        return 0;

    char path[1024];
    int length = snprintf(path, sizeof(path), "%s/%s.png", directory, name);
    int ok = length > 0 && (size_t)length < sizeof(path) &&
             image_save(letter, path);
    image_free(letter);
    return ok;
}

// Frees the memory used by a LetterGrid
void letter_grid_free(LetterGrid *grid)
{
    if (!grid)
        return;
    if (grid->letters)
    {
        for (int row = 0; row < grid->rows; row++)
        {
            if (grid->letters[row])
            {
                for (int col = 0; col < grid->columns; col++)
                    image_free(grid->letters[row][col]);
                free(grid->letters[row]);
            }
        }
        free(grid->letters);
    }
    free(grid);
}

// Segments the image into a grid of letters -> returns NULL on failure
LetterGrid *segment_grid(const Image *image)
{
    int xs[512], ys[512];
    int nx = find_lines(image, 1, xs, 512);
    int ny = find_lines(image, 0, ys, 512);
    if (nx < 6 || ny < 6)
    {
        fprintf(stderr, "Grid lines not found. Try another threshold.\n");
        return NULL;
    }

    LetterGrid *grid = calloc(1, sizeof(*grid));
    if (!grid)
        return NULL;
    grid->rows = ny - 1;
    grid->columns = nx - 1;
    grid->area = (Rect){xs[0], ys[0], xs[nx - 1] - xs[0] + 1,
                        ys[ny - 1] - ys[0] + 1};
    grid->letters = calloc((size_t)grid->rows, sizeof(*grid->letters));
    if (!grid->letters)
    {
        letter_grid_free(grid);
        return NULL;
    }
    for (int row = 0; row < grid->rows; row++)
    {
        grid->letters[row] = calloc((size_t)grid->columns,
                                    sizeof(*grid->letters[row]));
        if (!grid->letters[row])
        {
            letter_grid_free(grid);
            return NULL;
        }
        for (int col = 0; col < grid->columns; col++)
        {
            int margin_x = (xs[col + 1] - xs[col]) / 10;
            int margin_y = (ys[row + 1] - ys[row]) / 10;
            if (margin_x < 2) margin_x = 2;
            if (margin_y < 2) margin_y = 2;
            Rect box = {xs[col] + margin_x, ys[row] + margin_y,
                        xs[col + 1] - xs[col] - 2 * margin_x,
                        ys[row + 1] - ys[row] - 2 * margin_y};
            grid->letters[row][col] = image_letter(image, box.x, box.y,
                                                   box.width, box.height);
            if (!grid->letters[row][col])
            {
                fprintf(stderr, "Could not extract cell (%d, %d).\n",
                        row, col);
                letter_grid_free(grid);
                return NULL;
            }
        }
    }
    return grid;
}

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

// Compares two components for sorting by top-left corner
static int compare_boxes(const void *a, const void *b)
{
    const Rect *left = &((const Component *)a)->box;
    const Rect *right = &((const Component *)b)->box;
    if (left->y != right->y)
        return left->y < right->y ? -1 : 1;
    return left->x < right->x ? -1 : left->x > right->x;
}

// Saves the components of an area as letters -> returns 1 on success
int segment_components(const Image *image, Rect area, const char *directory)
{
    Component *components;
    size_t count;
    if (!image_components(image, area, &components, &count))
        return 0;

    size_t kept = 0;
    for (size_t i = 0; i < count; i++)
    {
        Rect box = components[i].box;
        if (components[i].size >= 5 && box.height >= 5 && box.width >= 2)
            components[kept++] = components[i];
    }
    qsort(components, kept, sizeof(*components), compare_boxes);

    int ok = 1;
    for (size_t i = 0; i < kept; i++)
    {
        Rect box = components[i].box;
        char name[64];
        snprintf(name, sizeof(name), "component_%04zu_x%d_y%d", i,
                 box.x, box.y);
        if (!write_letter(image, box, directory, name))
            ok = 0;
    }
    printf("Saved %zu components (check them visually).\n", kept);
    free(components);
    return ok && kept > 0;
}
