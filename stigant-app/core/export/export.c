#include "export.h"

#include <math.h>
#include <stdio.h>

#define PAGE_WIDTH 595 // A4
#define PAGE_HEIGHT 842
#define MARGIN 50
#define CAP_HEIGHT 0.718
#define BEZIER_ARC 0.5523

// Helvetica-Bold widths of A..Z
static const int widths[26] = {
    722, 722, 722, 722, 667, 611, 778, 722, 278, 556, 722, 611, 833,
    722, 778, 667, 778, 722, 667, 611, 722, 667, 944, 667, 667, 611};

static const double colors[][3] = {
    {0.90, 0.30, 0.24}, {0.16, 0.50, 0.73}, {0.15, 0.68, 0.38},
    {0.56, 0.27, 0.68}, {0.95, 0.61, 0.07}, {0.09, 0.63, 0.52}};
#define COLOR_COUNT (int)(sizeof(colors) / sizeof(colors[0]))

// Not printf("%f"): a French locale would write a comma
static void number(FILE *file, double value)
{
    long hundredths = lround(value * 100);
    if (hundredths < 0)
    {
        fputc('-', file);
        hundredths = -hundredths;
    }
    fprintf(file, "%ld.%02ld ", hundredths / 100, hundredths % 100);
}

static void point(FILE *file, double x, double y)
{
    number(file, x);
    number(file, y);
}

static void quarter(FILE *file, double cx, double cy, double r,
                    const double a[2], const double b[2])
{
    double k = BEZIER_ARC * r;
    point(file, cx + r * a[0] + k * b[0], cy + r * a[1] + k * b[1]);
    point(file, cx + r * b[0] + k * a[0], cy + r * b[1] + k * a[1]);
    point(file, cx + r * b[0], cy + r * b[1]);
    fputs("c\n", file);
}

// Draws the circle around a word
static void capsule(FILE *file, double x0, double y0, double x1, double y1,
                    double r)
{
    double length = hypot(x1 - x0, y1 - y0);
    double u[2] = {1, 0};
    if (length > 0)
    {
        u[0] = (x1 - x0) / length;
        u[1] = (y1 - y0) / length;
    }
    double n[2] = {-u[1], u[0]};
    double minus_u[2] = {-u[0], -u[1]};
    double minus_n[2] = {-n[0], -n[1]};

    point(file, x0 + r * n[0], y0 + r * n[1]);
    fputs("m\n", file);
    point(file, x1 + r * n[0], y1 + r * n[1]);
    fputs("l\n", file);
    quarter(file, x1, y1, r, n, u);
    quarter(file, x1, y1, r, u, minus_n);
    point(file, x0 - r * n[0], y0 - r * n[1]);
    fputs("l\n", file);
    quarter(file, x0, y0, r, minus_n, minus_u);
    quarter(file, x0, y0, r, minus_u, n);
    fputs("s\n", file);
}

static void text(FILE *file, double x, double y, double size,
                 const char *string)
{
    fputs("BT /F1 ", file);
    number(file, size);
    fputs("Tf ", file);
    point(file, x, y);
    fputs("Td (", file);
    for (; *string; string++)
    {
        char c = *string;
        fputc(c < ' ' || c > '~' || c == '(' || c == ')' || c == '\\'
                  ? '?' : c, file);
    }
    fputs(") Tj ET\n", file);
}

static void set_color(FILE *file, const double color[3], const char *op)
{
    point(file, color[0], color[1]);
    number(file, color[2]);
    fprintf(file, "%s\n", op);
}

