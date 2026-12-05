#include "image.h"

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
