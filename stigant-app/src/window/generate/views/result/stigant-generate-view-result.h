#ifndef STIGANT_GENERATE_VIEW_RESULT_H
#define STIGANT_GENERATE_VIEW_RESULT_H

#include <gtk/gtk.h>

#include "window/generate/stigant-generate.h"

#define UI "/org/stigant/App/ui/"

void stigant_generate_setup_result(StigantGenerate *self);
void on_back_clicked(GtkButton *button, gpointer user_data);
void on_stigant_generate_grid_changed(GObject *object, GParamSpec *pspec,
                                      gpointer user_data);
void on_shuffle_clicked(GtkButton *button, gpointer user_data);
void on_solutions_toggled(GObject *object, GParamSpec *pspec,
                          gpointer user_data);
void on_export_clicked(GtkButton *button, gpointer user_data);

#endif
