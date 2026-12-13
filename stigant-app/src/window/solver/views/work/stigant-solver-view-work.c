#include <math.h>

#include "window/solver/views/work/stigant-solver-view-work.h"
#include "window/solver/stigant-solver.h"
#include "window/solver/controller/stigant-solver-controller.h"
#include "window/solver/model/stigant-solver-model.h"
#include "widgets/stigant-grid-builder.h"

static const int DROW[8] = {0, 0, 1, -1, -1, -1, 1, 1}; // g d b h hg hd bg bd
static const int DCOL[8] = {-1, 1, 0, 0, -1, 1, -1, 1};

// Segmentation + neural network running -> spinner on, button off
static gboolean state_is_loading(GBinding *binding, const GValue *from,
                                 GValue *to, gpointer user_data)
{
    g_value_set_boolean(to,
                        g_value_get_enum(from) == STIGANT_SOLVER_STATE_LOADING);
    return TRUE;
}

static gboolean state_is_not_loading(GBinding *binding, const GValue *from,
                                     GValue *to, gpointer user_data)
{
    g_value_set_boolean(to,
                        g_value_get_enum(from) != STIGANT_SOLVER_STATE_LOADING);
    return TRUE;
}

void stigant_solver_setup_work(StigantSolver *self)
{
    add_solver_page(self, UI "solver/stigant-solve-work.ui", "solve_work",
                    "solve-work");

    StigantSolverModel *model = stigant_solver_get_model(self);

    // PHOTO
    g_signal_connect(stigant_solver_lookup(self, "solve_work", "photo"), "draw",
                     G_CALLBACK(on_photo_draw), self);
    g_signal_connect(model, "notify::pixbuf",
                     G_CALLBACK(on_solver_pixbuf_changed), self);
    g_signal_connect(model, "notify::rotation",
                     G_CALLBACK(on_solver_rotation_changed), self);

    // PHASE
    g_signal_connect(model, "notify::phase",
                     G_CALLBACK(on_solver_phase_changed), self);
    g_signal_connect(model, "notify::result",
                     G_CALLBACK(on_solver_result_changed), self);

    // STEP 2 : button click
    g_signal_connect(stigant_solver_lookup(self, "solve_work", "start_btn"),
                     "clicked", G_CALLBACK(on_click_start), self);

    // STEP 3 : binding every button / slider / texte display depending on the
    // value
    g_object_bind_property(
        model, "angle",
        stigant_solver_lookup(self, "solve_work", "dial_adjustment"), "value",
        G_BINDING_SYNC_CREATE);
    g_signal_connect(
        stigant_solver_lookup(self, "solve_work", "dial_adjustment"),
        "value-changed", G_CALLBACK(on_dial_changed), self);
    g_object_bind_property_full(
        model, "rotation",
        stigant_solver_lookup(self, "solve_work", "angle_label"), "label",
        G_BINDING_SYNC_CREATE, rotation_to_text, NULL, NULL, NULL);
    g_object_bind_property(
        stigant_solver_lookup(self, "solve_work", "precise_btn"), "active",
        stigant_solver_lookup(self, "solve_work", "precise_revealer"),
        "reveal-child", G_BINDING_SYNC_CREATE);
    g_signal_connect(
        stigant_solver_lookup(self, "solve_work", "rotate_left_btn"), "clicked",
        G_CALLBACK(on_click_rotate_left), self);
    g_signal_connect(
        stigant_solver_lookup(self, "solve_work", "rotate_right_btn"),
        "clicked", G_CALLBACK(on_click_rotate_right), self);
    g_signal_connect(stigant_solver_lookup(self, "solve_work", "auto_btn"),
                     "clicked", G_CALLBACK(on_click_auto), self);
    g_signal_connect(stigant_solver_lookup(self, "solve_work", "continue_btn"),
                     "clicked", G_CALLBACK(on_click_continue), self);
    g_object_bind_property_full(
        model, "state",
        stigant_solver_lookup(self, "solve_work", "continue_spinner"), "active",
        G_BINDING_SYNC_CREATE, state_is_loading, NULL, NULL, NULL);
    g_object_bind_property_full(
        model, "state",
        stigant_solver_lookup(self, "solve_work", "continue_spinner"),
        "visible", G_BINDING_SYNC_CREATE, state_is_loading, NULL, NULL, NULL);
    g_object_bind_property_full(
        model, "state",
        stigant_solver_lookup(self, "solve_work", "continue_btn"), "sensitive",
        G_BINDING_SYNC_CREATE, state_is_not_loading, NULL, NULL, NULL);

    // STEP 4 : binding button
    g_object_bind_property_full(
        model, "result",
        stigant_solver_lookup(self, "solve_work", "done_title"), "label",
        G_BINDING_SYNC_CREATE, result_to_title, NULL, NULL, NULL);
    g_signal_connect(stigant_solver_lookup(self, "solve_work", "sol_switch"),
                     "notify::active", G_CALLBACK(on_solver_solutions_toggled),
                     self);
    g_signal_connect(stigant_solver_lookup(self, "solve_work", "export_btn"),
                     "clicked", G_CALLBACK(on_click_export), self);
    g_signal_connect(stigant_solver_lookup(self, "solve_work", "new_btn"),
                     "clicked", G_CALLBACK(on_click_new_image), self);

    on_solver_phase_changed(G_OBJECT(model), NULL, self);
}

