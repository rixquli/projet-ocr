#include "window/solver/controller/stigant-solver-controller.h"
#include "window/solver/model/stigant-solver-model.h"
#include "core-bridge/stigant-image-bridge.h"

#include "image.h"
#include "preprocessing.h"
#include "segment.h"
#include "ocr.h"
#include "solver.h"
#include "export-pdf.h"

#include <stdlib.h>

struct _StigantSolverController
{
    GObject parent_instance;
    StigantSolverModel *model;
};

G_DEFINE_FINAL_TYPE(StigantSolverController, stigant_solver_controller,
                    G_TYPE_OBJECT)

static void stigant_solver_controller_finalize(GObject *object)
{
    StigantSolverController *self = STIGANT_SOLVER_CONTROLLER(object);
    g_clear_object(&self->model);
    G_OBJECT_CLASS(stigant_solver_controller_parent_class)
        ->finalize(object); // let the parent free itself
}

static void
stigant_solver_controller_class_init(StigantSolverControllerClass *klass)
{
    G_OBJECT_CLASS(klass)->finalize = stigant_solver_controller_finalize;
}

static void stigant_solver_controller_init(StigantSolverController *self)
{
}

StigantSolverController *
stigant_solver_controller_new(StigantSolverModel *model)
{
    StigantSolverController *self =
        g_object_new(STIGANT_TYPE_SOLVER_CONTROLLER, NULL);
    self->model = g_object_ref(model); // the controller keeps its own reference
    return self;
}

static gboolean is_loading(StigantSolverController *self)
{
    return stigant_solver_model_get_state(self->model) ==
           STIGANT_SOLVER_STATE_LOADING;
}

static void start_loading(StigantSolverController *self)
{
    stigant_solver_model_set_error(self->model, NULL);
    stigant_solver_model_set_state(self->model, STIGANT_SOLVER_STATE_LOADING);
}

static void fail(StigantSolverController *self, GError *error)
{
    stigant_solver_model_set_error(self->model,
                                   error ? error->message : "Erreur inconnue");
    stigant_solver_model_set_state(self->model, STIGANT_SOLVER_STATE_ERROR);
}

// LOADING

static void load_thread(GTask *task, gpointer source_object, gpointer task_data,
                        GCancellable *cancellable)
{
    GError *error = NULL;
    GdkPixbuf *loaded = gdk_pixbuf_new_from_file(task_data, &error);
    if (loaded == NULL)
    {
        g_task_return_new_error(task, G_IO_ERROR, G_IO_ERROR_FAILED,
                                "Impossible d'ouvrir l'image : %s",
                                error->message);
        g_error_free(error);
        return;
    }

    g_task_return_pointer(task, loaded, g_object_unref);
}

static void on_load_done(GObject *source_object, GAsyncResult *result,
                         gpointer user_data)
{
    StigantSolverController *self = STIGANT_SOLVER_CONTROLLER(source_object);
    GError *error = NULL;

    GdkPixbuf *pixbuf = g_task_propagate_pointer(G_TASK(result), &error);
    if (pixbuf == NULL)
    {
        fail(self, error);
        g_error_free(error);
        return;
    }

    stigant_solver_model_reset(self->model);
    stigant_solver_model_set_image_path(self->model,
                                        g_task_get_task_data(G_TASK(result)));
    stigant_solver_model_set_pixbuf(self->model, pixbuf);
    stigant_solver_model_set_step(self->model, STIGANT_SOLVER_WORK);
    g_object_unref(pixbuf);
}

void stigant_solver_controller_load_image(StigantSolverController *self,
                                          const char *path)
{
    g_return_if_fail(STIGANT_IS_SOLVER_CONTROLLER(self));

    if (path == NULL || is_loading(self))
        return;

    start_loading(self);

    GTask *task = g_task_new(self, NULL, on_load_done, NULL);
    g_task_set_task_data(task, g_strdup(path), g_free);
    g_task_run_in_thread(task, load_thread);
    g_object_unref(task);
}

void stigant_solver_controller_upload_image(StigantSolverController *self)
{
    GtkWidget *image_chooser = gtk_file_chooser_dialog_new(
        "Ouvrir une image", NULL, GTK_FILE_CHOOSER_ACTION_OPEN, "_Annuler",
        GTK_RESPONSE_CANCEL, "_Ouvrir", GTK_RESPONSE_ACCEPT, NULL);

    GtkFileFilter *filter = gtk_file_filter_new();
    gtk_file_filter_set_name(filter, "Images");
    gtk_file_filter_add_pixbuf_formats(filter);
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(image_chooser), filter);

    gint res = gtk_dialog_run(GTK_DIALOG(image_chooser));
    if (res == GTK_RESPONSE_ACCEPT)
    {
        char *filename =
            gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(image_chooser));
        stigant_solver_controller_load_image(self, filename);
        g_free(filename);
    }
    gtk_widget_destroy(image_chooser);
}