static void draw(FILE *file, const char *letters, int rows, int columns,
                 const FoundWord *words, int count)
{
    double cell = (PAGE_WIDTH - 2.0 * MARGIN) / columns;
    if (cell > 520.0 / rows)
        cell = 520.0 / rows;
    if (cell > 40)
        cell = 40;
    double left = (PAGE_WIDTH - cell * columns) / 2;
    double top = PAGE_HEIGHT - MARGIN;

    fputs("0.8 G 0.5 w\n", file);
    for (int i = 0; i <= rows; i++)
    {
        point(file, left, top - i * cell);
        fputs("m ", file);
        point(file, left + columns * cell, top - i * cell);
        fputs("l S\n", file);
    }
    for (int j = 0; j <= columns; j++)
    {
        point(file, left + j * cell, top);
        fputs("m ", file);
        point(file, left + j * cell, top - rows * cell);
        fputs("l S\n", file);
    }

    fputs("1.5 w\n", file);
    for (int i = 0; i < count; i++)
    {
        if (words[i].row0 < 0)
            continue;
        set_color(file, colors[i % COLOR_COUNT], "RG");
        capsule(file, left + (words[i].col0 + 0.5) * cell,
                top - (words[i].row0 + 0.5) * cell,
                left + (words[i].col1 + 0.5) * cell,
                top - (words[i].row1 + 0.5) * cell, cell * 0.42);
    }

    double size = cell * 0.55;
    fputs("0.1 g\n", file);
    for (int row = 0; row < rows; row++)
        for (int col = 0; col < columns; col++)
        {
            char letter[2] = {letters[row * columns + col], '\0'};
            int width = letter[0] >= 'A' && letter[0] <= 'Z'
                            ? widths[letter[0] - 'A'] : 667;
            text(file, left + (col + 0.5) * cell - width * size / 2000,
                 top - (row + 0.5) * cell - CAP_HEIGHT * size / 2,
                 size, letter);
        }

    double x = MARGIN, y = top - rows * cell - 40;
    for (int i = 0; i < count; i++)
    {
        if (y < MARGIN)
        {
            x += 165;
            y = top - rows * cell - 40;
        }
        if (words[i].row0 < 0)
            fputs("0.6 g\n", file);
        else
            set_color(file, colors[i % COLOR_COUNT], "rg");
        text(file, x, y, 12, words[i].word);
        if (words[i].row0 < 0)
            text(file, x + 110, y, 9, "not found");
        y -= 18;
    }
}

int export_pdf(const char *path, const char *letters, int rows, int columns,
               const FoundWord *words, int count)
{
    if (rows <= 0 || columns <= 0)
        return 0;
    FILE *file = fopen(path, "wb");
    if (!file)
        return 0;

    long offsets[7];
    fputs("%PDF-1.4\n", file);
    offsets[1] = ftell(file);
    fputs("1 0 obj\n<< /Type /Catalog /Pages 2 0 R >>\nendobj\n", file);
    offsets[2] = ftell(file);
    fputs("2 0 obj\n<< /Type /Pages /Kids [3 0 R] /Count 1 >>\nendobj\n",
          file);
    offsets[3] = ftell(file);
    fprintf(file, "3 0 obj\n<< /Type /Page /Parent 2 0 R "
                  "/MediaBox [0 0 %d %d] /Resources << /Font << /F1 5 0 R "
                  ">> >> /Contents 4 0 R >>\nendobj\n",
            PAGE_WIDTH, PAGE_HEIGHT);

    // Length is only known once written: object 6
    offsets[4] = ftell(file);
    fputs("4 0 obj\n<< /Length 6 0 R >>\nstream\n", file);
    long start = ftell(file);
    draw(file, letters, rows, columns, words, count);
    long length = ftell(file) - start;
    fputs("endstream\nendobj\n", file);

    offsets[5] = ftell(file);
    fputs("5 0 obj\n<< /Type /Font /Subtype /Type1 "
          "/BaseFont /Helvetica-Bold >>\nendobj\n", file);
    offsets[6] = ftell(file);
    fprintf(file, "6 0 obj\n%ld\nendobj\n", length);

    long xref = ftell(file);
    fputs("xref\n0 7\n0000000000 65535 f \n", file);
    for (int i = 1; i <= 6; i++)
        fprintf(file, "%010ld 00000 n \n", offsets[i]);
    fprintf(file, "trailer\n<< /Size 7 /Root 1 0 R >>\n"
                  "startxref\n%ld\n%%%%EOF\n", xref);

    int ok = !ferror(file);
    return fclose(file) == 0 && ok;
}
