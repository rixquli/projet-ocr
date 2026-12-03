#include "segment.h"

#include <stdio.h>
#include <stdlib.h>

typedef struct
{
    Rect box;
    int line;
} Piece;

static int intersects(Rect a, Rect b)
{
    return a.x < b.x + b.width && b.x < a.x + a.width &&
           a.y < b.y + b.height && b.y < a.y + a.height;
}

static int middle(Rect box)
{
    return box.y + box.height / 2;
}

static int compare_ints(const void *a, const void *b)
{
    int left = *(const int *)a, right = *(const int *)b;
    return (left > right) - (left < right);
}

static int by_middle(const void *a, const void *b)
{
    int left = middle(((const Piece *)a)->box);
    int right = middle(((const Piece *)b)->box);
    return (left > right) - (left < right);
}

static int by_line_then_x(const void *a, const void *b)
{
    const Piece *left = a, *right = b;
    if (left->line != right->line)
        return left->line < right->line ? -1 : 1;
    return (left->box.x > right->box.x) - (left->box.x < right->box.x);
}

static int starts_word(const Piece *pieces, size_t i, int gap)
{
    if (i == 0 || pieces[i].line != pieces[i - 1].line)
        return 1;
    const Rect *previous = &pieces[i - 1].box;
    return pieces[i].box.x - (previous->x + previous->width) > gap;
}

void word_list_free(WordList *list)
{
    if (!list)
        return;
    for (int i = 0; i < list->count; i++)
    {
        for (int j = 0; j < list->words[i].length; j++)
            image_free(list->words[i].letters[j]);
        free(list->words[i].letters);
    }
    free(list->words);
    free(list);
}

// Keeps what is outside the grid and has a letter height -> returns count
static size_t letter_pieces(const Component *components, size_t count,
                            Rect grid, Piece *pieces, int *heights,
                            int *letter_height)
{
    size_t outside = 0;
    for (size_t i = 0; i < count; i++)
        if (!intersects(components[i].box, grid))
            heights[outside++] = components[i].box.height;
    if (!outside)
        return 0;
    qsort(heights, outside, sizeof(*heights), compare_ints);
    int median = heights[outside / 2];
    *letter_height = median;

    size_t kept = 0;
    for (size_t i = 0; i < count; i++)
    {
        Rect box = components[i].box;
        if (!intersects(box, grid) && box.height * 2 >= median &&
            box.height <= median * 2 && box.width <= median * 3)
            pieces[kept++] = (Piece){box, 0};
    }
    return kept;
}

// Pieces must be sorted by middle
static void number_lines(Piece *pieces, size_t count)
{
    int line = -1, bottom = 0;
    for (size_t i = 0; i < count; i++)
    {
        Rect box = pieces[i].box;
        if (line < 0 || middle(box) > bottom)
        {
            line++;
            bottom = box.y + box.height - 1;
        }
        else if (box.y + box.height - 1 > bottom)
            bottom = box.y + box.height - 1;
        pieces[i].line = line;
    }
}

static int build_word(const Image *image, const Piece *pieces, int length,
                      ListWord *word)
{
    word->letters = calloc((size_t)length, sizeof(*word->letters));
    if (!word->letters)
        return 0;
    word->length = length;
    int left = pieces[0].box.x, top = pieces[0].box.y;
    int right = left, bottom = top;
    for (int i = 0; i < length; i++)
    {
        Rect box = pieces[i].box;
        if (box.y < top) top = box.y;
        if (box.x + box.width > right) right = box.x + box.width;
        if (box.y + box.height > bottom) bottom = box.y + box.height;
        word->letters[i] = image_letter(image, box.x, box.y,
                                        box.width, box.height);
        if (!word->letters[i])
            return 0;
    }
    word->box = (Rect){left, top, right - left, bottom - top};
    return 1;
}

// Groups the letters outside the grid into lines, then words
// -> returns NULL on failure
WordList *segment_word_list(const Image *image, Rect grid)
{
    Rect whole = {0, 0, image->width, image->height};
    Component *components;
    size_t count;
    if (!image_components(image, whole, &components, &count))
        return NULL;

    WordList *list = calloc(1, sizeof(*list));
    Piece *pieces = malloc((count ? count : 1) * sizeof(*pieces));
    int *heights = malloc((count ? count : 1) * sizeof(*heights));
    int ok = list && pieces && heights;
    int letter_height = 0;
    size_t n = 0;
    if (ok)
        n = letter_pieces(components, count, grid, pieces, heights,
                          &letter_height);
    free(components);
    free(heights);

    if (ok && n)
    {
        qsort(pieces, n, sizeof(*pieces), by_middle);
        number_lines(pieces, n);
        qsort(pieces, n, sizeof(*pieces), by_line_then_x);
        list->words = calloc(n, sizeof(*list->words));
        ok = list->words != NULL;
    }
    for (size_t i = 0; ok && i < n;)
    {
        size_t end = i + 1;
        while (end < n && !starts_word(pieces, end, letter_height))
            end++;
        ListWord *word = &list->words[list->count++];
        ok = build_word(image, pieces + i, (int)(end - i), word);
        i = end;
    }
    free(pieces);
    if (!ok)
    {
        word_list_free(list);
        return NULL;
    }
    return list;
}

// Saves the letters of the list as PNG -> returns 1 on success
int word_list_save(const WordList *list, const char *directory)
{
    for (int i = 0; i < list->count; i++)
        for (int j = 0; j < list->words[i].length; j++)
        {
            char path[1024];
            int length = snprintf(path, sizeof(path),
                                  "%s/word_%03d_%02d.png", directory, i, j);
            if (length < 0 || (size_t)length >= sizeof(path) ||
                !image_save(list->words[i].letters[j], path))
            {
                fprintf(stderr, "Could not save word %d letter %d.\n",
                        i, j);
                return 0;
            }
        }
    return 1;
}
