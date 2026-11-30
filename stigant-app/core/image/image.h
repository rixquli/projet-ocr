#ifndef IMAGE_H
#define IMAGE_H

#include <stddef.h>

// 0 is black and 255 is white, pixel (x, y) is at y * width + x
typedef struct
{
    int width;
    int height;
    unsigned char *pixels;
} Image;

typedef struct
{
    int x;
    int y;
    int width;
    int height;
} Rect;

typedef struct
{
    Rect box;
    size_t size;
} Component;

Image *image_create(int width, int height);
void image_free(Image *image);
Image *image_clone(const Image *image);
Image *image_load(const char *path);
int image_save(const Image *image, const char *path);

int image_contains(const Image *image, Rect area);
int image_components(const Image *image, Rect area, Component **components,
                     size_t *count);
int image_remove_small(Image *image, size_t min_size);

#endif
