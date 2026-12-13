#include "preprocessing.h"

#include <math.h>
#include <stdlib.h>

#define PI 3.14159265358979323846

#define LETTER_MIN_SIZE 12
#define LETTER_MIN_HEIGHT 6
#define LETTER_TOLERANCE 0.5
#define LETTER_AREA_RATIO 4.0
#define LETTER_MIN_COUNT 30
#define SKEW_RANGE 45
#define BOX_GRAY 128

static int compare_ints(const void *a, const void *b)
{
    int left = *(const int *)a, right = *(const int *)b;
    return (left > right) - (left < right);
}

static int compare_sizes(const void *a, const void *b)
{
    size_t left = *(const size_t *)a, right = *(const size_t *)b;
    return (left > right) - (left < right);
}

static int medians(const Component *items, size_t count, int *height,
                   size_t *area)
{
    int *heights = malloc(count * sizeof(*heights));
    size_t *areas = malloc(count * sizeof(*areas));
    if (!heights || !areas)
    {
        free(heights);
        free(areas);
        return 0;
    }
    for (size_t i = 0; i < count; i++)
    {
        heights[i] = items[i].box.height;
        areas[i] = items[i].size;
    }
    qsort(heights, count, sizeof(*heights), compare_ints);
    qsort(areas, count, sizeof(*areas), compare_sizes);
    *height = heights[count / 2];
    *area = areas[count / 2];
    free(heights);
    free(areas);
    return 1;
}

// Keeps the components with the size of a letter -> returns 1 on success
int image_letter_components(const Image *image, Component **letters,
                            size_t *count, int *height)
{
    Rect whole = {0, 0, image->width, image->height};
    *height = 0;
    if (!image_components(image, whole, letters, count))
        return 0;

    size_t kept = 0;
    for (size_t i = 0; i < *count; i++)
    {
        Component item = (*letters)[i];
        if (item.size >= LETTER_MIN_SIZE &&
            item.box.height >= LETTER_MIN_HEIGHT)
            (*letters)[kept++] = item;
    }
    *count = kept;
    if (!kept)
        return 1;

    size_t area;
    if (!medians(*letters, kept, height, &area))
    {
        component_array_free(*letters);
        *letters = NULL;
        *count = 0;
        return 0;
    }

    double low = *height * (1 - LETTER_TOLERANCE);
    double high = *height * (1 + LETTER_TOLERANCE);
    kept = 0;
    for (size_t i = 0; i < *count; i++)
    {
        Component item = (*letters)[i];
        if (item.box.height >= low && item.box.height <= high &&
            item.size * LETTER_AREA_RATIO >= area &&
            item.size <= area * LETTER_AREA_RATIO)
            (*letters)[kept++] = item;
    }
    *count = kept;
    return 1;
}

typedef struct
{
    double x, y;
    double width;
    int bins;
    double *counts;
} Histogram;

static double center_score(const Component *letters, size_t count,
                           Histogram *histogram, double degrees)
{
    double radians = degrees * PI / 180.0;
    double c = cos(radians), s = sin(radians);
    for (int i = 0; i < histogram->bins; i++)
        histogram->counts[i] = 0;

    for (size_t i = 0; i < count; i++)
    {
        double dx = letters[i].cx - histogram->x;
        double dy = letters[i].cy - histogram->y;
        double position =
            (s * dx + c * dy) / histogram->width + histogram->bins / 2.0;
        int row = (int)floor(position);
        double part = position - row;
        if (row >= 0 && row + 1 < histogram->bins)
        {
            histogram->counts[row] += 1 - part;
            histogram->counts[row + 1] += part;
        }
    }

    double score = 0;
    for (int i = 0; i < histogram->bins; i++)
        score += histogram->counts[i] * histogram->counts[i];
    return score;
}

static double best_angle(const Component *letters, size_t count,
                         Histogram *histogram, double from, double step,
                         int steps)
{
    double best_score = -1, best = from;
    for (int i = 0; i <= steps; i++)
    {
        double angle = from + i * step;
        double score = center_score(letters, count, histogram, angle);
        if (score > best_score)
        {
            best_score = score;
            best = angle;
        }
    }
    return best;
}

// Angle for image_rotate, 90 and 180 degree turns are out of scope
// -> returns 1 on success
int components_find_skew(const Component *letters, size_t count, int height,
                         double *degrees)
{
    *degrees = 0;
    if (!count || height <= 0)
        return 0;

    Histogram histogram = {0, 0, height / 4.0, 0, NULL};
    if (histogram.width < 1)
        histogram.width = 1;
    for (size_t i = 0; i < count; i++)
    {
        histogram.x += letters[i].cx / (double)count;
        histogram.y += letters[i].cy / (double)count;
    }
    double radius = 0;
    for (size_t i = 0; i < count; i++)
        radius = fmax(radius, hypot(letters[i].cx - histogram.x,
                                    letters[i].cy - histogram.y));
    histogram.bins = (int)ceil(2 * radius / histogram.width) + 3;
    histogram.counts =
        malloc((size_t)histogram.bins * sizeof(*histogram.counts));
    if (!histogram.counts)
        return 0;

    double coarse =
        best_angle(letters, count, &histogram, -SKEW_RANGE, 1, 2 * SKEW_RANGE);
    *degrees = best_angle(letters, count, &histogram, coarse - 1, 0.1, 20);
    free(histogram.counts);
    return 1;
}

// Copy of the image with the boxes in gray -> returns NULL on failure
Image *image_draw_boxes(const Image *image, const Component *items,
                        size_t count)
{
    Image *output = image_clone(image);
    if (!output)
        return NULL;

    for (size_t i = 0; i < count; i++)
    {
        Rect box = items[i].box;
        if (!image_contains(output, box))
            continue;
        int right = box.x + box.width - 1, bottom = box.y + box.height - 1;
        for (int x = box.x; x <= right; x++)
        {
            output->pixels[(size_t)box.y * output->width + x] = BOX_GRAY;
            output->pixels[(size_t)bottom * output->width + x] = BOX_GRAY;
        }
        for (int y = box.y; y <= bottom; y++)
        {
            output->pixels[(size_t)y * output->width + box.x] = BOX_GRAY;
            output->pixels[(size_t)y * output->width + right] = BOX_GRAY;
        }
    }
    return output;
}

int image_find_letter_skew(const Image *image, double *degrees, Image **boxes)
{
    Component *letters;
    size_t count;
    int height;
    *degrees = 0;
    if (boxes)
        *boxes = NULL;
    if (!image_letter_components(image, &letters, &count, &height))
        return -1;

    int result = count >= LETTER_MIN_COUNT;
    if (boxes && !(*boxes = image_draw_boxes(image, letters, count)))
        result = -1;
    if (result == 1 && !components_find_skew(letters, count, height, degrees))
        result = -1;
    component_array_free(letters);
    return result;
}