// PHOTO (cairo)

void on_solver_pixbuf_changed(GObject *object, GParamSpec *pspec,
                              gpointer user_data)
{
    StigantSolver *self = STIGANT_SOLVER(user_data);
    gtk_widget_queue_draw(
        GTK_WIDGET(stigant_solver_lookup(self, "solve_work", "photo")));
}

gboolean on_photo_draw(GtkWidget *widget, cairo_t *cr, gpointer user_data)
{
    StigantSolver *self = STIGANT_SOLVER(user_data);
    GdkPixbuf *pixbuf =
        stigant_solver_model_get_pixbuf(stigant_solver_get_model(self));
    if (pixbuf == NULL)
        return FALSE;

    double width = gtk_widget_get_allocated_width(widget);
    double height = gtk_widget_get_allocated_height(widget);
    double w = gdk_pixbuf_get_width(pixbuf);
    double h = gdk_pixbuf_get_height(pixbuf);
    double radians =
        stigant_solver_model_get_rotation(stigant_solver_get_model(self)) *
        G_PI / 180.0;
    double scale = MIN(width, height) / hypot(w, h);

    cairo_translate(cr, width / 2, height / 2);
    cairo_rotate(cr, radians);
    cairo_scale(cr, scale, scale);
    gdk_cairo_set_source_pixbuf(cr, pixbuf, -w / 2, -h / 2);
    cairo_paint(cr);
    return FALSE;
}

void on_solver_rotation_changed(GObject *object, GParamSpec *pspec,
                                gpointer user_data)
{
    StigantSolver *self = STIGANT_SOLVER(user_data);
    gtk_widget_queue_draw(
        GTK_WIDGET(stigant_solver_lookup(self, "solve_work", "photo")));
}

// Rotation -> text of angle_label to display
gboolean rotation_to_text(GBinding *binding, const GValue *from, GValue *to,
                          gpointer user_data)
{
    char *text = g_strdup_printf("%.1f°", g_value_get_double(from));
    g_value_take_string(to, text);
    return TRUE;
}

// Change the view depending on the phase
void on_solver_phase_changed(GObject *object, GParamSpec *pspec,
                             gpointer user_data)
{
    StigantSolver *self = STIGANT_SOLVER(user_data);
    StigantSolverPhase phase =
        stigant_solver_model_get_phase(STIGANT_SOLVER_MODEL(object));

    const char *bar = "idle";
    const char *stage = "photo";
    switch (phase)
    {
    case STIGANT_SOLVER_PHASE_PREVIEW:
        bar = "idle";
        break;
    case STIGANT_SOLVER_PHASE_ROTATE:
        bar = "rotate";
        break;
    case STIGANT_SOLVER_PHASE_DONE:
        bar = "done";
        stage = "board";
        break;
    }

    gtk_stack_set_visible_child_name(
        GTK_STACK(stigant_solver_lookup(self, "solve_work", "bar_stack")), bar);
    gtk_stack_set_visible_child_name(
        GTK_STACK(stigant_solver_lookup(self, "solve_work", "stage_stack")),
        stage);

    // TO close the precise button everitime
    if (phase != STIGANT_SOLVER_PHASE_ROTATE)
    {
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(stigant_solver_lookup(
                                         self, "solve_work", "precise_btn")),
                                     FALSE);
    }
}

// RESULT : grid + words

static void remove_all_children(GtkWidget *container)
{
    GList *children = gtk_container_get_children(GTK_CONTAINER(container));
    for (GList *l = children; l != NULL; l = l->next)
        gtk_widget_destroy(GTK_WIDGET(l->data));
    g_list_free(children);
}

