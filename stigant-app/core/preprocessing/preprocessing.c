#include "preprocessing.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define SAUVOLA_K 0.2
#define SAUVOLA_R 128.0
#define SPECK_RATIO 4

// 3x3 median filter against grain -> returns NULL on failure
Image *image_median(const Image *image)
{
    Image *output = image_create(image->width, image->height);
    if (!output)
        return NULL;

    for (int y = 0; y < image->height; y++)
        for (int x = 0; x < image->width; x++)
        {
            unsigned char values[9];
            int n = 0;
            for (int dy = -1; dy <= 1; dy++)
                for (int dx = -1; dx <= 1; dx++)
                {
                    int sx = x + dx, sy = y + dy;
                    if (sx < 0)
                        sx = 0;
                    if (sy < 0)
                        sy = 0;
                    if (sx >= image->width)
                        sx = image->width - 1;
                    if (sy >= image->height)
                        sy = image->height - 1;
                    unsigned char v =
                        image->pixels[(size_t)sy * image->width + sx];
                    int i = n++;
                    for (; i > 0 && values[i - 1] > v; i--)
                        values[i] = values[i - 1];
                    values[i] = v;
                }
            output->pixels[(size_t)y * image->width + x] = values[4];
        }
    return output;
}

// Spreads the gray levels over 0..255, ignoring the extreme 0.5%
void image_stretch_contrast(Image *image)
{
    size_t hist[256] = {0};
    size_t total = (size_t)image->width * image->height;
    for (size_t i = 0; i < total; i++)
        hist[image->pixels[i]]++;

    size_t cut = total / 200, seen = 0;
    int low = 0, high = 255;
    while (low < 255 && (seen += hist[low]) <= cut)
        low++;
    seen = 0;
    while (high > 0 && (seen += hist[high]) <= cut)
        high--;
    // Only paper grain, stretching it would create noise
    if (high - low < 32)
        return;

    for (size_t i = 0; i < total; i++)
    {
        int v = (image->pixels[i] - low) * 255 / (high - low);
        image->pixels[i] = v < 0 ? 0 : v > 255 ? 255 : v;
    }
}

// Applies a threshold to the image -> (pixels <= threshold become black)
void image_threshold(Image *image, int threshold)
{
    size_t total = (size_t)image->width * image->height;
    for (size_t i = 0; i < total; i++)
        image->pixels[i] = image->pixels[i] <= threshold ? 0 : 255;
}

// Finds the threshold with Otsu's method
int image_otsu(const Image *image)
{
    size_t hist[256] = {0};
    size_t total = (size_t)image->width * image->height;
    double sum = 0;

    for (size_t i = 0; i < total; i++)
        hist[image->pixels[i]]++;
    for (int i = 0; i < 256; i++)
        sum += (double)i * hist[i];

    size_t left_count = 0;
    double left_sum = 0;
    double best = -1;
    int threshold = 127;

    for (int i = 0; i < 255; i++)
    {
        left_count += hist[i];
        left_sum += (double)i * hist[i];
        if (!left_count || left_count == total)
            continue;
        double left_mean = left_sum / left_count;
        double right_mean = (sum - left_sum) / (total - left_count);
        double difference = left_mean - right_mean;
        double score =
            (double)left_count * (total - left_count) * difference * difference;
        if (score > best)
        {
            best = score;
            threshold = i;
        }
    }
    return threshold;
}

static double at(const double *table, int width, int x, int y)
{
    return table[(size_t)y * (width + 1) + x];
}

// Local threshold t = m * (1 + k * (s / R - 1)) on the window around each
// pixel, with integral images -> returns 1 on success and 0 on failure
int image_sauvola(Image *image, int window, double k)
{
    int w = image->width, h = image->height;
    size_t cells = ((size_t)w + 1) * ((size_t)h + 1);
    if (cells > SIZE_MAX / sizeof(double))
        return 0;
    double *sums = calloc(cells, sizeof(*sums));
    double *squares = calloc(cells, sizeof(*squares));
    if (!sums || !squares)
    {
        free(sums);
        free(squares);
        return 0;
    }

    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
        {
            double v = image->pixels[(size_t)y * w + x];
            size_t i = (size_t)(y + 1) * (w + 1) + x + 1;
            sums[i] = v + sums[i - 1] + sums[i - w - 1] - sums[i - w - 2];
            squares[i] = v * v + squares[i - 1] + squares[i - w - 1] -
                         squares[i - w - 2];
        }

    int half = window / 2;
    for (int y = 0; y < h; y++)
    {
        int y0 = y - half < 0 ? 0 : y - half;
        int y1 = y + half + 1 > h ? h : y + half + 1;
        for (int x = 0; x < w; x++)
        {
            int x0 = x - half < 0 ? 0 : x - half;
            int x1 = x + half + 1 > w ? w : x + half + 1;
            double n = (double)(x1 - x0) * (y1 - y0);
            double sum = at(sums, w, x1, y1) - at(sums, w, x0, y1) -
                         at(sums, w, x1, y0) + at(sums, w, x0, y0);
            double square = at(squares, w, x1, y1) - at(squares, w, x0, y1) -
                            at(squares, w, x1, y0) + at(squares, w, x0, y0);
            double mean = sum / n;
            double variance = square / n - mean * mean;
            double deviation = variance > 0 ? sqrt(variance) : 0;
            double t = mean * (1 + k * (deviation / SAUVOLA_R - 1));
            unsigned char *pixel = &image->pixels[(size_t)y * w + x];
            *pixel = *pixel <= t ? 0 : 255;
        }
    }
    free(sums);
    free(squares);
    return 1;
}

