#include "stigant-grid-builder.h"

#define N_COLORS 20

GtkWidget *stigant_grid_builder_new(const char *cells, int size)
{
    return stigant_grid_builder_new_rect(cells, size, size);
}

GtkWidget *stigant_grid_builder_new_rect(const char *cells, int rows,
                                         int columns)
{
    int size = MAX(rows, columns);
    GtkWidget *grid = gtk_grid_new();
    GtkStyleContext *ctx = gtk_widget_get_style_context(grid);

    gtk_grid_set_row_homogeneous(GTK_GRID(grid), TRUE);
    gtk_grid_set_column_homogeneous(GTK_GRID(grid), TRUE);
    gtk_widget_set_halign(grid, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(grid, GTK_ALIGN_CENTER);

    gtk_style_context_add_class(ctx, "letter-grid");
    if (size == 10)
        gtk_style_context_add_class(ctx, "medium");
    if (size >= 14)
        gtk_style_context_add_class(ctx, "dense");

    for (int r = 0; r < rows; r++)
        for (int c = 0; c < columns; c++)
        {
            char txt[2] = {cells[r * columns + c], '\0'};
            GtkWidget *cell = gtk_label_new(txt);
            gtk_grid_attach(GTK_GRID(grid), cell, c, r, 1, 1);
        }

    gtk_widget_show_all(grid);
    return grid;
}

void stigant_grid_builder_mark_word(GtkWidget *grid, int row, int col, int drow,
                                    int dcol, int length, int color)
{
    char cls[8];
    g_snprintf(cls, sizeof cls, "c%d", color % N_COLORS);

    for (int k = 0; k < length; k++)
    {
        GtkWidget *cell = gtk_grid_get_child_at(GTK_GRID(grid), col + dcol * k,
                                                row + drow * k);
        if (!cell)
            continue;
        GtkStyleContext *ctx = gtk_widget_get_style_context(cell);
        gtk_style_context_add_class(ctx, "hit");
        gtk_style_context_add_class(ctx, cls);
    }
}

void stigant_grid_builder_set_solved(GtkWidget *grid, gboolean solved)
{
    GtkStyleContext *ctx = gtk_widget_get_style_context(grid);

    if (solved)
        gtk_style_context_add_class(ctx, "solved");
    else
        gtk_style_context_remove_class(ctx, "solved");
}

GtkWidget *stigant_word_chip_new(const char *word, int color)
{
    char cls[8];
    g_snprintf(cls, sizeof cls, "c%d", color % N_COLORS);

    GtkWidget *chip = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_style_context_add_class(gtk_widget_get_style_context(chip),
                                "word-chip");

    GtkWidget *dot = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_valign(dot, GTK_ALIGN_CENTER);
    gtk_style_context_add_class(gtk_widget_get_style_context(dot), "dot");
    gtk_style_context_add_class(gtk_widget_get_style_context(dot), cls);

    gtk_box_pack_start(GTK_BOX(chip), dot, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(chip), gtk_label_new(word), FALSE, FALSE, 0);
    return chip;
}
