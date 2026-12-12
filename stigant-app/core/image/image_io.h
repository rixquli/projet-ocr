#ifndef IMAGE_IO_H
#define IMAGE_IO_H

#include "image.h"

// Files on disk, with SDL: only the command line tool needs them

// Loads an image file as grayscale -> returns NULL on failure
Image *image_load(const char *path);

// Saves the image as PNG -> returns 1 on success and 0 on failure
int image_save(const Image *image, const char *path);

// Saves the image as directory/name -> returns 1 on success and 0 on failure
int image_save_in(const Image *image, const char *directory, const char *name);

#endif
