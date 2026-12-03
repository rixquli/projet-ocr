#include "image.h"

#include <SDL.h>
#include <SDL_image.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// Creates a white image -> returns NULL on failure
Image *image_create(int width, int height)
{
    if (width <= 0 || height <= 0 ||
        (size_t)width > SIZE_MAX / (size_t)height)
        return NULL;

    Image *image = malloc(sizeof(*image));
    if (!image)
        return NULL;

    image->pixels = malloc((size_t)width * (size_t)height);
    if (!image->pixels)
    {
        free(image);
        return NULL;
    }

    image->width = width;
    image->height = height;
    memset(image->pixels, 255, (size_t)width * (size_t)height);
    return image;
}

// Frees the image and its pixels
void image_free(Image *image)
{
    if (image)
    {
        free(image->pixels);
        free(image);
    }
}

// Creates a copy of the image -> returns NULL on failure
Image *image_clone(const Image *image)
{
    Image *copy = image_create(image->width, image->height);
    if (!copy)
        return NULL;
    memcpy(copy->pixels, image->pixels,
           (size_t)image->width * (size_t)image->height);
    return copy;
}

// Loads an image file as grayscale -> returns NULL on failure
Image *image_load(const char *path)
{
    SDL_Surface *loaded = IMG_Load(path);
    if (!loaded)
        return NULL;

    SDL_Surface *surface = SDL_ConvertSurfaceFormat(loaded,
                                                    SDL_PIXELFORMAT_RGBA32,
                                                    0);
    SDL_FreeSurface(loaded);
    if (!surface)
        return NULL;

    Image *image = image_create(surface->w, surface->h);
    if (!image || SDL_LockSurface(surface) != 0)
    {
        image_free(image);
        SDL_FreeSurface(surface);
        return NULL;
    }
    for (int y = 0; y < image->height; y++)
    {
        Uint8 *row = (Uint8 *)surface->pixels + y * surface->pitch;
        for (int x = 0; x < image->width; x++)
        {
            Uint8 r, g, b;
            Uint32 pixel;
            memcpy(&pixel, row + x * 4, sizeof(pixel));
            SDL_GetRGB(pixel, surface->format, &r, &g, &b);
            // Eyes are more sensitive to green than red or blue
            int gray = (300 * r + 585 * g + 115 * b) / 1000;
            image->pixels[(size_t)y * image->width + x] = (unsigned char)gray;
        }
    }
    SDL_UnlockSurface(surface);
    SDL_FreeSurface(surface);
    return image;
}

// Saves the image as PNG -> returns 1 on success and 0 on failure
int image_save(const Image *image, const char *path)
{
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
    int result = IMG_SavePNG(surface, path) == 0;
    SDL_FreeSurface(surface);
    return result;
}
