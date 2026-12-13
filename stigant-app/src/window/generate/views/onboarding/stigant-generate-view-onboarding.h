#ifndef STIGANT_GENERATE_VIEW_ONBOARDING_H
#define STIGANT_GENERATE_VIEW_ONBOARDING_H

#include <gtk/gtk.h>

#include "window/generate/stigant-generate.h"

#define UI "/org/stigant/App/ui/"

void stigant_generate_setup_onboarding(StigantGenerate *self);

gboolean nb_words_to_remain_text(GBinding *binding, const GValue *from,
                                 GValue *to, gpointer user_data);
gboolean level_to_text(GBinding *binding, const GValue *from, GValue *to,
                       gpointer user_data);
gboolean state_is_loading(GBinding *binding, const GValue *from, GValue *to,
                          gpointer user_data);
gboolean state_is_not_loading(GBinding *binding, const GValue *from, GValue *to,
                              gpointer user_data);
gboolean state_is_error(GBinding *binding, const GValue *from, GValue *to,
                        gpointer user_data);

GList *get_word_chips(StigantGenerate *self);
gboolean has_word(StigantGenerate *self, const char *word);
void stigant_generate_add_word(StigantGenerate *self, const char *raw);

void on_word_entry_activate(GtkEntry *entry, gpointer user_data);
void on_sugg_clicked(GtkButton *button, gpointer user_data);
void on_chip_remove_clicked(GtkButton *button, gpointer user_data);

void on_change_title(GtkRadioButton *button, gpointer user_data);
void on_change_level(GtkRadioButton *button, gpointer user_data);
void on_change_size(GtkRadioButton *button, gpointer user_data);

void on_generate_clicked(GtkButton *button, gpointer user_data);

#endif
