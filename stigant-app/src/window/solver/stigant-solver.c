#include "window/solver/model/stigant-solver-model.h"
#include "window/solver/controller/stigant-solver-controller.h"
#include "window/solver/stigant-solver.h"
#include "window/solver/views/onboarding/stigant-solver-view-onboarding.h"
#include "window/solver/views/work/stigant-solver-view-work.h"

struct _StigantSolver
{

    GtkStack parent_instance;

    GHashTable *pages;
    StigantSolverModel *model;
    StigantSolverController *controller;
};

G_DEFINE_FINAL_TYPE(StigantSolver, stigant_solver, GTK_TYPE_STACK)

void add_solver_page(StigantSolver *self, const char *resource,
                     const char *page, const char *name)
{
    GtkBuilder *builder = gtk_builder_new_from_resource(resource);
    GtkWidget *root = GTK_WIDGET(gtk_builder_get_object(builder, page));

    gtk_stack_add_named(GTK_STACK(self), root, name);
    g_hash_table_insert(self->pages, g_strdup(page), builder);
}

static void stigant_solver_finalize(GObject *object)
{
    StigantSolver *self = STIGANT_SOLVER(object);

    g_clear_object(&self->controller);
    g_clear_object(&self->model);
    g_hash_table_unref(self->pages); // Free all the builder
    G_OBJECT_CLASS(stigant_solver_parent_class)
        ->finalize(object); // let the parent free itself
}

static void stigant_solver_class_init(StigantSolverClass *klass)
{
    G_OBJECT_CLASS(klass)->finalize = stigant_solver_finalize;
}

static void stigant_solver_init(StigantSolver *self)
{
    self->model = stigant_solver_model_new();
    self->controller = stigant_solver_controller_new(self->model);

    self->pages = g_hash_table_new_full(g_str_hash, g_str_equal, g_free,
                                        g_object_unref); // create a dictionary

    stigant_solver_setup_onboarding(self);
    stigant_solver_setup_work(self);

    // Binding function
    g_signal_connect(self->model, "notify::step",
                     G_CALLBACK(on_solver_step_changed), self);
    g_signal_connect(self->model, "notify::error",
                     G_CALLBACK(on_solver_error_changed), self);
}

void on_solver_step_changed(GObject *object, GParamSpec *pspec,
                            gpointer user_data)
{
    StigantSolver *self = STIGANT_SOLVER(user_data);

    switch (stigant_solver_model_get_step(self->model))
    {
    case STIGANT_SOLVER_ONBORDING:
        gtk_stack_set_visible_child_name(GTK_STACK(self), "solve-home");
        break;

    case STIGANT_SOLVER_WORK:
        gtk_stack_set_visible_child_name(GTK_STACK(self), "solve-work");
        break;
    }
}

void stigant_solver_show_error(StigantSolver *self, const char *message)
{
    GtkWidget *parent = gtk_widget_get_toplevel(GTK_WIDGET(self));
    GtkWidget *dialog = gtk_message_dialog_new(
        GTK_IS_WINDOW(parent) ? GTK_WINDOW(parent) : NULL,
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT, GTK_MESSAGE_ERROR,
        GTK_BUTTONS_CLOSE, "%s", message);
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

void on_solver_error_changed(GObject *object, GParamSpec *pspec,
                             gpointer user_data)
{
    const char *error =
        stigant_solver_model_get_error(STIGANT_SOLVER_MODEL(object));
    if (error != NULL)
        stigant_solver_show_error(STIGANT_SOLVER(user_data), error);
}

StigantSolver *stigant_solver_new()
{
    return g_object_new(STIGANT_TYPE_SOLVER, NULL);
}

GObject *stigant_solver_lookup(StigantSolver *self, const char *page,
                               const char *id)
{
    GtkBuilder *builder = g_hash_table_lookup(self->pages, page);
    return builder ? gtk_builder_get_object(builder, id) : NULL;
}

StigantSolverController *stigant_solver_get_controller(StigantSolver *self)
{
    g_return_val_if_fail(STIGANT_IS_SOLVER(self), NULL);
    return self->controller;
}

StigantSolverModel *stigant_solver_get_model(StigantSolver *self)
{
    g_return_val_if_fail(STIGANT_IS_SOLVER(self), NULL);
    return self->model;
}
