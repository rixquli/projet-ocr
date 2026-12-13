#pragma once
#include <gtk/gtk.h>
#include "window/solver/model/stigant-solver-model.h"
#include "window/solver/controller/stigant-solver-controller.h"

#define STIGANT_TYPE_SOLVER (stigant_solver_get_type())
G_DECLARE_FINAL_TYPE(StigantSolver, stigant_solver, STIGANT, SOLVER, GtkStack)

#define UI "/org/stigant/App/ui/"

StigantSolver *stigant_solver_new();
GObject *stigant_solver_lookup(StigantSolver *self, const char *page,
                               const char *id);
void add_solver_page(StigantSolver *self, const char *resource,
                     const char *page, const char *name);

StigantSolverModel *stigant_solver_get_model(StigantSolver *self);
StigantSolverController *stigant_solver_get_controller(StigantSolver *self);

void stigant_solver_show_error(StigantSolver *self, const char *message);
void on_solver_step_changed(GObject *object, GParamSpec *pspec,
                            gpointer user_data);
void on_solver_error_changed(GObject *object, GParamSpec *pspec,
                             gpointer user_data);
