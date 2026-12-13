#pragma once
#include <gtk/gtk.h>
#include "window/solver/model/stigant-solver-model.h"

#define STIGANT_TYPE_SOLVER_CONTROLLER (stigant_solver_controller_get_type())
G_DECLARE_FINAL_TYPE(StigantSolverController, stigant_solver_controller,
                     STIGANT, SOLVER_CONTROLLER, GObject)

StigantSolverController *
stigant_solver_controller_new(StigantSolverModel *model);

// 1 - Loading
void stigant_solver_controller_upload_image(StigantSolverController *self);
void stigant_solver_controller_load_image(StigantSolverController *self,
                                          const char *path);
void stigant_solver_controller_load_example(StigantSolverController *self);

// 2 - Cleaning + black and white (+ auto angle, used by step 3)
void stigant_solver_controller_start_clean(StigantSolverController *self);

// 3 - Rotation
void stigant_solver_controller_rotate_quarter(StigantSolverController *self,
                                              int delta);
void stigant_solver_controller_set_angle(StigantSolverController *self,
                                         double angle);
void stigant_solver_controller_auto_angle(StigantSolverController *self);

// 4 - Digitization: cut grid + word list, neural network, solver
void stigant_solver_controller_start_digitize(StigantSolverController *self);

// Result
int stigant_solver_controller_export_pdf(StigantSolverController *self,
                                         GtkWidget *grid, const char *path);
void stigant_solver_controller_new_image(StigantSolverController *self);
