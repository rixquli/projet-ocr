#include "segment_save.h"
#include "image_io.h"

#include <SDL.h>
#include <SDL_image.h>
#include <stdio.h>
#include <string.h>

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
                                  "%s/word_%03d_%03d.png", directory, i, j);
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

static void outline(SDL_Surface *surface, Rect box, int margin, Uint32 color)
{
    SDL_Rect sides[4] = {
        {box.x - margin, box.y - margin, box.width + 2 * margin, 1},
        {box.x - margin, box.y + box.height - 1 + margin,
         box.width + 2 * margin, 1},
        {box.x - margin, box.y - margin, 1, box.height + 2 * margin},
        {box.x + box.width - 1 + margin, box.y - margin, 1,
         box.height + 2 * margin}};
    SDL_FillRects(surface, sides, 4, color);
}

// Saves the word and letter boxes in color -> returns 1 on success
int word_list_debug_save(const Image *image, const WordList *list,
                         const char *directory)
{
    static const Uint8 palette[][3] = {
        {0, 160, 0}, {0, 0, 255}, {255, 140, 0}, {160, 0, 160}, {0, 170, 170}};
    char path[1024];
    int length = snprintf(path, sizeof(path), "%s/words.png", directory);
    if (length < 0 || (size_t)length >= sizeof(path))
        return 0;
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(
        0, image->width, image->height, 32, SDL_PIXELFORMAT_RGBA32);
    if (!surface)
        return 0;
    if (SDL_LockSurface(surface) != 0)
    {
        SDL_FreeSurface(surface);
        return 0;
    }
    for (int y = 0; y < image->height; y++)
    {
        Uint8 *row = (Uint8 *)surface->pixels + y * surface->pitch;
        for (int x = 0; x < image->width; x++)
        {
            Uint8 v = image->pixels[(size_t)y * image->width + x];
            Uint32 pixel = SDL_MapRGBA(surface->format, v, v, v, 255);
            memcpy(row + x * 4, &pixel, sizeof(pixel));
        }
    }
    SDL_UnlockSurface(surface);

    Uint32 red = SDL_MapRGBA(surface->format, 255, 0, 0, 255);
    for (int i = 0; i < list->count; i++)
    {
        const Uint8 *color = palette[i % 5];
        outline(surface, list->words[i].box, 3,
                SDL_MapRGBA(surface->format, color[0], color[1], color[2],
                            255));
        for (int j = 0; list->words[i].boxes && j < list->words[i].length;
             j++)
            outline(surface, list->words[i].boxes[j], 0, red);
    }
    int result = IMG_SavePNG(surface, path) == 0;
    SDL_FreeSurface(surface);
    if (!result)
        fprintf(stderr, "Cannot save words.png\n");
    return result;
}
