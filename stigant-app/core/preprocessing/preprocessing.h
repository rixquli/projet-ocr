#ifndef PREPROCESSING_H
#define PREPROCESSING_H

#include "image.h"

typedef enum
{
    BINARIZE_SAUVOLA,
    BINARIZE_OTSU,
    BINARIZE_FIXED
} BinarizeMethod;

typedef struct
{
    BinarizeMethod method;
    int threshold; // only for BINARIZE_FIXED
    int median;
    double degrees; // clockwise
    int auto_rotate;
} PreprocessOptions;

Image *image_median(const Image *image);
void image_stretch_contrast(Image *image);
void image_threshold(Image *image, int threshold);
int image_otsu(const Image *image);
int image_sauvola(Image *image, int window, double k);

Image *image_rotate(const Image *image, double degrees);
double image_find_rotation(const Image *image, double from, double to,
                           double step);
double image_find_skew(const Image *image);

// Gray image -> black and white image ready for segmentation
Image *preprocess(const Image *gray, const PreprocessOptions *options,
                  const char *debug_dir, double *angle);

#endif
