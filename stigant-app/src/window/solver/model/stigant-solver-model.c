#include "window/solver/model/stigant-solver-model.h"

#include <math.h>

G_DEFINE_ENUM_TYPE(StigantSolverStep, stigant_solver_step,
                   G_DEFINE_ENUM_VALUE(STIGANT_SOLVER_ONBORDING,
                                       "stigant_solver_onbording"),
                   G_DEFINE_ENUM_VALUE(STIGANT_SOLVER_WORK,
                                       "stigant_solver_work"))

G_DEFINE_ENUM_TYPE(StigantSolverPhase, stigant_solver_phase,
                   G_DEFINE_ENUM_VALUE(STIGANT_SOLVER_PHASE_PREVIEW,
                                       "stigant_solver_phase_preview"),
                   G_DEFINE_ENUM_VALUE(STIGANT_SOLVER_PHASE_ROTATE,
                                       "stigant_solver_phase_rotate"),
                   G_DEFINE_ENUM_VALUE(STIGANT_SOLVER_PHASE_DONE,
                                       "stigant_solver_phase_done"))

G_DEFINE_ENUM_TYPE(StigantSolverState, stigant_solver_state,
                   G_DEFINE_ENUM_VALUE(STIGANT_SOLVER_STATE_IDLE,
                                       "stigant_solver_state_idle"),
                   G_DEFINE_ENUM_VALUE(STIGANT_SOLVER_STATE_LOADING,
                                       "stigant_solver_state_loading"),
                   G_DEFINE_ENUM_VALUE(STIGANT_SOLVER_STATE_DONE,
                                       "stigant_solver_state_done"),
                   G_DEFINE_ENUM_VALUE(STIGANT_SOLVER_STATE_ERROR,
                                       "stigant_solver_state_error"))

struct _StigantSolverModel
{
    GObject parent_instance;
    char *image_path;
    StigantSolverStep step;
    StigantSolverPhase phase;
    StigantSolverState state;
    char *error;

    GdkPixbuf *pixbuf; // what the drawing area shows
    Image *binary;     // what the core works on

    double angle;
    double auto_angle;
    int quarter_turns;

    SolverResult *result;
};

enum
{
    PROP_0,
    PROP_IMAGE_PATH,
    PROP_STEP,
    PROP_PHASE,
    PROP_STATE,
    PROP_ERROR,
    PROP_PIXBUF,
    PROP_ANGLE,
    PROP_QUARTER_TURNS,
    PROP_ROTATION,
    PROP_RESULT,
    N_PROPERTIES
};
static GParamSpec *properties[N_PROPERTIES];

G_DEFINE_FINAL_TYPE(StigantSolverModel, stigant_solver_model, G_TYPE_OBJECT)

void solver_result_free(SolverResult *result)
{
    if (result == NULL)
        return;
    for (int i = 0; i < result->nb_words; i++)
        g_free(result->words[i].text);
    g_free(result->words);
    g_free(result->cells);
    g_free(result);
}

static void stigant_solver_model_finalize(GObject *object)
{
    StigantSolverModel *self = STIGANT_SOLVER_MODEL(object);

    g_free(self->image_path);
    g_free(self->error);
    g_clear_object(&self->pixbuf);
    image_free(self->binary);
    solver_result_free(self->result);
    G_OBJECT_CLASS(stigant_solver_model_parent_class)
        ->finalize(object); // let the parent free itself
}

