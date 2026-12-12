#pragma once
#include <gtk/gtk.h>

G_BEGIN_DECLS

GtkWidget *stigant_grid_builder_new (const char *cells, int size);

// cells holds rows * columns letters, row by row
GtkWidget *stigant_grid_builder_new_rect (const char *cells, int rows, int columns);

void stigant_grid_builder_mark_word (GtkWidget *grid, int row, int col,
                                     int drow, int dcol, int length,
                                     int color);

void stigant_grid_builder_set_solved (GtkWidget *grid, gboolean solved);

// Colored dot + word, same color index as stigant_grid_builder_mark_word
GtkWidget *stigant_word_chip_new (const char *word, int color);

G_END_DECLS
