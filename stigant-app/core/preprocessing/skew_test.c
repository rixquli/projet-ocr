#include "image.h"
#include "image_io.h"
#include "preprocessing.h"

#include <SDL.h>
#include <SDL_image.h>
#include <math.h>
#include <stdio.h>

#define TEST_FROM -40
#define TEST_TO 40
#define TEST_STEP 5
#define MAX_ERROR 1.0

static Image *turned_binary(const Image *gray, double degrees)
{
    Image *turned = image_rotate_bilinear(gray, degrees);
    if (!turned)
        return NULL;
    PreprocessOptions options = {BINARIZE_SAUVOLA, 0, 0, 0, 0, 0};
    Image *binary = preprocess(turned, &options, NULL, NULL);
    image_free(turned);
    return binary;
}

static double check(const Image *gray, int degrees)
{
    Image *binary = turned_binary(gray, degrees);
    if (!binary)
    {
        printf("%6d   cannot rotate the image\n", degrees);
        return -1;
    }
    double estimate;
    int found = image_find_letter_skew(binary, &estimate, NULL);
    image_free(binary);
    if (found <= 0)
    {
        printf("%6d   %s\n", degrees,
               found ? "estimate failed" : "too few letters");
        return -1;
    }
    double error = fabs(estimate + degrees);
    printf("%6d %9d %10.1f %7.1f\n", degrees, -degrees, estimate, error);
    return error;
}

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        fprintf(stderr, "Usage: %s STRAIGHT_IMAGE\n", argv[0]);
        return 1;
    }
    if (SDL_Init(0) != 0 || !(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG))
    {
        fprintf(stderr, "SDL initialization failed: %s\n", IMG_GetError());
        SDL_Quit();
        return 1;
    }

    int ok = 0;
    Image *gray = image_load(argv[1]);
    if (!gray)
        fprintf(stderr, "Cannot load %s: %s\n", argv[1], IMG_GetError());
    else
    {
        ok = 1;
        double max_error = 0;
        printf("turned  expected  estimated  error\n");
        for (int degrees = TEST_FROM; degrees <= TEST_TO; degrees += TEST_STEP)
        {
            double error = check(gray, degrees);
            if (error < 0)
                ok = 0;
            else if (error > max_error)
                max_error = error;
        }
        printf("Maximum error: %.1f degrees\n", max_error);
        ok = ok && max_error <= MAX_ERROR;
    }
    image_free(gray);
    IMG_Quit();
    SDL_Quit();
    return ok ? 0 : 1;
}
