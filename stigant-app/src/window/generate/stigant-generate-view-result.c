#include <stdlib.h>

#include "stigant-generate-view-onboarding.h"
#include "stigant-generate.h"
#include "stigant-generate-controller.h"
#include "stigant-generate-model.h"
#include "widgets/stigant-grid-builder.h"

void stigant_generate_setup_result(StigantGenerate *self)
{
    add_generate_page(self, UI "generator/stigant-gen-result.ui", "gen_result", "generate-result");

    g_signal_connect(
        stigant_generate_get_model(self),
        "notify::generate-grid",
        G_CALLBACK(on_stigant_generate_grid_changed),
        self);

    // Back button
    g_signal_connect(
        stigant_generate_lookup(self, "gen_result", "back_btn"),
        "clicked",
        G_CALLBACK(on_back_clicked),
        self);
}

// RESULT TODO : FAIRE EN SORTE  de faire un thread
void on_stigant_generate_grid_changed(GObject *object, GParamSpec *pspec, gpointer user_data)
{
    StigantGenerate *self = STIGANT_GENERATE(user_data);
    char *new_grid_string = stigant_generate_model_get_generate_grid(stigant_generate_get_model(self));
    int size = stigant_generate_model_get_grid_size(stigant_generate_get_model(self));
    GtkWidget *new_grid = stigant_grid_builder_new(new_grid_string, size);

    GtkWidget *grid_slot = GTK_WIDGET(stigant_generate_lookup(self, "gen_result", "grid_slot"));
    GList *children = gtk_container_get_children(GTK_CONTAINER(grid_slot));
    for (GList *l = children; l != NULL; l = l->next)
        gtk_widget_destroy(GTK_WIDGET(l->data));
    g_list_free(children);

    gtk_box_pack_start(GTK_BOX(grid_slot),
                       new_grid,
                       TRUE,
                       TRUE,
                       5);
}

// BUTTON BACK VIEW
void on_back_clicked(GtkButton *button, gpointer user_data)
{
    StigantGenerate *self = STIGANT_GENERATE(user_data);
    stigant_generate_controller_on_back(stigant_generate_get_controller(self));
}
