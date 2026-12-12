#include "window/solver/views/onboarding/stigant-solver-view-onboarding.h"
#include "window/solver/controller/stigant-solver-controller.h"
#include "window/solver/stigant-solver.h"

void stigant_solver_setup_onboarding(StigantSolver *self)
{
    add_solver_page(self, UI "solver/stigant-solve-home.ui", "solve_home", "solve-home");

    g_signal_connect(
        stigant_solver_lookup(self, "solve_home", "import_btn"),
        "clicked",
        G_CALLBACK(on_click_import_image),
        self);

    g_signal_connect(
        stigant_solver_lookup(self, "solve_home", "exemple_btn"),
        "clicked",
        G_CALLBACK(on_click_try_exemple_image),
        self);

    // BINDING to secure
    g_object_bind_property_full(stigant_solver_get_model(self), "state",
                                stigant_solver_lookup(self, "solve_home", "import_btn"), "sensitive",
                                G_BINDING_SYNC_CREATE,
                                solver_state_is_not_loading, NULL, NULL, NULL);
    g_object_bind_property_full(stigant_solver_get_model(self), "state",
                                stigant_solver_lookup(self, "solve_home", "exemple_btn"), "sensitive",
                                G_BINDING_SYNC_CREATE,
                                solver_state_is_not_loading, NULL, NULL, NULL);
}

gboolean
solver_state_is_not_loading(GBinding *binding, const GValue *from, GValue *to, gpointer user_data)
{
    g_value_set_boolean(to, g_value_get_enum(from) != STIGANT_SOLVER_STATE_LOADING);
    return TRUE;
}

void on_click_import_image(GtkButton *button, gpointer user_data)
{
    StigantSolver *self = STIGANT_SOLVER(user_data);
    stigant_solver_controller_upload_image(stigant_solver_get_controller(self));
}

void on_click_try_exemple_image(GtkButton *button, gpointer user_data)
{
    StigantSolver *self = STIGANT_SOLVER(user_data);
    stigant_solver_controller_load_example(stigant_solver_get_controller(self));
}
