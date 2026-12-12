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
    int auto_letters;
} PreprocessOptions;

Image *image_median(const Image *image);
void image_stretch_contrast(Image *image);
void image_threshold(Image *image, int threshold);
int image_otsu(const Image *image);
int image_sauvola(Image *image, int window, double k);

Image *image_rotate(const Image *image, double degrees);
Image *image_rotate_bilinear(const Image *image, double degrees);
double image_find_rotation(const Image *image, double from, double to,
                           double step);
double image_find_skew(const Image *image);

int image_letter_components(const Image *image, Component **letters,
                            size_t *count, int *height);
int components_find_skew(const Component *letters, size_t count, int height,
                         double *degrees);
Image *image_draw_boxes(const Image *image, const Component *items,
                        size_t count);
// boxes can be NULL -> returns 1, 0 if too few letters, -1 on failure
int image_find_letter_skew(const Image *image, double *degrees,
                           Image **boxes);

// Intermediate images, to look at them (the caller frees them)
typedef struct
{
    Image *contrast; // after contrast stretch
    Image *binary;   // black and white, before rotation
    Image *letters;
    Image *rotated_gray;
} PreprocessSteps;

void preprocess_steps_free(PreprocessSteps *steps);

// Gray image -> black and white image ready for segmentation
// steps can be NULL. When given, it receives copies of the intermediate images.
Image *preprocess(const Image *gray, const PreprocessOptions *options,
                  PreprocessSteps *steps, double *angle);

#endif
