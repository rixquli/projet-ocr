#include "export-pdf.h"
#include <cairo-pdf.h>
#include <stdlib.h>

#define PAGE_W 595.0 // A4
#define PAGE_H 842.0
#define MARGIN 40.0
#define N_COLORS 20

struct _PdfExport
{
    cairo_surface_t *grid; // recording of the widget drawing
    int w, h;
    char *title;
    char **words;
    GdkRGBA *colors;
    int nb_words;
};

static void draw_text(cairo_t *cr, double x, double y, double size,
                      const char *text)
{
    cairo_set_source_rgb(cr, 0, 0, 0);
    cairo_set_font_size(cr, size);
    cairo_move_to(cr, x, y);
    cairo_show_text(cr, text);
}

PdfExport *pdf_export_prepare(GtkWidget *grid, const char *title, char **words,
                              int nb_words)
{
    PdfExport *export = calloc(1, sizeof(PdfExport));
    export->w = gtk_widget_get_allocated_width(grid);
    export->h = gtk_widget_get_allocated_height(grid);
    export->title = g_strdup(title);
    export->words = g_strdupv(words);
    export->nb_words = nb_words;
    export->colors = calloc(nb_words, sizeof(GdkRGBA));

    export->grid =
        cairo_recording_surface_create(CAIRO_CONTENT_COLOR_ALPHA, NULL);
    cairo_t *cr = cairo_create(export->grid);
    gtk_widget_draw(grid, cr);
    cairo_destroy(cr);

    // Same colors as the grid (defined in generator.css)
    GtkStyleContext *ctx = gtk_widget_get_style_context(grid);
    for (int i = 0; i < nb_words; i++)
    {
        char name[32];
        g_snprintf(name, sizeof name, "stigant_c%d", i % N_COLORS);
        if (!gtk_style_context_lookup_color(ctx, name, &export->colors[i]))
            gdk_rgba_parse(&export->colors[i], "gray");
    }

    return export;
}

int pdf_export_write(PdfExport *export, const char *path)
{
    if (export->w <= 0 || export->h <= 0)
        return 0;

    cairo_surface_t *pdf = cairo_pdf_surface_create(path, PAGE_W, PAGE_H);
    cairo_t *cr = cairo_create(pdf);
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL,
                           CAIRO_FONT_WEIGHT_NORMAL);

    // Title
    draw_text(cr, MARGIN, MARGIN + 20, 22, export->title);
    double y = MARGIN + 50;

    // Grid
    double scale = (PAGE_W - 2 * MARGIN) / export->w;
    cairo_save(cr);
    cairo_translate(cr, MARGIN, y);
    cairo_scale(cr, scale, scale);
    cairo_set_source_surface(cr, export->grid, 0, 0);
    cairo_paint(cr);
    cairo_restore(cr);
    y += export->h * scale + 40;

    // Words side by side
    draw_text(cr, MARGIN, y, 22, "Mots :");
    y += 36;
    double x = MARGIN;
    cairo_set_font_size(cr, 18);

    for (int i = 0; i < export->nb_words; i++)
    {
        cairo_text_extents_t ext;
        cairo_text_extents(cr, export->words[i], &ext);
        double width = 26 + ext.x_advance; // square + word

        if (x > MARGIN && x + width > PAGE_W - MARGIN)
        {
            x = MARGIN;
            y += 30;
        }
        if (y > PAGE_H - MARGIN)
        {
            cairo_show_page(cr);
            y = MARGIN + 20;
        }

        gdk_cairo_set_source_rgba(cr, &export->colors[i]);
        cairo_rectangle(cr, x, y - 14, 16, 16);
        cairo_fill(cr);

        draw_text(cr, x + 26, y, 18, export->words[i]);
        x += width + 24;
    }

    cairo_destroy(cr);
    cairo_surface_finish(pdf);
    int ok = cairo_surface_status(pdf) == CAIRO_STATUS_SUCCESS;
    cairo_surface_destroy(pdf);
    return ok;
}

void pdf_export_free(PdfExport *export)
{
    cairo_surface_destroy(export->grid);
    g_free(export->title);
    g_strfreev(export->words);
    free(export->colors);
    free(export);
}
