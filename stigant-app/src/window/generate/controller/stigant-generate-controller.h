#pragma once
#include <gtk/gtk.h>
#include "window/generate/model/stigant-generate-model.h"

#define STIGANT_TYPE_GENERATE_CONTROLLER                                       \
    (stigant_generate_controller_get_type())
G_DECLARE_FINAL_TYPE(StigantGenerateController, stigant_generate_controller,
                     STIGANT, GENERATE_CONTROLLER, GObject)

StigantGenerateController *
stigant_generate_controller_new(StigantGenerateModel *model);
void stigant_generate_controller_update_title(StigantGenerateController *self,
                                              const char *title);

void stigant_generate_controller_update_level(StigantGenerateController *self,
                                              int level);
void stigant_generate_controller_update_size(StigantGenerateController *self,
                                             int size);
int stigant_generate_controller_add_word(StigantGenerateController *self,
                                         const char *word);
void stigant_generate_controller_remove_word(StigantGenerateController *self,
                                             const char *word);
int stigant_generate_controller_on_generate_clicked(
    StigantGenerateController *self);
void stigant_generate_controller_on_back(StigantGenerateController *self);
int stigant_generate_controller_export_pdf(StigantGenerateController *self,
                                           GtkWidget *grid_widget,
                                           const char *path);