void stigant_solver_controller_load_example(StigantSolverController *self)
{
    stigant_solver_controller_load_image(
        self, "../data/test_images/level_1_image_1.png");
}

// CLEANING + BLACK AND WHITE (+ auto angle)

typedef struct
{
    Image *gray;
    GdkPixbuf *preview;
    double skew;
} CleanResult;

static void clean_result_free(gpointer data)
{
    CleanResult *res = data;
    image_free(res->gray);
    g_clear_object(&res->preview);
    g_free(res);
}

static void clean_thread(GTask *task, gpointer source_object,
                         gpointer task_data, GCancellable *cancellable)
{
    // Contrast + black and white + small specks removed
    Image *gray = stigant_image_from_pixbuf(task_data);
    if (gray == NULL)
    {
        g_task_return_new_error(task, G_IO_ERROR, G_IO_ERROR_FAILED,
                                "Format d'image non pris en charge");
        return;
    }

    PreprocessOptions options = {BINARIZE_SAUVOLA, 0, 0, 0.0, 0, 0};
    Image *binary = preprocess(gray, &options, NULL, NULL);
    if (binary == NULL)
    {
        image_free(gray);
        g_task_return_new_error(task, G_IO_ERROR, G_IO_ERROR_FAILED,
                                "Le nettoyage de l'image a échoué");
        return;
    }

    // Orientation from the letters (works without grid lines),
    // the dark lines of the grid only when there are too few letters
    double skew = 0;
    int found = image_find_letter_skew(binary, &skew, NULL);
    if (found < 0)
    {
        image_free(gray);
        image_free(binary);
        g_task_return_new_error(task, G_IO_ERROR, G_IO_ERROR_FAILED,
                                "Le calcul de l'angle automatique a échoué");
        return;
    }
    if (found == 0)
        skew = image_find_skew(binary);

    CleanResult *res = g_new0(CleanResult, 1);
    res->gray = gray;
    res->skew = skew;
    res->preview = stigant_image_to_pixbuf(binary);
    image_free(binary);

    g_task_return_pointer(task, res, clean_result_free);
}

static void on_clean_done(GObject *source_object, GAsyncResult *result,
                          gpointer user_data)
{
    StigantSolverController *self = STIGANT_SOLVER_CONTROLLER(source_object);
    GError *error = NULL;

    CleanResult *res = g_task_propagate_pointer(G_TASK(result), &error);
    if (res == NULL)
    {
        fail(self, error);
        g_error_free(error);
        return;
    }

    // The model takes the gray image, the result struct gives it away
    stigant_solver_model_set_gray(self->model, res->gray);
    res->gray = NULL;

    stigant_solver_model_set_pixbuf(self->model, res->preview);
    stigant_solver_model_set_auto_angle(self->model, res->skew);
    stigant_solver_model_set_quarter_turns(self->model, 0);
    stigant_solver_model_set_angle(self->model, res->skew);
    stigant_solver_model_set_state(self->model, STIGANT_SOLVER_STATE_DONE);
    stigant_solver_model_set_phase(self->model, STIGANT_SOLVER_PHASE_ROTATE);

    clean_result_free(res);
}

void stigant_solver_controller_start_clean(StigantSolverController *self)
{
    g_return_if_fail(STIGANT_IS_SOLVER_CONTROLLER(self));

    GdkPixbuf *source = stigant_solver_model_get_pixbuf(self->model);
    if (source == NULL || is_loading(self))
        return;

    start_loading(self);

    GTask *task = g_task_new(self, NULL, on_clean_done, NULL);
    g_task_set_task_data(task, g_object_ref(source), g_object_unref);
    g_task_run_in_thread(task, clean_thread);
    g_object_unref(task);
}

// ROTATION (the preview is drawn live by cairo in the view)

void stigant_solver_controller_rotate_quarter(StigantSolverController *self,
                                              int delta)
{
    int turns = stigant_solver_model_get_quarter_turns(self->model);
    stigant_solver_model_set_quarter_turns(self->model, turns + delta);
}

