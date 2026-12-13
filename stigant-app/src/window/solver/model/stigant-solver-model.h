#pragma once
#include <gtk/gtk.h>

#include "image.h"

G_BEGIN_DECLS

// Which page of the solver stack is shown
typedef enum
{
    STIGANT_SOLVER_ONBORDING,
    STIGANT_SOLVER_WORK
} StigantSolverStep;

// Where we are inside the work page
typedef enum
{
    STIGANT_SOLVER_PHASE_PREVIEW, // image loaded, waiting for "Démarrer
                                  // l'analyse"
    STIGANT_SOLVER_PHASE_ROTATE,  // user checks / edits the angle (cairo live
                                  // preview)
    STIGANT_SOLVER_PHASE_DONE     // grid shown
} StigantSolverPhase;

typedef enum
{
    STIGANT_SOLVER_STATE_IDLE,
    STIGANT_SOLVER_STATE_LOADING,
    STIGANT_SOLVER_STATE_DONE,
    STIGANT_SOLVER_STATE_ERROR
} StigantSolverState;

GType stigant_solver_step_get_type(void);
GType stigant_solver_phase_get_type(void);
GType stigant_solver_state_get_type(void);
#define STIGANT_TYPE_SOLVER_STEP (stigant_solver_step_get_type())
#define STIGANT_TYPE_SOLVER_PHASE (stigant_solver_phase_get_type())
#define STIGANT_TYPE_SOLVER_STATE (stigant_solver_state_get_type())

// One word of the list, found in the grid
typedef struct
{
    char *text;    // word read by the network in the list
    int row, col;  // first letter in the grid
    int direction; // Direction from solver.h
    int length;
} SolvedWord;

// Result of the digitization, owned by the model
typedef struct
{
    int rows;
    int columns;
    char *cells; // rows * columns letters
    SolvedWord *words;
    int nb_words;
} SolverResult;

void solver_result_free(SolverResult *result);

#define STIGANT_TYPE_SOLVER_MODEL (stigant_solver_model_get_type())
G_DECLARE_FINAL_TYPE(StigantSolverModel, stigant_solver_model, STIGANT,
                     SOLVER_MODEL, GObject)

StigantSolverModel *stigant_solver_model_new(void);

// Clears the image, angles and result
void stigant_solver_model_reset(StigantSolverModel *self);

void stigant_solver_model_set_image_path(StigantSolverModel *self,
                                         const char *image_path);
const char *stigant_solver_model_get_image_path(StigantSolverModel *self);

void stigant_solver_model_set_step(StigantSolverModel *self,
                                   StigantSolverStep step);
StigantSolverStep stigant_solver_model_get_step(StigantSolverModel *self);

void stigant_solver_model_set_phase(StigantSolverModel *self,
                                    StigantSolverPhase phase);
StigantSolverPhase stigant_solver_model_get_phase(StigantSolverModel *self);

void stigant_solver_model_set_state(StigantSolverModel *self,
                                    StigantSolverState state);
StigantSolverState stigant_solver_model_get_state(StigantSolverModel *self);

void stigant_solver_model_set_error(StigantSolverModel *self,
                                    const char *error);
const char *stigant_solver_model_get_error(StigantSolverModel *self);

// Image shown on screen (original, then black and white): the model takes a
// reference
void stigant_solver_model_set_pixbuf(StigantSolverModel *self,
                                     GdkPixbuf *pixbuf);
GdkPixbuf *stigant_solver_model_get_pixbuf(StigantSolverModel *self);

// Black and white image for the core: the model takes ownership
void stigant_solver_model_set_binary(StigantSolverModel *self, Image *binary);
const Image *stigant_solver_model_get_binary(StigantSolverModel *self);

// Rotation = quarter_turns * 90 + angle (degrees, clockwise)
void stigant_solver_model_set_angle(StigantSolverModel *self, double angle);
void stigant_solver_model_set_auto_angle(StigantSolverModel *self,
                                         double angle);
double stigant_solver_model_get_auto_angle(StigantSolverModel *self);
void stigant_solver_model_set_quarter_turns(StigantSolverModel *self,
                                            int quarter_turns);
int stigant_solver_model_get_quarter_turns(StigantSolverModel *self);
double stigant_solver_model_get_rotation(StigantSolverModel *self);

// The model takes ownership
void stigant_solver_model_set_result(StigantSolverModel *self,
                                     SolverResult *result);
SolverResult *stigant_solver_model_get_result(StigantSolverModel *self);

G_END_DECLS
