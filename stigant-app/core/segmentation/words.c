#include "segment.h"
#include "preprocessing.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GRID_MIN_ROWS 5
#define GRID_RLSA 2.0
#define WORD_MIN_LENGTH 2
#define LETTER_MIN_SIZE 12
#define LETTER_SEARCH 0.6
#define LETTER_TOLERANCE 0.3
#define MERGE_OVERLAP 0.5
#define MERGE_GAP 0.4
#define RLSA_FACTOR 0.8
#define SPLIT_RATIO 1.2
#define SPLIT_MIN_WIDTH 2
#define SPLIT_MAX_BLACK 0.15
#define SPLIT_MIN_PART 0.3
#define SPLIT_AGAIN 1.4
#define BULLET_ROUND 0.2
#define BULLET_GAP 1.5
#define BULLET_MIN_ALIGNED 3
#define GRID_MIN_FILL 0.5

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
        free(list->words[i].boxes);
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

static Rect merge_boxes(Rect a, Rect b)
{
    int left = a.x < b.x ? a.x : b.x;
    int top = a.y < b.y ? a.y : b.y;
    int right = a.x + a.width > b.x + b.width ? a.x + a.width
                                              : b.x + b.width;
    int bottom = a.y + a.height > b.y + b.height ? a.y + a.height
                                                 : b.y + b.height;
    return (Rect){left, top, right - left, bottom - top};
}

static int contains_center(Rect area, Rect box)
{
    int x = box.x + box.width / 2, y = middle(box);
    return x >= area.x && x < area.x + area.width && y >= area.y &&
           y < area.y + area.height;
}

static int median_of(int *values, size_t count)
{
    if (!count)
        return 0;
    qsort(values, count, sizeof(*values), compare_ints);
    return values[count / 2];
}

static int by_left(const void *a, const void *b)
{
    int left = ((const Rect *)a)->x, right = ((const Rect *)b)->x;
    return (left > right) - (left < right);
}

static int piece_by_left(const void *a, const void *b)
{
    return by_left(&((const Piece *)a)->box, &((const Piece *)b)->box);
}

static int by_column_then_y(const void *a, const void *b)
{
    const Piece *left = a, *right = b;
    if (left->line != right->line)
        return left->line < right->line ? -1 : 1;
    return (left->box.y > right->box.y) - (left->box.y < right->box.y);
}

static int rlsa_blocks(const Image *image, const Rect *boxes, size_t count,
                       int gap, Component **blocks, size_t *n)
{
    *blocks = NULL;
    *n = 0;
    Image *mask = image_create(image->width, image->height);
    if (!mask)
        return 0;
    for (size_t i = 0; i < count; i++)
        for (int y = boxes[i].y; y < boxes[i].y + boxes[i].height; y++)
            memset(&mask->pixels[(size_t)y * mask->width + boxes[i].x], 0,
                   (size_t)boxes[i].width);
    for (int y = 0; y < mask->height; y++)
    {
        unsigned char *row = &mask->pixels[(size_t)y * mask->width];
        int last = -1;
        for (int x = 0; x < mask->width; x++)
            if (!row[x])
            {
                if (last >= 0 && x - last - 1 <= gap)
                    memset(row + last + 1, 0, (size_t)(x - last - 1));
                last = x;
            }
    }
    Rect whole = {0, 0, mask->width, mask->height};
    int ok = image_components(mask, whole, blocks, n);
    image_free(mask);
    return ok;
}

static int aligned(Rect a, Rect b, int tolerance)
{
    return abs(a.x - b.x) <= tolerance &&
           abs(a.x + a.width - b.x - b.width) <= tolerance;
}

static int near_grid(Rect grid, Rect row, int tolerance, int pitch)
{
    return row.x >= grid.x - tolerance &&
           row.x + row.width <= grid.x + grid.width + tolerance &&
           row.y - grid.y - grid.height <= pitch &&
           grid.y - row.y - row.height <= pitch;
}

