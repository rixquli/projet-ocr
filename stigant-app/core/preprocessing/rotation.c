#include "preprocessing.h"

#include <limits.h>
#include <math.h>
#include <stdlib.h>

#define PI 3.14159265358979323846 // If M_PI unavailable

// Rotates the image by a given angle in degrees -> returns NULL on failure
Image *image_rotate(const Image *image, double degrees)
{
    double angle = degrees * PI / 180.0;
    double c = cos(angle), s = sin(angle);
    double new_width = ceil(fabs(image->width * c) +
                            fabs(image->height * s) - 1e-9);
    double new_height = ceil(fabs(image->height * c) +
                             fabs(image->width * s) - 1e-9);
    if (new_width > INT_MAX || new_height > INT_MAX)
        return NULL;

    Image *output = image_create((int)new_width, (int)new_height);
    if (!output)
        return NULL;

    double old_x = (image->width - 1) / 2.0;
    double old_y = (image->height - 1) / 2.0;
    double new_x = (output->width - 1) / 2.0;
    double new_y = (output->height - 1) / 2.0;
    for (int y = 0; y < output->height; y++)
        for (int x = 0; x < output->width; x++)
        {
            double dx = x - new_x, dy = y - new_y;
            int sx = (int)lround(c * dx + s * dy + old_x);
            int sy = (int)lround(-s * dx + c * dy + old_y);
            if (sx >= 0 && sx < image->width && sy >= 0 &&
                sy < image->height)
                output->pixels[(size_t)y * output->width + x] =
                    image->pixels[(size_t)sy * image->width + sx];
        }
    return output;
}

static double pixel_or_white(const Image *image, int x, int y)
{
    if (x < 0 || y < 0 || x >= image->width || y >= image->height)
        return 255;
    return image->pixels[(size_t)y * image->width + x];
}

// Same as image_rotate, with bilinear interpolation
Image *image_rotate_bilinear(const Image *image, double degrees)
{
    double angle = degrees * PI / 180.0;
    double c = cos(angle), s = sin(angle);
    double new_width = ceil(fabs(image->width * c) +
                            fabs(image->height * s) - 1e-9);
    double new_height = ceil(fabs(image->height * c) +
                             fabs(image->width * s) - 1e-9);
    if (new_width > INT_MAX || new_height > INT_MAX)
        return NULL;

    Image *output = image_create((int)new_width, (int)new_height);
    if (!output)
        return NULL;

    double old_x = (image->width - 1) / 2.0;
    double old_y = (image->height - 1) / 2.0;
    double new_x = (output->width - 1) / 2.0;
    double new_y = (output->height - 1) / 2.0;
    for (int y = 0; y < output->height; y++)
        for (int x = 0; x < output->width; x++)
        {
            double dx = x - new_x, dy = y - new_y;
            double fx = c * dx + s * dy + old_x;
            double fy = -s * dx + c * dy + old_y;
            int x0 = (int)floor(fx), y0 = (int)floor(fy);
            double u = fx - x0, v = fy - y0;
            double top = (1 - u) * pixel_or_white(image, x0, y0) +
                         u * pixel_or_white(image, x0 + 1, y0);
            double bottom = (1 - u) * pixel_or_white(image, x0, y0 + 1) +
                            u * pixel_or_white(image, x0 + 1, y0 + 1);
            output->pixels[(size_t)y * output->width + x] =
                (unsigned char)lround((1 - v) * top + v * bottom);
        }
    return output;
}

// Sharpness of the horizontal projection after rotating by degrees
static double projection_score(const Image *image, double degrees)
{
    double radians = degrees * PI / 180.0;
    double c = cos(radians), s = sin(radians);
    int rows = (int)ceil(hypot(image->width, image->height)) + 3;

    double *counts = calloc((size_t)rows, sizeof(*counts));
    if (!counts)
        return -1;

    double cx = (image->width - 1) / 2.0;
    double cy = (image->height - 1) / 2.0;
    for (int y = 0; y < image->height; y++)
        for (int x = 0; x < image->width; x++)
            if (image->pixels[(size_t)y * image->width + x] == 0)
            {
                // Rounding would give fake peaks at angles like 45
                double position = s * (x - cx) + c * (y - cy) + rows / 2.0;
                int row = (int)floor(position);
                double part = position - row;
                if (row >= 0 && row + 1 < rows)
                {
                    counts[row] += 1 - part;
                    counts[row + 1] += part;
                }
            }

    double score = 0;
    for (int i = 1; i < rows; i++)
    {
        double delta = counts[i] - counts[i - 1];
        score += delta * delta;
    }
    free(counts);
    return score;
}

// Finds the best rotation angle for the image -> returns it in degrees
double image_find_rotation(const Image *image, double from, double to,
                           double step)
{
    double best_score = -1, best_angle = 0;
    int steps = (int)floor((to - from) / step + 1e-9);
    for (int i = 0; i <= steps; i++)
    {
        double angle = from + i * step;
        double score = projection_score(image, angle);
        if (score > best_score)
        {
            best_score = score;
            best_angle = angle;
        }
    }
    return best_angle;
}

// Letters also line up on diagonals, so 45 degrees would win: stay in 30
double image_find_skew(const Image *image)
{
    double coarse = image_find_rotation(image, -30, 30, 1);
    return image_find_rotation(image, coarse - 1, coarse + 1, 0.1);
}
