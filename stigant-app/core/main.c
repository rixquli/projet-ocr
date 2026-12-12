#include "image.h"
#include "image_io.h"
#include "preprocessing.h"
#include "segment.h"
#include "segment_save.h"

#include <SDL.h>
#include <SDL_image.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int parse_int(const char *text, int *value)
{
    char *end;
    errno = 0;
    long number = strtol(text, &end, 10);
    if (errno || end == text || *end || number < INT_MIN || number > INT_MAX)
        return 0;
    *value = (int)number;
    return 1;
}

static int parse_degrees(const char *text, double *value)
{
    char *end;
    errno = 0;
    *value = strtod(text, &end);
    return !errno && end != text && !*end && isfinite(*value) &&
           fabs(*value) <= 360;
}

static void usage(const char *program)
{
    fprintf(stderr, "Usage: %s INPUT OUTPUT_DIR [options]\n", program);
    fprintf(stderr, "  --threshold 0..255   Use a fixed threshold\n");
    fprintf(stderr, "  --otsu               Use Otsu instead of Sauvola\n");
    fprintf(stderr, "  --median             Median filter against grain\n");
    fprintf(stderr, "  --rotate DEGREES     Rotate clockwise\n");
    fprintf(stderr, "  --auto               Estimate correction angle\n");
    fprintf(stderr, "  --auto-letters       Estimate it from the letters\n");
    fprintf(stderr, "  --grid               Extract a bordered grid\n");
    fprintf(stderr, "  --words              Also extract the word list\n");
    fprintf(stderr, "  --word-list          Detect and extract the list\n");
    fprintf(stderr, "  --components X Y W H Extract components in a region\n");
}

typedef struct
{
    PreprocessOptions preprocess;
    int grid;
    int words;
    int word_list;
    int components;
    Rect area;
} Options;

static int parse(int argc, char **argv, Options *options)
{
    *options = (Options){{BINARIZE_SAUVOLA, 0, 0, 0, 0, 0}, 0, 0, 0, 0,
                         {0, 0, 0, 0}};
    PreprocessOptions *pre = &options->preprocess;
    for (int i = 3; i < argc; i++)
    {
        if (!strcmp(argv[i], "--threshold") && i + 1 < argc)
        {
            pre->method = BINARIZE_FIXED;
            if (!parse_int(argv[++i], &pre->threshold) ||
                pre->threshold < 0 || pre->threshold > 255)
                return 0;
        }
        else if (!strcmp(argv[i], "--otsu"))
            pre->method = BINARIZE_OTSU;
        else if (!strcmp(argv[i], "--median"))
            pre->median = 1;
        else if (!strcmp(argv[i], "--rotate") && i + 1 < argc)
        {
            if (!parse_degrees(argv[++i], &pre->degrees))
                return 0;
        }
        else if (!strcmp(argv[i], "--auto"))
            pre->auto_rotate = 1;
        else if (!strcmp(argv[i], "--auto-letters"))
            pre->auto_letters = 1;
        else if (!strcmp(argv[i], "--grid"))
            options->grid = 1;
        else if (!strcmp(argv[i], "--words"))
            options->grid = options->words = 1;
        else if (!strcmp(argv[i], "--word-list"))
            options->word_list = 1;
        else if (!strcmp(argv[i], "--components") && i + 4 < argc)
        {
            Rect *area = &options->area;
            if (!parse_int(argv[++i], &area->x) ||
                !parse_int(argv[++i], &area->y) ||
                !parse_int(argv[++i], &area->width) ||
                !parse_int(argv[++i], &area->height))
                return 0;
            options->components = 1;
        }
        else
            return 0;
    }
    return !(pre->auto_rotate && pre->auto_letters) &&
           !(options->words && options->word_list);
}

static LetterGrid *find_grid(const Image *image)
{
    LetterGrid *letters = segment_grid(image);
    Rect area;
    if (!letters && segment_grid_box(image, &area))
        letters = segment_grid_letters(image, area);
    if (!letters)
        fprintf(stderr, "Grid not found.\n");
    return letters;
}

static int save_word_list(const Image *image, Rect grid,
                          const char *directory)
{
    WordList *list = segment_words(image, grid);
    if (!list)
        return 0;
    printf("Word list: %d words, letters:", list->count);
    for (int i = 0; i < list->count; i++)
        printf(" %d", list->words[i].length);
    printf("\n");
    int ok = word_list_save(list, directory) &&
             word_list_debug_save(image, list, directory);
    word_list_free(list);
    return ok;
}

static int segment(const Image *image, const Options *options,
                   const char *directory)
{
    int ok = 1;
    if (options->grid || options->word_list)
    {
        LetterGrid *letters = find_grid(image);
        ok = letters != NULL;
        if (ok && options->grid)
        {
            printf("Grid: %d rows, %d columns\n", letters->rows,
                   letters->columns);
            ok = letter_grid_save(letters, directory);
        }
        if (ok && options->words)
        {
            WordList *list = segment_word_list(image, letters->area);
            ok = list != NULL;
            if (ok)
            {
                printf("Word list: %d words\n", list->count);
                ok = word_list_save(list, directory);
            }
            word_list_free(list);
        }
        if (ok && options->word_list)
            ok = save_word_list(image, letters->area, directory);
        letter_grid_free(letters);
    }
    if (ok && options->components)
    {
        ComponentList *components = segment_components(image, options->area);
        ok = components != NULL;
        if (ok)
        {
            printf("Saved %zu components (check them visually).\n",
                   components->count);
            ok = component_list_save(components, directory);
        }
        component_list_free(components);
    }
    return ok;
}

int main(int argc, char **argv)
{
    Options options;
    if (argc < 3 || !parse(argc, argv, &options))
    {
        usage(argv[0]);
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
        double angle = 0;
        Image *image = NULL;
        PreprocessSteps steps = {NULL, NULL, NULL, NULL};
        if (image_save_in(gray, argv[2], "gray.png"))
            image = preprocess(gray, &options.preprocess, &steps, &angle);
        // The steps are saved here: preprocess only computes them
        if (image && (!image_save_in(steps.contrast, argv[2], "contrast.png") ||
                      !image_save_in(steps.binary, argv[2], "binary.png") ||
                      (steps.letters &&
                       !image_save_in(steps.letters, argv[2],
                                      "components.png")) ||
                      (steps.rotated_gray &&
                       !image_save_in(steps.rotated_gray, argv[2],
                                      "rotated_auto.png")) ||
                      !image_save_in(image, argv[2], "rotated.png")))
        {
            image_free(image);
            image = NULL;
        }
        preprocess_steps_free(&steps);
        if (image)
        {
            printf("Rotation: %.1f degrees\n", angle);
            ok = segment(image, &options, argv[2]);
        }
        image_free(image);
    }
    image_free(gray);
    IMG_Quit();
    SDL_Quit();
    return ok ? 0 : 1;
}