// Box of a grid without borders -> returns 1 if found
int segment_grid_box(const Image *image, Rect *grid)
{
    Component *letters, *rows = NULL;
    size_t count, n = 0;
    int height;
    if (!image_letter_components(image, &letters, &count, &height))
        return 0;
    Rect *boxes = malloc((count ? count : 1) * sizeof(*boxes));
    int ok = boxes != NULL;
    for (size_t i = 0; ok && i < count; i++)
        boxes[i] = letters[i].box;
    component_array_free(letters);
    ok = ok && rlsa_blocks(image, boxes, count, (int)(GRID_RLSA * height),
                           &rows, &n);
    free(boxes);

    size_t best = 0, best_count = 0;
    for (size_t i = 0; ok && i < n; i++)
    {
        size_t same = 0;
        for (size_t j = 0; j < n; j++)
            same += aligned(rows[i].box, rows[j].box, height);
        if (same > best_count)
        {
            best_count = same;
            best = i;
        }
    }
    int found = ok && best_count >= GRID_MIN_ROWS;
    if (found)
    {
        *grid = rows[best].box;
        for (size_t j = 0; j < n; j++)
            if (aligned(rows[best].box, rows[j].box, height))
                *grid = merge_boxes(*grid, rows[j].box);
        int pitch = grid->height / (int)best_count;
        for (size_t grown = 1; grown;)
        {
            grown = 0;
            for (size_t j = 0; j < n; j++)
                if (near_grid(*grid, rows[j].box, height, pitch) &&
                    !contains_center(*grid, rows[j].box))
                {
                    *grid = merge_boxes(*grid, rows[j].box);
                    grown = 1;
                }
        }
    }
    component_array_free(rows);
    return found;
}

static size_t merge_fragments(Component *items, size_t count, int height,
                              int keep_letters)
{
    for (size_t i = 0; i < count; i++)
        for (size_t j = i + 1; j < count; j++)
        {
            Rect a = items[i].box, b = items[j].box;
            Rect both = merge_boxes(a, b);
            int overlap = a.width + b.width - both.width;
            int gap = both.height - a.height - b.height;
            int narrow = a.width < b.width ? a.width : b.width;
            int whole = keep_letters &&
                        (abs(a.height - height) <= LETTER_TOLERANCE * height ||
                         abs(b.height - height) <= LETTER_TOLERANCE * height);
            if (overlap >= MERGE_OVERLAP * narrow &&
                gap <= MERGE_GAP * height &&
                both.height <= height * (1 + LETTER_SEARCH) &&
                !(whole && both.height > height * (1 + LETTER_TOLERANCE)))
            {
                items[i].box = both;
                items[i].size += items[j].size;
                items[j] = items[--count];
                j = i;
            }
        }
    return count;
}

static int is_glued(Rect box)
{
    return box.width > SPLIT_RATIO * box.height;
}

static int typical_width(const Rect *boxes, size_t count)
{
    int *widths = malloc((count ? count : 1) * sizeof(*widths));
    if (!widths)
        return -1;
    size_t n = 0;
    for (size_t i = 0; i < count; i++)
        if (!is_glued(boxes[i]))
            widths[n++] = boxes[i].width;
    int typical = median_of(widths, n);
    free(widths);
    return typical;
}

static int column_black(const Image *image, Rect box, int x)
{
    int black = 0;
    for (int y = box.y; y < box.y + box.height; y++)
        black += image->pixels[(size_t)y * image->width + x] == 0;
    return black;
}

static int split_letter(const Image *image, Rect box, int typical,
                        Rect *parts)
{
    int pieces = 1, count = 0;
    if (typical > 0 && is_glued(box))
        pieces = (int)((box.width + typical / 2) / typical);
    if (pieces < 2 && typical > 0 && is_glued(box))
        pieces = 2;
    int start = box.x, end = box.x + box.width;
    int narrow = (int)(SPLIT_MIN_PART * typical);
    if (narrow < SPLIT_MIN_WIDTH)
        narrow = SPLIT_MIN_WIDTH;
    for (int k = 1; k < pieces; k++)
    {
        int expected = box.x + k * box.width / pieces;
        int from = expected - typical / 2, to = expected + typical / 2;
        if (from < start + narrow)
            from = start + narrow;
        if (to > end - narrow)
            to = end - narrow;
        int cut = -1, best = (int)(SPLIT_MAX_BLACK * box.height) + 1;
        for (int x = from; x <= to; x++)
        {
            int black = column_black(image, box, x);
            if (black < best ||
                (black == best && abs(x - expected) < abs(cut - expected)))
            {
                best = black;
                cut = x;
            }
        }
        if (cut < 0)
            continue;
        Rect part = {start, box.y, cut - start, box.height};
        if (part.width > SPLIT_AGAIN * typical)
            count += split_letter(image, part, typical, parts + count);
        else
            parts[count++] = part;
        start = cut;
    }
    Rect last = {start, box.y, end - start, box.height};
    if (start > box.x && last.width > SPLIT_AGAIN * typical)
        return count + split_letter(image, last, typical, parts + count);
    parts[count++] = last;
    return count;
}

