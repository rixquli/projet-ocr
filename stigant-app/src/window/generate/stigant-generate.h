#pragma once
#include <gtk/gtk.h>
#include "window/generate/controller/stigant-generate-controller.h"

#define STIGANT_TYPE_GENERATE (stigant_generate_get_type())
G_DECLARE_FINAL_TYPE(StigantGenerate, stigant_generate, STIGANT, GENERATE,
                     GtkStack)

#define UI "/org/stigant/App/ui/"

StigantGenerate *stigant_generate_new();
GObject *stigant_generate_lookup(StigantGenerate *self, const char *page,
                                 const char *id);
StigantGenerateController *
stigant_generate_get_controller(StigantGenerate *self);
StigantGenerateModel *stigant_generate_get_model(StigantGenerate *self);
void on_stigant_step_changed(GObject *object, GParamSpec *pspec,
                             gpointer user_data);
void on_stigant_generate_grid_changed(GObject *object, GParamSpec *pspec,
                                      gpointer user_data);
void on_back_clicked(GtkButton *button, gpointer user_data);
void add_generate_page(StigantGenerate *self, const char *resource,
                       const char *page, const char *name);