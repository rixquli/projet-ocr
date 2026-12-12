#include <stdlib.h>

#include "window/generate/views/onboarding/stigant-generate-view-onboarding.h"
#include "window/generate/stigant-generate.h"
#include "window/generate/controller/stigant-generate-controller.h"
#include "window/generate/model/stigant-generate-model.h"
#include "widgets/stigant-grid-builder.h"


void stigant_generate_setup_onboarding(StigantGenerate *self)
{
    add_generate_page(self, UI "generator/stigant-gen-home.ui", "gen_home", "generate-onbording");

    // WORDS list binding
    g_signal_connect(
        stigant_generate_lookup(self, "gen_home", "word_entry"),
        "activate",
        G_CALLBACK(on_word_entry_activate),
        self);

    // Generation Word preset button
    GList *suggs = gtk_container_get_children(GTK_CONTAINER(stigant_generate_lookup(self, "gen_home", "sugg_box")));
    for (GList *it = suggs; it != NULL; it = it->next)
    {
        g_signal_connect(it->data, "clicked", G_CALLBACK(on_sugg_clicked), self);
    }
    g_list_free(suggs);

    // TEXT : Remaning words number
    g_object_bind_property_full(stigant_generate_get_model(self), "remaining-words",
                                stigant_generate_lookup(self, "gen_home", "remain_label"), "label",
                                G_BINDING_SYNC_CREATE,
                                nb_words_to_remain_text, NULL, NULL, NULL);


    // Title Entry
    g_signal_connect(
        stigant_generate_lookup(self, "gen_home", "title_entry"),
        "changed",
        G_CALLBACK(on_change_title),
        self);

    g_object_bind_property(stigant_generate_get_model(self), "title",
                           stigant_generate_lookup(self, "gen_home", "title_entry"), "text",
                           G_BINDING_SYNC_CREATE);

    // LEVEL : Radio Group
    g_signal_connect(
        stigant_generate_lookup(self, "gen_home", "diff_easy"),
        "clicked",
        G_CALLBACK(on_change_level),
        self);
    g_signal_connect(
        stigant_generate_lookup(self, "gen_home", "diff_medium"),
        "clicked",
        G_CALLBACK(on_change_level),
        self);

    g_signal_connect(
        stigant_generate_lookup(self, "gen_home", "diff_hard"),
        "clicked",
        G_CALLBACK(on_change_level),
        self);
    g_object_bind_property_full(stigant_generate_get_model(self), "level",
                                stigant_generate_lookup(self, "gen_home", "diff_hint"), "label",
                                G_BINDING_SYNC_CREATE,
                                level_to_text, NULL, NULL, NULL);

    // SIZE : Radio Group
    g_signal_connect(
        stigant_generate_lookup(self, "gen_home", "size_10"),
        "clicked",
        G_CALLBACK(on_change_size),
        self);
    g_signal_connect(
        stigant_generate_lookup(self, "gen_home", "size_12"),
        "clicked",
        G_CALLBACK(on_change_size),
        self);

    g_signal_connect(
        stigant_generate_lookup(self, "gen_home", "size_15"),
        "clicked",
        G_CALLBACK(on_change_size),
        self);

    // Validate Generation
    g_signal_connect(
        stigant_generate_lookup(self, "gen_home", "gen_btn"),
        "clicked",
        G_CALLBACK(on_generate_clicked),
        self);

    // Generation state : spinner + button + error message follow the model
    GObject *spinner = stigant_generate_lookup(self, "gen_home", "generate_spinner");
    g_object_bind_property_full(stigant_generate_get_model(self), "state",
                                spinner, "active",
                                G_BINDING_SYNC_CREATE,
                                state_is_loading, NULL, NULL, NULL);
    g_object_bind_property_full(stigant_generate_get_model(self), "state",
                                spinner, "visible",
                                G_BINDING_SYNC_CREATE,
                                state_is_loading, NULL, NULL, NULL);
    g_object_bind_property_full(stigant_generate_get_model(self), "state",
                                stigant_generate_lookup(self, "gen_home", "gen_btn"), "sensitive",
                                G_BINDING_SYNC_CREATE,
                                state_is_not_loading, NULL, NULL, NULL);
    g_object_bind_property_full(stigant_generate_get_model(self), "state",
                                stigant_generate_lookup(self, "gen_home", "err_words_too_long"), "reveal-child",
                                G_BINDING_SYNC_CREATE,
                                state_is_error, NULL, NULL, NULL);
}

// Fucntion that converte data to text for explanation
gboolean
nb_words_to_remain_text(GBinding *binding, const GValue *from, GValue *to, gpointer user_data)
{
    int nb = g_value_get_int(from);
    g_value_take_string(to, g_strdup_printf("%d restants", nb));
    return TRUE;
}

gboolean
level_to_text(GBinding *binding, const GValue *from, GValue *to, gpointer user_data)
{
    switch (g_value_get_enum(from))
    {
    case STIGANT_GENERATE_LEVEL_EASY:
        g_value_set_static_string(to, "Horizontal et vertical uniquement");
        break;

    case STIGANT_GENERATE_LEVEL_MEDIUM:
        g_value_set_static_string(to, "Horizontal, vertical et diagonales");
        break;

    case STIGANT_GENERATE_LEVEL_HARD:
        g_value_set_static_string(to, "Tous les sens, y compris à l'envers");
        break;

    default:
        return FALSE;
    }
    return TRUE;
}

// WORDS list helper function
GList *
get_word_chips(StigantGenerate *self)
{
    return gtk_container_get_children(
        GTK_CONTAINER(stigant_generate_lookup(self, "gen_home", "tags_box")));
}