static int fill_word(const Image *image, const Rect *boxes, size_t count,
                     Rect area, int typical, ListWord *word)
{
    word->box = area;
    word->length = 0;
    size_t capacity = 0, n = 0;
    for (size_t i = 0; i < count; i++)
        if (contains_center(area, boxes[i]))
            capacity += 1 + (size_t)boxes[i].width / SPLIT_MIN_WIDTH;
    Rect *found = malloc((count ? count : 1) * sizeof(*found));
    word->boxes = malloc((capacity ? capacity : 1) * sizeof(*word->boxes));
    if (!found || !word->boxes)
    {
        free(found);
        return 0;
    }
    for (size_t i = 0; i < count; i++)
        if (contains_center(area, boxes[i]))
            found[n++] = boxes[i];
    qsort(found, n, sizeof(*found), by_left);
    int local = typical_width(found, n);
    // Too few letters in a word: its median can be too narrow
    if (local >= 0 && local < typical)
        local = typical;
    int length = 0;
    for (size_t i = 0; local >= 0 && i < n; i++)
        length += split_letter(image, found[i], local,
                               word->boxes + length);
    free(found);
    word->letters = calloc(length ? (size_t)length : 1,
                           sizeof(*word->letters));
    if (local < 0 || !word->letters)
        return 0;
    word->length = length;
    return 1;
}

static int bullet_like(const ListWord *word)
{
    Rect first = word->boxes[0];
    if (abs(first.width - first.height) > BULLET_ROUND * first.height)
        return 0;
    if (word->length == 1)
        return 1;
    if (word->length < 3)
        return 0;
    int widest = 1;
    for (int i = 1; i + 1 < word->length; i++)
    {
        Rect box = word->boxes[i];
        int gap = word->boxes[i + 1].x - box.x - box.width;
        if (gap > widest)
            widest = gap;
    }
    return word->boxes[1].x - first.x - first.width > BULLET_GAP * widest;
}

static int remove_bullets(WordList *list, int height)
{
    char *bullets = calloc(list->count ? (size_t)list->count : 1, 1);
    if (!bullets)
        return 0;
    for (int i = 0; i < list->count; i++)
    {
        if (!list->words[i].length || !bullet_like(&list->words[i]))
            continue;
        int same = 0;
        for (int j = 0; j < list->count; j++)
            same += list->words[j].length &&
                    bullet_like(&list->words[j]) &&
                    abs(list->words[j].boxes[0].x -
                        list->words[i].boxes[0].x) <= height / 2;
        bullets[i] = same >= BULLET_MIN_ALIGNED;
    }
    for (int i = 0; i < list->count; i++)
        if (bullets[i])
        {
            ListWord *word = &list->words[i];
            memmove(word->boxes, word->boxes + 1,
                    (size_t)(word->length - 1) * sizeof(*word->boxes));
            word->length--;
        }
    free(bullets);
    return 1;
}

static void crop_letters(const Image *image, ListWord *word, int index)
{
    int kept = 0;
    for (int j = 0; j < word->length; j++)
    {
        Rect box = word->boxes[j];
        Image *letter = image_letter(image, box.x, box.y, box.width,
                                     box.height);
        if (!letter)
        {
            fprintf(stderr, "Word %d: empty letter %d skipped.\n", index, j);
            continue;
        }
        word->boxes[kept] = box;
        word->letters[kept++] = letter;
    }
    word->length = kept;
}

static void number_columns(Piece *pieces, size_t count)
{
    int column = -1, right = 0;
    for (size_t i = 0; i < count; i++)
    {
        Rect box = pieces[i].box;
        if (column < 0 || box.x >= right)
        {
            column++;
            right = box.x + box.width;
        }
        else if (box.x + box.width > right)
            right = box.x + box.width;
        pieces[i].line = column;
    }
}