static void stigant_solver_model_get_property(GObject *object, guint prop_id,
                                              GValue *value, GParamSpec *pspec)
{
    StigantSolverModel *self = STIGANT_SOLVER_MODEL(object);

    switch (prop_id)
    {
    case PROP_IMAGE_PATH:
        g_value_set_string(value, self->image_path);
        break;
    case PROP_STEP:
        g_value_set_enum(value, self->step);
        break;
    case PROP_PHASE:
        g_value_set_enum(value, self->phase);
        break;
    case PROP_STATE:
        g_value_set_enum(value, self->state);
        break;
    case PROP_ERROR:
        g_value_set_string(value, self->error);
        break;
    case PROP_PIXBUF:
        g_value_set_object(value, self->pixbuf);
        break;
    case PROP_ANGLE:
        g_value_set_double(value, self->angle);
        break;
    case PROP_QUARTER_TURNS:
        g_value_set_int(value, self->quarter_turns);
        break;
    case PROP_ROTATION:
        g_value_set_double(value, stigant_solver_model_get_rotation(self));
        break;
    case PROP_RESULT:
        g_value_set_pointer(value, self->result);
        break;
    default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
        break;
    }
}

static void stigant_solver_model_set_property(GObject *object, guint prop_id,
                                              const GValue *value,
                                              GParamSpec *pspec)
{
    StigantSolverModel *self = STIGANT_SOLVER_MODEL(object);

    switch (prop_id)
    {
    case PROP_IMAGE_PATH:
        stigant_solver_model_set_image_path(self, g_value_get_string(value));
        break;
    case PROP_STEP:
        stigant_solver_model_set_step(self, g_value_get_enum(value));
        break;
    case PROP_PHASE:
        stigant_solver_model_set_phase(self, g_value_get_enum(value));
        break;
    case PROP_STATE:
        stigant_solver_model_set_state(self, g_value_get_enum(value));
        break;
    case PROP_ERROR:
        stigant_solver_model_set_error(self, g_value_get_string(value));
        break;
    case PROP_PIXBUF:
        stigant_solver_model_set_pixbuf(self, g_value_get_object(value));
        break;
    case PROP_ANGLE:
        stigant_solver_model_set_angle(self, g_value_get_double(value));
        break;
    case PROP_QUARTER_TURNS:
        stigant_solver_model_set_quarter_turns(self, g_value_get_int(value));
        break;
    default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
        break;
    }
}