void stigant_solver_controller_set_angle(StigantSolverController *self,
                                         double angle)
{
    stigant_solver_model_set_angle(self->model, angle);
}

void stigant_solver_controller_auto_angle(StigantSolverController *self)
{
    stigant_solver_model_set_quarter_turns(self->model, 0);
    stigant_solver_model_set_angle(
        self->model, stigant_solver_model_get_auto_angle(self->model));
}

// DIGITIZATION
typedef struct
{
    Image *gray;
    double rotation;
} DigitizeTaskData;

static void digitize_task_data_free(gpointer data)
{
    DigitizeTaskData *task_data = data;
    image_free(task_data->gray);
    g_free(task_data);
}

static void solver_result_destroy(gpointer data)
{
    solver_result_free(data);
}

// 28x28 letter (white paper, black ink) -> probabilities of each letter.
// The network was trained on black paper and white ink: invert.
static void read_letter(const Image *letter, float probas[OUTPUT_DIM])
{
    float input[INPUT_DIM];
    for (int i = 0; i < INPUT_DIM; i++)
        input[i] = (255 - letter->pixels[i]) / 255.0f;
    infer_img(input, probas);
}

static char best_letter(const float probas[OUTPUT_DIM])
{
    int best = 0;
    for (int i = 1; i < OUTPUT_DIM; i++)
        if (probas[i] > probas[best])
            best = i;
    return (char)('A' + best);
}

static void digitize_thread(GTask *task, gpointer source_object,
                            gpointer task_data, GCancellable *cancellable)
{
    DigitizeTaskData *data = task_data;

    // Straighten the gray image with the angle chosen by the user, then black
    // and white: rotating black and white pixels breaks thin letters
    PreprocessOptions options = {BINARIZE_SAUVOLA, 0, 0, data->rotation, 0, 0};
    Image *rotated = preprocess(data->gray, &options, NULL, NULL);
    if (rotated == NULL)
    {
        g_task_return_new_error(task, G_IO_ERROR, G_IO_ERROR_FAILED,
                                "Le redressement a échoué");
        return;
    }

    // Find the grid: first with its border lines. If it has none, look for
    // the rows of letters that all start and end at the same place.
    LetterGrid *letters = segment_grid(rotated);
    Rect area;
    const char *error = NULL;
    if (letters == NULL && !segment_grid_box(rotated, &area))
        error =
            "Grille introuvable : ni bordures ni lignes de lettres alignées. "
            "Vérifiez l'angle de l'image";
    else if (letters == NULL &&
             (letters = segment_grid_letters(rotated, area)) == NULL)
        error = "Grille sans bordures trouvée, mais ses lettres n'ont pas pu "
                "être rangées en lignes et colonnes";
    if (error != NULL)
    {
        image_free(rotated);
        g_task_return_new_error(task, G_IO_ERROR, G_IO_ERROR_FAILED, "%s",
                                error);
        return;
    }

    // Word list outside the grid, even without grid lines
    WordList *list = segment_words(rotated, letters->area);
    image_free(rotated);
    if (list == NULL)
    {
        letter_grid_free(letters);
        g_task_return_new_error(task, G_IO_ERROR, G_IO_ERROR_FAILED,
                                "Le découpage de la liste de mots a échoué");
        return;
    }
    if (list->count == 0)
    {
        word_list_free(list);
        letter_grid_free(letters);
        g_task_return_new_error(task, G_IO_ERROR, G_IO_ERROR_FAILED,
                                "Liste de mots introuvable autour de la grille "
                                "(mots d'au moins 2 lettres attendus)");
        return;
    }

    // Neural network on every letter
    init_ocr(WEIGHTS_FILE);

    // Init data structure
    int rows = letters->rows;
    int columns = letters->columns;
    Grid grid;
    grid.height = rows;
    grid.width = columns;
    grid.grille = malloc((size_t)rows * columns * sizeof(*grid.grille));

    SolverResult *res = g_new0(SolverResult, 1);
    res->rows = rows;
    res->columns = columns;
    res->cells = g_malloc((size_t)rows * columns);
    res->words = g_new0(SolvedWord, list->count);

    for (int r = 0; r < rows; r++)
        for (int c = 0; c < columns; c++)
        {
            read_letter(letters->letters[r][c], grid.grille[r * columns + c]);
            res->cells[r * columns + c] =
                best_letter(grid.grille[r * columns + c]);
        }
    letter_grid_free(letters);

    // Find each word in the grid
    int longest = MAX(rows, columns);
    for (int i = 0; i < list->count; i++)
    {
        ListWord *word = &list->words[i];
        // Longer than the grid cannot fit anywhere
        if (word->length > longest)
            continue;

        float(*probas)[OUTPUT_DIM] = g_malloc_n(word->length, sizeof(*probas));
        for (int j = 0; j < word->length; j++)
            read_letter(word->letters[j], probas[j]);

        Solution *solution = get_solution(&grid, probas, word->length);
        SolvedWord *solved = &res->words[res->nb_words++];
        solved->text = solution->word;
        solved->row = solution->x;
        solved->col = solution->y;
        solved->direction = solution->direction;
        solved->length = word->length;

        free(solution);
        g_free(probas);
    }
    word_list_free(list);
    freeGrid(&grid);

    g_task_return_pointer(task, res, solver_result_destroy);
}