static int build_words(const Image *image, const Rect *boxes, size_t count,
                       int height, WordList *list)
{
    Component *blocks;
    size_t n;
    if (!count)
        return 1;
    if (!rlsa_blocks(image, boxes, count, (int)(RLSA_FACTOR * height),
                     &blocks, &n))
        return 0;
    Piece *words = malloc((n ? n : 1) * sizeof(*words));
    list->words = calloc(n ? n : 1, sizeof(*list->words));
    int ok = words && list->words;
    for (size_t i = 0; ok && i < n; i++)
        words[i] = (Piece){blocks[i].box, 0};
    component_array_free(blocks);
    if (ok)
    {
        qsort(words, n, sizeof(*words), piece_by_left);
        number_columns(words, n);
        qsort(words, n, sizeof(*words), by_column_then_y);
    }
    int typical = ok ? typical_width(boxes, count) : -1;
    ok = ok && typical >= 0;
    for (size_t i = 0; ok && i < n; i++)
        ok = fill_word(image, boxes, count, words[i].box, typical,
                       &list->words[list->count++]);
    free(words);
    ok = ok && remove_bullets(list, height);

    int kept = 0;
    for (int i = 0; ok && i < list->count; i++)
    {
        ListWord word = list->words[i];
        crop_letters(image, &word, kept);
        if (word.length >= WORD_MIN_LENGTH)
            list->words[kept++] = word;
        else
        {
            for (int j = 0; j < word.length; j++)
                image_free(word.letters[j]);
            free(word.letters);
            free(word.boxes);
        }
    }
    if (ok)
        list->count = kept;
    return ok;
}

// Word list outside the grid, in reading order -> returns NULL on failure
WordList *segment_words(const Image *image, Rect grid)
{
    Rect whole = {0, 0, image->width, image->height};
    Component *items;
    size_t count;
    if (!image_components(image, whole, &items, &count))
        return NULL;

    int *heights = malloc((count ? count : 1) * sizeof(*heights));
    Rect *boxes = malloc((count ? count : 1) * sizeof(*boxes));
    WordList *list = calloc(1, sizeof(*list));
    int ok = heights && boxes && list;
    size_t n = 0, kept = 0;
    int height = 0;
    for (size_t i = 0; ok && i < count; i++)
        if (items[i].size >= LETTER_MIN_SIZE &&
            contains_center(grid, items[i].box) &&
            items[i].box.height * 4 <= grid.height)
            heights[n++] = items[i].box.height;
    height = median_of(heights, n);
    for (size_t i = 0; ok && i < count; i++)
        if (!intersects(items[i].box, grid))
            items[kept++] = items[i];
    for (size_t i = 0; ok && !height && i < kept; i++)
        if (items[i].size >= LETTER_MIN_SIZE)
            heights[n++] = items[i].box.height;
    if (!height)
        height = median_of(heights, n);

    if (ok)
        kept = merge_fragments(items, kept, height, 0);
    n = 0;
    for (size_t i = 0; ok && i < kept; i++)
        if (items[i].size >= LETTER_MIN_SIZE &&
            abs(items[i].box.height - height) <= LETTER_SEARCH * height)
            heights[n++] = items[i].box.height;
    height = median_of(heights, n);
    n = 0;
    for (size_t i = 0; ok && i < kept; i++)
        if (items[i].size >= LETTER_MIN_SIZE &&
            abs(items[i].box.height - height) <= LETTER_TOLERANCE * height)
            boxes[n++] = items[i].box;
    free(items);
    free(heights);

    ok = ok && build_words(image, boxes, n, height, list);
    free(boxes);
    if (!ok)
    {
        word_list_free(list);
        return NULL;
    }
    return list;
}

static int find_column(const Rect *spans, int columns, Rect box)
{
    int x = box.x + box.width / 2;
    for (int c = 0; c < columns; c++)
        if (x >= spans[c].x && x < spans[c].x + spans[c].width)
            return c;
    return 0;
}

static LetterGrid *fill_grid(const Image *image, const Rect *cells,
                             int rows, int columns, Rect area)
{
    LetterGrid *grid = calloc(1, sizeof(*grid));
    if (!grid)
        return NULL;
    grid->rows = rows;
    grid->columns = columns;
    grid->area = area;
    grid->letters = calloc((size_t)rows, sizeof(*grid->letters));
    int ok = grid->letters != NULL, empty = 0;
    for (int row = 0; ok && row < rows; row++)
    {
        grid->letters[row] = calloc((size_t)columns,
                                    sizeof(*grid->letters[row]));
        ok = grid->letters[row] != NULL;
        for (int col = 0; ok && col < columns; col++)
        {
            Rect cell = cells[(size_t)row * columns + col];
            Image **letter = &grid->letters[row][col];
            if (cell.width)
                *letter = image_letter(image, cell.x, cell.y, cell.width,
                                       cell.height);
            if (!*letter)
            {
                empty++;
                *letter = image_create(28, 28);
            }
            ok = *letter != NULL;
        }
    }
    if (!ok)
    {
        letter_grid_free(grid);
        return NULL;
    }
    if (empty)
        printf("Grid without lines: %d empty cells\n", empty);
    return grid;
}

