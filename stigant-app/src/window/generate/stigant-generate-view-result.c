#include <stdlib.h>
#include <string.h>

#include "stigant-generate-view-onboarding.h"
#include "stigant-generate-view-result.h"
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

    // Shuffle button : same generation as the onboarding button
    g_signal_connect(
        stigant_generate_lookup(self, "gen_result", "shuffle_btn"),
        "clicked",
        G_CALLBACK(on_shuffle_clicked),
        self);
    g_object_bind_property_full(stigant_generate_get_model(self), "state",
                                stigant_generate_lookup(self, "gen_result", "shuffle_btn"), "sensitive",
                                G_BINDING_SYNC_CREATE,
                                state_is_not_loading, NULL, NULL, NULL);

    // Solutions switch
    g_signal_connect(
        stigant_generate_lookup(self, "gen_result", "sol_switch"),
        "notify::active",
        G_CALLBACK(on_solutions_toggled),
        self);
}

static const int DROW[8] = {0, 0, 1, -1, -1, -1, 1, 1}; // g d b h hg hd bg bd
static const int DCOL[8] = {-1, 1, 0, 0, -1, 1, -1, 1};

static void
remove_all_children(GtkWidget *container)
{
    GList *children = gtk_container_get_children(GTK_CONTAINER(container));
    for (GList *l = children; l != NULL; l = l->next)
        gtk_widget_destroy(GTK_WIDGET(l->data));
    g_list_free(children);
}

static GtkWidget *
get_current_grid(StigantGenerate *self)
{
    GtkWidget *grid_slot = GTK_WIDGET(stigant_generate_lookup(self, "gen_result", "grid_slot"));
    GList *children = gtk_container_get_children(GTK_CONTAINER(grid_slot));
    GtkWidget *grid = children ? GTK_WIDGET(children->data) : NULL;
    g_list_free(children);
    return grid;
}

// One chip per word
static GtkWidget *
word_chip_new(const char *word, int color)
{
    char cls[8];
    g_snprintf(cls, sizeof cls, "c%d", color % 8);

    GtkWidget *chip = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_style_context_add_class(gtk_widget_get_style_context(chip), "word-chip");

    GtkWidget *dot = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_valign(dot, GTK_ALIGN_CENTER);
    gtk_style_context_add_class(gtk_widget_get_style_context(dot), "dot");
    gtk_style_context_add_class(gtk_widget_get_style_context(dot), cls);

    gtk_box_pack_start(GTK_BOX(chip), dot, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(chip), gtk_label_new(word), FALSE, FALSE, 0);
    return chip;
}

void on_stigant_generate_grid_changed(GObject *object, GParamSpec *pspec, gpointer user_data)
{
    StigantGenerate *self = STIGANT_GENERATE(user_data);
    GeneratedGrid *generated = stigant_generate_model_get_generate_grid(stigant_generate_get_model(self));
    if (generated == NULL)
        return;

    GtkWidget *grid      = stigant_grid_builder_new(generated->grid->grille, generated->grid->width);
    GtkWidget *words_box = GTK_WIDGET(stigant_generate_lookup(self, "gen_result", "words_box"));
    GtkWidget *grid_slot = GTK_WIDGET(stigant_generate_lookup(self, "gen_result", "grid_slot"));

    remove_all_children(words_box);
    for (int i = 0; i < generated->word_amount; i++)
    {
        PlacedWord *w = &generated->words[i];
        stigant_grid_builder_mark_word(grid, w->x, w->y, DROW[w->direction], DCOL[w->direction], strlen(w->word), i);
        gtk_container_add(GTK_CONTAINER(words_box), word_chip_new(w->word, i));
    }
    gtk_widget_show_all(words_box);

    stigant_grid_builder_set_solved(grid, gtk_switch_get_active(GTK_SWITCH(stigant_generate_lookup(self, "gen_result", "sol_switch"))));
    remove_all_children(grid_slot);
    gtk_box_pack_start(GTK_BOX(grid_slot), grid, TRUE, TRUE, 5);
}

// BUTTON SHUFFLE : regenerate with the same words / size / level
void on_shuffle_clicked(GtkButton *button, gpointer user_data)
{
    StigantGenerate *self = STIGANT_GENERATE(user_data);
    stigant_generate_controller_on_generate_clicked(stigant_generate_get_controller(self));
}

// SWITCH SOLUTIONS
void on_solutions_toggled(GObject *object, GParamSpec *pspec, gpointer user_data)
{
    StigantGenerate *self = STIGANT_GENERATE(user_data);
    GtkWidget *grid = get_current_grid(self);
    if (grid == NULL)
        return;

    stigant_grid_builder_set_solved(grid, gtk_switch_get_active(GTK_SWITCH(object)));
}

// BUTTON BACK VIEW
void on_back_clicked(GtkButton *button, gpointer user_data)
{
    StigantGenerate *self = STIGANT_GENERATE(user_data);
    stigant_generate_controller_on_back(stigant_generate_get_controller(self));
}