// Keeps a copy of the step
static int keep_step(const Image *image, PreprocessSteps *steps, Image **slot)
{
    if (!steps)
        return 1;
    *slot = image_clone(image);
    return *slot != NULL;
}

void preprocess_steps_free(PreprocessSteps *steps)
{
    if (!steps)
        return;
    image_free(steps->contrast);
    image_free(steps->binary);
    image_free(steps->letters);
    image_free(steps->rotated_gray);
    steps->contrast = steps->binary = NULL;
    steps->letters = steps->rotated_gray = NULL;
}

static int binarize(Image *image, const PreprocessOptions *options)
{
    int side = image->width < image->height ? image->width : image->height;
    int window = side / 20 < 15 ? 15 : side / 20;
    switch (options->method)
    {
    case BINARIZE_OTSU:
        image_threshold(image, image_otsu(image));
        return 1;
    case BINARIZE_FIXED:
        image_threshold(image, options->threshold);
        return 1;
    default:
        return image_sauvola(image, window, SAUVOLA_K);
    }
}

// Binarizes, then erases what is too small to be a letter
static int clean_binary(Image *image, const PreprocessOptions *options)
{
    Component *letters;
    size_t count, total = 0;
    int height;
    if (!binarize(image, options) ||
        !image_letter_components(image, &letters, &count, &height))
        return 0;
    for (size_t i = 0; i < count; i++)
        total += letters[i].size;
    component_array_free(letters);

    size_t speck = (size_t)image->width * image->height / 20000;
    // In a big image with small letters, this would erase the thin I
    if (count && total / count / SPECK_RATIO < speck)
        speck = total / count / SPECK_RATIO;
    return image_remove_small(image, speck < 4 ? 4 : speck);
}

// Finds the angle in black and white, but rotates the gray image and then
// binarizes it again: rotating black and white pixels breaks thin letters
static Image *straighten(Image *gray, const PreprocessOptions *options,
                         PreprocessSteps *steps, double *angle)
{
    Image *binary = image_clone(gray);
    int found = -1;
    double skew = 0;
    if (binary && keep_step(gray, steps, steps ? &steps->contrast : NULL) &&
        clean_binary(binary, options) &&
        keep_step(binary, steps, steps ? &steps->binary : NULL))
    {
        found = 1;
        if (options->auto_letters)
            found = image_find_letter_skew(binary, &skew,
                                           steps ? &steps->letters : NULL);
        else if (options->auto_rotate)
            skew = image_find_skew(binary);
    }
    if (found == 0)
        fprintf(stderr, "Too few letters: no automatic rotation.\n");

    double degrees = options->degrees + skew;
    if (angle)
        *angle = degrees;
    if (found >= 0 && degrees == 0)
    {
        image_free(gray);
        return binary;
    }
    image_free(binary);
    Image *rotated = found < 0 ? NULL : image_rotate_bilinear(gray, degrees);
    image_free(gray);
    if (!rotated ||
        !keep_step(rotated, steps, steps ? &steps->rotated_gray : NULL) ||
        !clean_binary(rotated, options))
    {
        image_free(rotated);
        preprocess_steps_free(steps);
        return NULL;
    }
    return rotated;
}

Image *preprocess(const Image *gray, const PreprocessOptions *options,
                  PreprocessSteps *steps, double *angle)
{
    if (steps)
    {
        steps->contrast = steps->binary = NULL;
        steps->letters = steps->rotated_gray = NULL;
    }

    Image *image = options->median ? image_median(gray) : image_clone(gray);
    if (!image)
        return NULL;
    image_stretch_contrast(image);
    return straighten(image, options, steps, angle);
}
