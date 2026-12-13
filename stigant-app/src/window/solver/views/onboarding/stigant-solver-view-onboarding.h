#pragma once
#include <gtk/gtk.h>
#include "window/solver/stigant-solver.h"

#define UI "/org/stigant/App/ui/"

void stigant_solver_setup_onboarding(StigantSolver *self);
void on_click_import_image(GtkButton *button, gpointer user_data);
void on_click_try_exemple_image(GtkButton *button, gpointer user_data);
gboolean solver_state_is_not_loading(GBinding *binding, const GValue *from,
                                     GValue *to, gpointer user_data);