static int drop_sparse(Rect *cells, int *rows, int *columns)
{
    int height = *rows, width = *columns, kept = 0;
    int *filled = calloc((size_t)height + (size_t)width, sizeof(*filled));
    if (!filled)
        return 0;
    int *in_row = filled + width;
    for (int r = 0; r < height; r++)
        for (int c = 0; c < width; c++)
            filled[c] += cells[(size_t)r * width + c].width > 0;
    for (int c = 0; c < width; c++)
        kept += filled[c] >= GRID_MIN_FILL * height;
    for (int r = 0; r < height; r++)
        for (int c = 0; c < width; c++)
            in_row[r] += filled[c] >= GRID_MIN_FILL * height &&
                         cells[(size_t)r * width + c].width > 0;
    size_t k = 0;
    *rows = 0;
    for (int r = 0; r < height; r++)
    {
        if (in_row[r] < GRID_MIN_FILL * kept)
            continue;
        (*rows)++;
        for (int c = 0; c < width; c++)
            if (filled[c] >= GRID_MIN_FILL * height)
                cells[k++] = cells[(size_t)r * width + c];
    }
    *columns = kept;
    free(filled);
    return 1;
}

// Letters of a grid without lines, white images for the empty cells
// -> returns NULL on failure
LetterGrid *segment_grid_letters(const Image *image, Rect grid)
{
    Component *items;
    size_t count, kept = 0;
    if (!image_components(image, grid, &items, &count))
        return NULL;
    int *heights = malloc((count ? count : 1) * sizeof(*heights));
    Piece *pieces = malloc((count ? count : 1) * sizeof(*pieces));
    int ok = heights && pieces;
    for (size_t i = 0; ok && i < count; i++)
        if (items[i].size >= LETTER_MIN_SIZE)
        {
            heights[kept] = items[i].box.height;
            items[kept++] = items[i];
        }
    int height = median_of(heights, kept);
    if (ok)
        kept = merge_fragments(items, kept, height, 1);
    size_t n = 0;
    for (size_t i = 0; ok && i < kept; i++)
        if (abs(items[i].box.height - height) <= LETTER_TOLERANCE * height)
            pieces[n++] = (Piece){items[i].box, 0};
    free(items);
    free(heights);

    int rows = 0, columns = 0;
    Rect *spans = NULL, *cells = NULL;
    if (ok && n)
    {
        qsort(pieces, n, sizeof(*pieces), piece_by_left);
        number_columns(pieces, n);
        columns = pieces[n - 1].line + 1;
        spans = malloc((size_t)columns * sizeof(*spans));
        ok = spans != NULL;
    }
    for (size_t i = 0; ok && i < n; i++)
    {
        int c = pieces[i].line;
        Rect box = pieces[i].box;
        spans[c] = i && pieces[i - 1].line == c ? merge_boxes(spans[c], box)
                                                : box;
    }
    if (ok && n)
    {
        qsort(pieces, n, sizeof(*pieces), by_middle);
        number_lines(pieces, n);
        rows = pieces[n - 1].line + 1;
        cells = calloc((size_t)rows * (size_t)columns, sizeof(*cells));
        ok = cells != NULL;
    }
    for (size_t i = 0; ok && i < n; i++)
    {
        Rect *cell = &cells[(size_t)pieces[i].line * columns +
                            find_column(spans, columns, pieces[i].box)];
        *cell = cell->width ? merge_boxes(*cell, pieces[i].box)
                            : pieces[i].box;
    }
    if (ok && n)
        ok = drop_sparse(cells, &rows, &columns);
    LetterGrid *letters = NULL;
    if (ok && rows && columns)
        letters = fill_grid(image, cells, rows, columns, grid);
    else if (ok)
        fprintf(stderr, "No letter in the grid.\n");
    free(pieces);
    free(spans);
    free(cells);
    return letters;
}
