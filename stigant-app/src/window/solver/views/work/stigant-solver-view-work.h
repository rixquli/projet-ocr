#pragma once
#include <gtk/gtk.h>
#include "window/solver/stigant-solver.h"

#define UI "/org/stigant/App/ui/"

void stigant_solver_setup_work(StigantSolver *self);

// Model -> widgets
void on_solver_pixbuf_changed(GObject *object, GParamSpec *pspec,
                              gpointer user_data);
void on_solver_rotation_changed(GObject *object, GParamSpec *pspec,
                                gpointer user_data);
void on_solver_phase_changed(GObject *object, GParamSpec *pspec,
                             gpointer user_data);
void on_solver_result_changed(GObject *object, GParamSpec *pspec,
                              gpointer user_data);
gboolean on_photo_draw(GtkWidget *widget, cairo_t *cr, gpointer user_data);
gboolean rotation_to_text(GBinding *binding, const GValue *from, GValue *to,
                          gpointer user_data);
gboolean result_to_title(GBinding *binding, const GValue *from, GValue *to,
                         gpointer user_data);

// Widgets -> controller
void on_click_start(GtkButton *button, gpointer user_data);
void on_click_rotate_left(GtkButton *button, gpointer user_data);
void on_click_rotate_right(GtkButton *button, gpointer user_data);
void on_dial_changed(GtkAdjustment *adjustment, gpointer user_data);
void on_click_auto(GtkButton *button, gpointer user_data);
void on_click_continue(GtkButton *button, gpointer user_data);
void on_solver_solutions_toggled(GObject *object, GParamSpec *pspec,
                                 gpointer user_data);
void on_click_export(GtkButton *button, gpointer user_data);
void on_click_new_image(GtkButton *button, gpointer user_data);
