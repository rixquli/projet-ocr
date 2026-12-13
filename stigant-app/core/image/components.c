#include "image.h"

#include <stdint.h>
#include <stdlib.h>

// Checks that the area is not empty and inside the image
int image_contains(const Image *image, Rect area)
{
    return area.x >= 0 && area.y >= 0 && area.width > 0 && area.height > 0 &&
           area.x <= image->width - area.width &&
           area.y <= image->height - area.height;
}

// Converts an index in the area to an index in the image
static size_t pixel_index(const Image *image, Rect area, size_t index)
{
    size_t x = (size_t)area.x + index % (size_t)area.width;
    size_t y = (size_t)area.y + index / (size_t)area.width;
    return y * (size_t)image->width + x;
}

// Breadth-first search from start, pixels end up in queue -> returns size
static size_t flood(const Image *image, Rect area, size_t start,
                    unsigned char *seen, size_t *queue, Component *component)
{
    size_t head = 0, tail = 0;
    int minx = area.width, maxx = -1, miny = area.height, maxy = -1;
    double sum_x = 0, sum_y = 0;
    queue[tail++] = start;
    seen[start] = 1;
    while (head < tail)
    {
        size_t current = queue[head++];
        int cx = (int)(current % (size_t)area.width);
        int cy = (int)(current / (size_t)area.width);
        sum_x += cx;
        sum_y += cy;
        if (cx < minx)
            minx = cx;
        if (cx > maxx)
            maxx = cx;
        if (cy < miny)
            miny = cy;
        if (cy > maxy)
            maxy = cy;
        for (int dy = -1; dy <= 1; dy++)
            for (int dx = -1; dx <= 1; dx++)
            {
                int x = cx + dx, y = cy + dy;
                if (x < 0 || y < 0 || x >= area.width || y >= area.height)
                    continue;
                size_t next = (size_t)y * area.width + x;
                if (!seen[next] &&
                    image->pixels[pixel_index(image, area, next)] == 0)
                {
                    seen[next] = 1;
                    queue[tail++] = next;
                }
            }
    }
    component->box =
        (Rect){area.x + minx, area.y + miny, maxx - minx + 1, maxy - miny + 1};
    component->size = tail;
    component->cx = area.x + sum_x / (double)tail;
    component->cy = area.y + sum_y / (double)tail;
    return tail;
}

static int buffers(Rect area, unsigned char **seen, size_t **queue)
{
    size_t total = (size_t)area.width * area.height;
    *seen = NULL;
    *queue = NULL;
    if (total > SIZE_MAX / sizeof(**queue))
        return 0;
    *seen = calloc(total, 1);
    *queue = malloc(total * sizeof(**queue));
    return *seen && *queue;
}

// Lists the black components of an area -> returns 1 on success
int image_components(const Image *image, Rect area, Component **components,
                     size_t *count)
{
    *components = NULL;
    *count = 0;
    if (!image_contains(image, area))
        return 0;

    unsigned char *seen;
    size_t *queue;
    int ok = buffers(area, &seen, &queue);
    size_t capacity = 0;
    size_t total = (size_t)area.width * area.height;
    for (size_t start = 0; ok && start < total; start++)
    {
        if (seen[start] || image->pixels[pixel_index(image, area, start)])
            continue;
        Component component;
        flood(image, area, start, seen, queue, &component);
        if (*count == capacity)
        {
            capacity = capacity ? capacity * 2 : 64;
            Component *bigger =
                realloc(*components, capacity * sizeof(*bigger));
            if (!bigger)
            {
                ok = 0;
                break;
            }
            *components = bigger;
        }
        (*components)[(*count)++] = component;
    }
    free(seen);
    free(queue);
    if (!ok)
    {
        free(*components);
        *components = NULL;
        *count = 0;
    }
    return ok;
}

void component_array_free(Component *components)
{
    free(components);
}

// Erases the black components smaller than min_size -> returns 1 on success
int image_remove_small(Image *image, size_t min_size)
{
    Rect area = {0, 0, image->width, image->height};
    unsigned char *seen;
    size_t *queue;
    int ok = buffers(area, &seen, &queue);
    size_t total = (size_t)area.width * area.height;
    for (size_t start = 0; ok && start < total; start++)
    {
        if (seen[start] || image->pixels[start])
            continue;
        Component component;
        size_t size = flood(image, area, start, seen, queue, &component);
        if (size < min_size)
            for (size_t i = 0; i < size; i++)
                image->pixels[queue[i]] = 255;
    }
    free(seen);
    free(queue);
    return ok;
}