gboolean
has_word(StigantGenerate *self, const char *word)
{
    gboolean found = FALSE;
    GList *chips = get_word_chips(self);

    for (GList *it = chips; it != NULL && !found; it = it->next)
    {
        GtkWidget *chip = gtk_bin_get_child(GTK_BIN(it->data));
        const char *w = g_object_get_data(G_OBJECT(chip), "word");
        found = (w && g_strcmp0(w, word) == 0);
    }

    g_list_free(chips);
    return found;
}

void stigant_generate_add_word(StigantGenerate *self, const char *raw)
{
    StigantGenerateController *controller = stigant_generate_get_controller(self);

    char *trimmed = g_strstrip(g_strdup(raw));
    char *word = g_utf8_strup(trimmed, -1);
    g_free(trimmed);

    if (*word == '\0' || has_word(self, word) || stigant_generate_controller_add_word(controller, word) == 0)
    {
        g_free(word);
        return;
    }

    GtkWidget *chip = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_style_context_add_class(gtk_widget_get_style_context(chip), "tag");
    gtk_widget_set_halign(chip, GTK_ALIGN_START);

    GtkWidget *label = gtk_label_new(word);
    gtk_widget_set_valign(label, GTK_ALIGN_CENTER);

    GtkWidget *close = gtk_button_new();
    gtk_button_set_relief(GTK_BUTTON(close), GTK_RELIEF_NONE);
    gtk_button_set_image(GTK_BUTTON(close),
                         gtk_image_new_from_resource("/org/stigant/App/icons/stigant-close-sm.svg"));
    gtk_widget_set_valign(close, GTK_ALIGN_CENTER);
    gtk_widget_set_tooltip_text(close, "Retirer");

    gtk_box_pack_start(GTK_BOX(chip), label, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(chip), close, FALSE, FALSE, 0);

    g_object_set_data_full(G_OBJECT(chip), "word", word, g_free);
    g_object_set_data(G_OBJECT(close), "chip", chip);
    g_signal_connect(close, "clicked", G_CALLBACK(on_chip_remove_clicked), self);

    gtk_container_add(GTK_CONTAINER(stigant_generate_lookup(self, "gen_home", "tags_box")), chip);
    gtk_widget_show_all(chip);
}

void on_word_entry_activate(GtkEntry *entry, gpointer user_data)
{
    StigantGenerate *self = STIGANT_GENERATE(user_data);
    char **parts = g_strsplit_set(gtk_entry_get_text(entry), ", ;", -1);

    for (char **p = parts; *p != NULL; p++)
        stigant_generate_add_word(self, *p);

    g_strfreev(parts);
    gtk_entry_set_text(entry, "");
}

void on_sugg_clicked(GtkButton *button, gpointer user_data)
{
    stigant_generate_add_word(STIGANT_GENERATE(user_data), gtk_widget_get_name(GTK_WIDGET(button)));
}

void on_chip_remove_clicked(GtkButton *button, gpointer user_data)
{
    StigantGenerate *self = STIGANT_GENERATE(user_data);
    GtkWidget *chip = g_object_get_data(G_OBJECT(button), "chip");

    stigant_generate_controller_remove_word(stigant_generate_get_controller(self),
                                            g_object_get_data(G_OBJECT(chip), "word"));

    gtk_widget_destroy(gtk_widget_get_parent(chip));
}

// FORM DATA SETTER
void on_change_title(GtkRadioButton *button, gpointer user_data)
{
    StigantGenerate *self = STIGANT_GENERATE(user_data);
    const gchar *title = gtk_entry_get_text(
        GTK_ENTRY(stigant_generate_lookup(self, "gen_home", "title_entry")));

    stigant_generate_controller_update_title(stigant_generate_get_controller(self), title);
}

void on_change_level(GtkRadioButton *button, gpointer user_data)
{
    StigantGenerate *self = STIGANT_GENERATE(user_data);

    if (!gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(button)))
        return;

    gint level = atoi(gtk_widget_get_name(GTK_WIDGET(button)));
    stigant_generate_controller_update_level(stigant_generate_get_controller(self), level);
}

void on_change_size(GtkRadioButton *button, gpointer user_data)
{
    StigantGenerate *self = STIGANT_GENERATE(user_data);

    if (!gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(button)))
        return;

    gint size = atoi(gtk_widget_get_name(GTK_WIDGET(button)));
    stigant_generate_controller_update_size(stigant_generate_get_controller(self), size);
}

// GENERATION STATE -> widgets (used by the bindings)
gboolean
state_is_loading(GBinding *binding, const GValue *from, GValue *to, gpointer user_data)
{
    g_value_set_boolean(to, g_value_get_enum(from) == STIGANT_GENERATE_STATE_LOADING);
    return TRUE;
}

gboolean
state_is_not_loading(GBinding *binding, const GValue *from, GValue *to, gpointer user_data)
{
    g_value_set_boolean(to, g_value_get_enum(from) != STIGANT_GENERATE_STATE_LOADING);
    return TRUE;
}

gboolean
state_is_error(GBinding *binding, const GValue *from, GValue *to, gpointer user_data)
{
    g_value_set_boolean(to, g_value_get_enum(from) == STIGANT_GENERATE_STATE_ERROR);
    return TRUE;
}

// BUTTON GENERATE VIEW
void on_generate_clicked(GtkButton *button, gpointer user_data)
{
    StigantGenerate *self = STIGANT_GENERATE(user_data);
    int res = stigant_generate_controller_on_generate_clicked(stigant_generate_get_controller(self));

    g_print("Res : %i\n", res);

    gtk_revealer_set_reveal_child(
        GTK_REVEALER(stigant_generate_lookup(self, "gen_home", "err_less_than_2_words")),
        res == 0);
}