static void stigant_solver_model_class_init(StigantSolverModelClass *klass)
{
    GObjectClass *object_class = G_OBJECT_CLASS(klass);

    object_class->finalize = stigant_solver_model_finalize;
    object_class->get_property = stigant_solver_model_get_property;
    object_class->set_property = stigant_solver_model_set_property;

    properties[PROP_IMAGE_PATH] = g_param_spec_string(
        "image-path", NULL, NULL, NULL,
        G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

    properties[PROP_STEP] = g_param_spec_enum(
        "step", NULL, NULL, STIGANT_TYPE_SOLVER_STEP, STIGANT_SOLVER_ONBORDING,
        G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

    properties[PROP_PHASE] = g_param_spec_enum(
        "phase", NULL, NULL, STIGANT_TYPE_SOLVER_PHASE,
        STIGANT_SOLVER_PHASE_PREVIEW,
        G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

    properties[PROP_STATE] = g_param_spec_enum(
        "state", NULL, NULL, STIGANT_TYPE_SOLVER_STATE,
        STIGANT_SOLVER_STATE_IDLE,
        G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

    properties[PROP_ERROR] = g_param_spec_string(
        "error", NULL, NULL, NULL,
        G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

    properties[PROP_PIXBUF] = g_param_spec_object(
        "pixbuf", NULL, NULL, GDK_TYPE_PIXBUF,
        G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

    properties[PROP_ANGLE] = g_param_spec_double(
        "angle", NULL, NULL, -45.0, 45.0, 0.0,
        G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

    properties[PROP_QUARTER_TURNS] = g_param_spec_int(
        "quarter-turns", NULL, NULL, 0, 3, 0,
        G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

    // Read only: changes when angle or quarter-turns change
    properties[PROP_ROTATION] = g_param_spec_double(
        "rotation", NULL, NULL, -360.0, 360.0, 0.0,
        G_PARAM_READABLE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

    properties[PROP_RESULT] = g_param_spec_pointer(
        "result", NULL, NULL,
        G_PARAM_READABLE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

    g_object_class_install_properties(object_class, N_PROPERTIES, properties);
}

static void stigant_solver_model_init(StigantSolverModel *self)
{
    self->step = STIGANT_SOLVER_ONBORDING;
    self->phase = STIGANT_SOLVER_PHASE_PREVIEW;
    self->state = STIGANT_SOLVER_STATE_IDLE;
}

StigantSolverModel *stigant_solver_model_new(void)
{
    return g_object_new(STIGANT_TYPE_SOLVER_MODEL, NULL);
}

void stigant_solver_model_reset(StigantSolverModel *self)
{
    g_return_if_fail(STIGANT_IS_SOLVER_MODEL(self));

    stigant_solver_model_set_result(self, NULL);
    stigant_solver_model_set_binary(self, NULL);
    stigant_solver_model_set_pixbuf(self, NULL);
    stigant_solver_model_set_auto_angle(self, 0);
    stigant_solver_model_set_angle(self, 0);
    stigant_solver_model_set_quarter_turns(self, 0);
    stigant_solver_model_set_error(self, NULL);
    stigant_solver_model_set_state(self, STIGANT_SOLVER_STATE_IDLE);
    stigant_solver_model_set_phase(self, STIGANT_SOLVER_PHASE_PREVIEW);
}

// IMAGE PATH
void stigant_solver_model_set_image_path(StigantSolverModel *self,
                                         const char *image_path)
{
    g_return_if_fail(STIGANT_IS_SOLVER_MODEL(self));

    if (g_set_str(&self->image_path, image_path))
    {
        g_debug("Image path = %s", self->image_path);
        g_object_notify_by_pspec(G_OBJECT(self), properties[PROP_IMAGE_PATH]);
    }
}

const char *stigant_solver_model_get_image_path(StigantSolverModel *self)
{
    g_return_val_if_fail(STIGANT_IS_SOLVER_MODEL(self), NULL);
    return self->image_path;
}

// STEP
void stigant_solver_model_set_step(StigantSolverModel *self,
                                   StigantSolverStep step)
{
    g_return_if_fail(STIGANT_IS_SOLVER_MODEL(self));

    if (self->step != step)
    {
        self->step = step;
        g_object_notify_by_pspec(G_OBJECT(self), properties[PROP_STEP]);
    }
}

StigantSolverStep stigant_solver_model_get_step(StigantSolverModel *self)
{
    g_return_val_if_fail(STIGANT_IS_SOLVER_MODEL(self),
                         STIGANT_SOLVER_ONBORDING);
    return self->step;
}

// PHASE
void stigant_solver_model_set_phase(StigantSolverModel *self,
                                    StigantSolverPhase phase)
{
    g_return_if_fail(STIGANT_IS_SOLVER_MODEL(self));

    if (self->phase != phase)
    {
        self->phase = phase;
        g_object_notify_by_pspec(G_OBJECT(self), properties[PROP_PHASE]);
    }
}

StigantSolverPhase stigant_solver_model_get_phase(StigantSolverModel *self)
{
    g_return_val_if_fail(STIGANT_IS_SOLVER_MODEL(self),
                         STIGANT_SOLVER_PHASE_PREVIEW);
    return self->phase;
}

// STATE
void stigant_solver_model_set_state(StigantSolverModel *self,
                                    StigantSolverState state)
{
    g_return_if_fail(STIGANT_IS_SOLVER_MODEL(self));

    if (self->state != state)
    {
        self->state = state;
        g_object_notify_by_pspec(G_OBJECT(self), properties[PROP_STATE]);
    }
}

StigantSolverState stigant_solver_model_get_state(StigantSolverModel *self)
{
    g_return_val_if_fail(STIGANT_IS_SOLVER_MODEL(self),
                         STIGANT_SOLVER_STATE_IDLE);
    return self->state;
}

// ERROR
void stigant_solver_model_set_error(StigantSolverModel *self, const char *error)
{
    g_return_if_fail(STIGANT_IS_SOLVER_MODEL(self));

    if (g_set_str(&self->error, error))
        g_object_notify_by_pspec(G_OBJECT(self), properties[PROP_ERROR]);
}

const char *stigant_solver_model_get_error(StigantSolverModel *self)
{
    g_return_val_if_fail(STIGANT_IS_SOLVER_MODEL(self), NULL);
    return self->error;
}

// PIXBUF
void stigant_solver_model_set_pixbuf(StigantSolverModel *self,
                                     GdkPixbuf *pixbuf)
{
    g_return_if_fail(STIGANT_IS_SOLVER_MODEL(self));

    if (g_set_object(&self->pixbuf, pixbuf))
        g_object_notify_by_pspec(G_OBJECT(self), properties[PROP_PIXBUF]);
}

GdkPixbuf *stigant_solver_model_get_pixbuf(StigantSolverModel *self)
{
    g_return_val_if_fail(STIGANT_IS_SOLVER_MODEL(self), NULL);
    return self->pixbuf;
}

// BINARY (no property: only the controller reads it)
void stigant_solver_model_set_binary(StigantSolverModel *self, Image *binary)
{
    g_return_if_fail(STIGANT_IS_SOLVER_MODEL(self));

    if (self->binary == binary)
        return;
    image_free(self->binary);
    self->binary = binary;
}

const Image *stigant_solver_model_get_binary(StigantSolverModel *self)
{
    g_return_val_if_fail(STIGANT_IS_SOLVER_MODEL(self), NULL);
    return self->binary;
}

// ANGLES
void stigant_solver_model_set_angle(StigantSolverModel *self, double angle)
{
    g_return_if_fail(STIGANT_IS_SOLVER_MODEL(self));

    if (self->angle == angle)
        return;

    self->angle = angle;
    g_object_notify_by_pspec(G_OBJECT(self), properties[PROP_ANGLE]);
    g_object_notify_by_pspec(G_OBJECT(self), properties[PROP_ROTATION]);
}

void stigant_solver_model_set_auto_angle(StigantSolverModel *self, double angle)
{
    g_return_if_fail(STIGANT_IS_SOLVER_MODEL(self));
    self->auto_angle = angle;
}

double stigant_solver_model_get_auto_angle(StigantSolverModel *self)
{
    g_return_val_if_fail(STIGANT_IS_SOLVER_MODEL(self), 0);
    return self->auto_angle;
}

void stigant_solver_model_set_quarter_turns(StigantSolverModel *self,
                                            int quarter_turns)
{
    g_return_if_fail(STIGANT_IS_SOLVER_MODEL(self));

    quarter_turns = (quarter_turns + 4) % 4;
    if (self->quarter_turns == quarter_turns)
        return;

    self->quarter_turns = quarter_turns;
    g_object_notify_by_pspec(G_OBJECT(self), properties[PROP_QUARTER_TURNS]);
    g_object_notify_by_pspec(G_OBJECT(self), properties[PROP_ROTATION]);
}

int stigant_solver_model_get_quarter_turns(StigantSolverModel *self)
{
    g_return_val_if_fail(STIGANT_IS_SOLVER_MODEL(self), 0);
    return self->quarter_turns;
}

// Total rotation in degrees, clockwise, in -180..180
double stigant_solver_model_get_rotation(StigantSolverModel *self)
{
    g_return_val_if_fail(STIGANT_IS_SOLVER_MODEL(self), 0);

    double rotation = self->quarter_turns * 90.0 + self->angle;
    return rotation;
}

// RESULT
void stigant_solver_model_set_result(StigantSolverModel *self,
                                     SolverResult *result)
{
    g_return_if_fail(STIGANT_IS_SOLVER_MODEL(self));

    if (self->result == result)
        return;
    solver_result_free(self->result);
    self->result = result;
    g_object_notify_by_pspec(G_OBJECT(self), properties[PROP_RESULT]);
}

SolverResult *stigant_solver_model_get_result(StigantSolverModel *self)
{
    g_return_val_if_fail(STIGANT_IS_SOLVER_MODEL(self), NULL);
    return self->result;
}