static void on_digitize_done(GObject *source_object, GAsyncResult *result,
                             gpointer user_data)
{
    StigantSolverController *self = STIGANT_SOLVER_CONTROLLER(source_object);
    GError *error = NULL;

    SolverResult *res = g_task_propagate_pointer(G_TASK(result), &error);
    if (res == NULL)
    {
        fail(self, error);
        g_error_free(error);
        return;
    }

    stigant_solver_model_set_result(self->model, res);
    stigant_solver_model_set_state(self->model, STIGANT_SOLVER_STATE_DONE);
    stigant_solver_model_set_phase(self->model, STIGANT_SOLVER_PHASE_DONE);
}

void stigant_solver_controller_start_digitize(StigantSolverController *self)
{
    g_return_if_fail(STIGANT_IS_SOLVER_CONTROLLER(self));

    const Image *gray = stigant_solver_model_get_gray(self->model);
    if (gray == NULL || is_loading(self))
        return;

    DigitizeTaskData *data = g_new0(DigitizeTaskData, 1);
    data->gray = image_clone(gray);
    data->rotation = stigant_solver_model_get_rotation(self->model);
    if (data->gray == NULL)
    {
        digitize_task_data_free(data);
        return;
    }

    start_loading(self);

    GTask *task = g_task_new(self, NULL, on_digitize_done, NULL);
    g_task_set_task_data(task, data, digitize_task_data_free);
    g_task_run_in_thread(task, digitize_thread);
    g_object_unref(task);
}

// RESULT

typedef struct
{
    PdfExport *export;
    char *path;
} ExportTaskData;

static void export_task_data_free(gpointer data)
{
    ExportTaskData *task_data = data;
    pdf_export_free(task_data->export);
    g_free(task_data->path);
    free(task_data);
}

static void export_pdf_thread(GTask *task, gpointer source_object,
                              gpointer task_data, GCancellable *cancellable)
{
    ExportTaskData *data = task_data;
    g_task_return_boolean(task, pdf_export_write(data->export, data->path));
}

static void on_export_pdf_done(GObject *source_object, GAsyncResult *result,
                               gpointer user_data)
{
    StigantSolverController *self = STIGANT_SOLVER_CONTROLLER(source_object);
    if (!g_task_propagate_boolean(G_TASK(result), NULL))
        stigant_solver_model_set_error(self->model, "L'export PDF a échoué");
}

int stigant_solver_controller_export_pdf(StigantSolverController *self,
                                         GtkWidget *grid, const char *path)
{
    SolverResult *res = stigant_solver_model_get_result(self->model);
    if (res == NULL || grid == NULL)
        return 0;

    char **words = calloc(res->nb_words + 1, sizeof(char *));
    for (int i = 0; i < res->nb_words; i++)
        words[i] = res->words[i].text;

    ExportTaskData *data = calloc(1, sizeof(ExportTaskData));
    data->export =
        pdf_export_prepare(grid, "Grille résolue", words, res->nb_words);
    data->path = g_strdup(path);
    free(words);

    GTask *task = g_task_new(self, NULL, on_export_pdf_done, NULL);
    g_task_set_task_data(task, data, export_task_data_free);
    g_task_run_in_thread(task, export_pdf_thread);
    g_object_unref(task);

    return 1;
}

void stigant_solver_controller_new_image(StigantSolverController *self)
{
    if (is_loading(self))
        return;
    stigant_solver_model_reset(self->model);
    stigant_solver_model_set_image_path(self->model, NULL);
    stigant_solver_model_set_step(self->model, STIGANT_SOLVER_ONBORDING);
}