void on_solver_result_changed(GObject *object, GParamSpec *pspec,
                              gpointer user_data)
{
    StigantSolver *self = STIGANT_SOLVER(user_data);
    SolverResult *res =
        stigant_solver_model_get_result(STIGANT_SOLVER_MODEL(object));
    GtkWidget *grid_slot =
        GTK_WIDGET(stigant_solver_lookup(self, "solve_work", "grid_slot"));
    GtkWidget *words_box =
        GTK_WIDGET(stigant_solver_lookup(self, "solve_work", "words_box"));

    if (res == NULL)
        return;

    remove_all_children(grid_slot);
    remove_all_children(words_box);

    GtkWidget *grid =
        stigant_grid_builder_new_rect(res->cells, res->rows, res->columns);

    for (int i = 0; i < res->nb_words; i++)
    {
        SolvedWord *w = &res->words[i];
        stigant_grid_builder_mark_word(grid, w->row, w->col, DROW[w->direction],
                                       DCOL[w->direction], w->length, i);
        gtk_container_add(GTK_CONTAINER(words_box),
                          stigant_word_chip_new(w->text, i));
    }
    stigant_grid_builder_set_solved(
        grid, gtk_switch_get_active(GTK_SWITCH(
                  stigant_solver_lookup(self, "solve_work", "sol_switch"))));

    gtk_box_pack_start(GTK_BOX(grid_slot), grid, FALSE, FALSE, 0);
    gtk_widget_show_all(words_box);
}

// Result -> text of done_title to display
gboolean result_to_title(GBinding *binding, const GValue *from, GValue *to,
                         gpointer user_data)
{
    SolverResult *res = g_value_get_pointer(from);
    if (res == NULL)
        return FALSE;

    g_value_take_string(
        to,
        g_strdup_printf(res->nb_words > 1 ? "%d mots trouvés" : "%d mot trouvé",
                        res->nb_words));
    return TRUE;
}

void on_solver_solutions_toggled(GObject *object, GParamSpec *pspec,
                                 gpointer user_data)
{
    StigantSolver *self = STIGANT_SOLVER(user_data);
    GList *children = gtk_container_get_children(
        GTK_CONTAINER(stigant_solver_lookup(self, "solve_work", "grid_slot")));

    stigant_grid_builder_set_solved(GTK_WIDGET(children->data),
                                    gtk_switch_get_active(GTK_SWITCH(object)));
    g_list_free(children);
}

// BUTTONS -> controller
void on_click_start(GtkButton *button, gpointer user_data)
{
    stigant_solver_controller_start_clean(
        stigant_solver_get_controller(STIGANT_SOLVER(user_data)));
}

void on_click_rotate_left(GtkButton *button, gpointer user_data)
{
    stigant_solver_controller_rotate_quarter(
        stigant_solver_get_controller(STIGANT_SOLVER(user_data)), -1);
}

void on_click_rotate_right(GtkButton *button, gpointer user_data)
{
    stigant_solver_controller_rotate_quarter(
        stigant_solver_get_controller(STIGANT_SOLVER(user_data)), 1);
}

void on_dial_changed(GtkAdjustment *adjustment, gpointer user_data)
{
    stigant_solver_controller_set_angle(
        stigant_solver_get_controller(STIGANT_SOLVER(user_data)),
        gtk_adjustment_get_value(adjustment));
}

void on_click_auto(GtkButton *button, gpointer user_data)
{
    stigant_solver_controller_auto_angle(
        stigant_solver_get_controller(STIGANT_SOLVER(user_data)));
}

void on_click_continue(GtkButton *button, gpointer user_data)
{
    stigant_solver_controller_start_digitize(
        stigant_solver_get_controller(STIGANT_SOLVER(user_data)));
}

void on_click_export(GtkButton *button, gpointer user_data)
{
    StigantSolver *self = STIGANT_SOLVER(user_data);
    GtkWidget *parent = gtk_widget_get_toplevel(GTK_WIDGET(self));

    GtkWidget *dialog = gtk_file_chooser_dialog_new(
        "Exporter en PDF", GTK_IS_WINDOW(parent) ? GTK_WINDOW(parent) : NULL,
        GTK_FILE_CHOOSER_ACTION_SAVE, "Annuler", GTK_RESPONSE_CANCEL,
        "Exporter", GTK_RESPONSE_ACCEPT, NULL);
    gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(dialog),
                                                   TRUE);
    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(dialog), "grille.pdf");

    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT)
    {
        char *path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
        GList *children = gtk_container_get_children(GTK_CONTAINER(
            stigant_solver_lookup(self, "solve_work", "grid_slot")));
        GtkWidget *grid = children ? GTK_WIDGET(children->data) : NULL;

        if (!stigant_solver_controller_export_pdf(
                stigant_solver_get_controller(self), grid, path))
            stigant_solver_show_error(self, "L'export PDF a échoué");
        g_list_free(children);
        g_free(path);
    }
    gtk_widget_destroy(dialog);
}

void on_click_new_image(GtkButton *button, gpointer user_data)
{
    stigant_solver_controller_new_image(
        stigant_solver_get_controller(STIGANT_SOLVER(user_data)));
}
