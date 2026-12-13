#include "window/generate/model/stigant-generate-model.h"
#include "linked-list.h"

#include <stdlib.h>

G_DEFINE_ENUM_TYPE(
    StigantGenerateSize, stigant_generate_size,
    G_DEFINE_ENUM_VALUE(STIGANT_GENERATE_SIZE_10, "stigant_generate_size_10"),
    G_DEFINE_ENUM_VALUE(STIGANT_GENERATE_SIZE_12, "stigant_generate_size_12"),
    G_DEFINE_ENUM_VALUE(STIGANT_GENERATE_SIZE_15, "stigant_generate_size_15"))

G_DEFINE_ENUM_TYPE(StigantGenerateLevel, stigant_generate_level,
                   G_DEFINE_ENUM_VALUE(STIGANT_GENERATE_LEVEL_EASY,
                                       "stigant_generate_level_easy"),
                   G_DEFINE_ENUM_VALUE(STIGANT_GENERATE_LEVEL_MEDIUM,
                                       "stigant_generate_level_medium"),
                   G_DEFINE_ENUM_VALUE(STIGANT_GENERATE_LEVEL_HARD,
                                       "stigant_generate_level_hard"))

G_DEFINE_ENUM_TYPE(StigantGenerateStep, stigant_generate_step,
                   G_DEFINE_ENUM_VALUE(STIGANT_GENERATE_ONBORDING,
                                       "stigant_generate_onbording"),
                   G_DEFINE_ENUM_VALUE(STIGANT_GENERATE_RESULT,
                                       "stigant_generate_result"))

G_DEFINE_ENUM_TYPE(StigantGenerateState, stigant_generate_state,
                   G_DEFINE_ENUM_VALUE(STIGANT_GENERATE_STATE_IDLE,
                                       "stigant_generate_state_idle"),
                   G_DEFINE_ENUM_VALUE(STIGANT_GENERATE_STATE_LOADING,
                                       "stigant_generate_state_loading"),
                   G_DEFINE_ENUM_VALUE(STIGANT_GENERATE_STATE_DONE,
                                       "stigant_generate_state_done"),
                   G_DEFINE_ENUM_VALUE(STIGANT_GENERATE_STATE_ERROR,
                                       "stigant_generate_state_error"))

struct _StigantGenerateModel
{
    GObject parent_instance;
    StigantGenerateStep step;
    StigantGenerateState state;
    char *title;
    StigantGenerateSize size;
    StigantGenerateLevel level;
    LinkedList *words;
    int nb_word;
    int max_words;

    GeneratedGrid
        *generate_grid; // grid + placed words (solutions), owned by the model
};

enum
{
    PROP_0,
    PROP_STEP,
    PROP_STATE,
    PROP_GENERATE_GRID,
    PROP_TITLE,
    PROP_SIZE,
    PROP_LEVEL,
    PROP_WORDS,
    PROP_NB_WORDS,
    PROP_REMAINING_WORDS,
    N_PROPERTIES
};
static GParamSpec *properties[N_PROPERTIES];

G_DEFINE_FINAL_TYPE(StigantGenerateModel, stigant_generate_model, G_TYPE_OBJECT)

static void generated_grid_free(GeneratedGrid *generated)
{
    if (generated == NULL)
        return;
    freeGeneratedGrid(generated);
    free(generated);
}

static void stigant_generate_model_finalize(GObject *object)
{
    StigantGenerateModel *self = STIGANT_GENERATE_MODEL(object);

    g_free(self->title);
    generated_grid_free(self->generate_grid);
    linked_list_free(self->words);

    G_OBJECT_CLASS(stigant_generate_model_parent_class)
        ->finalize(object); // let the parent free itself
}

static void stigant_generate_model_get_property(GObject *object, guint prop_id,
                                                GValue *value,
                                                GParamSpec *pspec)
{
    StigantGenerateModel *self = STIGANT_GENERATE_MODEL(object);

    switch (prop_id)
    {
    case PROP_TITLE:
        g_value_set_string(value, self->title);
        break;

    case PROP_GENERATE_GRID:
        g_value_set_pointer(value, self->generate_grid);
        break;

    case PROP_STEP:
        g_value_set_enum(value, self->step);
        break;

    case PROP_STATE:
        g_value_set_enum(value, self->state);
        break;

    case PROP_SIZE:
        g_value_set_enum(value, self->size);
        break;

    case PROP_LEVEL:
        g_value_set_enum(value, self->level);
        break;

    case PROP_WORDS:
        g_value_take_boxed(value, stigant_generate_model_dup_words(self));
        break;

    case PROP_NB_WORDS:
        g_value_set_int(value, self->nb_word);
        break;

    case PROP_REMAINING_WORDS:
        g_value_set_int(value, self->max_words - self->nb_word);
        break;

    default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
        break;
    }
}

static void stigant_generate_model_set_property(GObject *object, guint prop_id,
                                                const GValue *value,
                                                GParamSpec *pspec)
{
    StigantGenerateModel *self = STIGANT_GENERATE_MODEL(object);

    switch (prop_id)
    {
    case PROP_TITLE:
        stigant_generate_model_set_title(self, g_value_get_string(value));
        break;

    case PROP_STEP:
        stigant_generate_model_set_step(self, g_value_get_enum(value));
        break;

    case PROP_STATE:
        stigant_generate_model_set_state(self, g_value_get_enum(value));
        break;

    case PROP_SIZE:
        stigant_generate_model_set_size(self, g_value_get_enum(value));
        break;

    case PROP_LEVEL:
        stigant_generate_model_set_level(self, g_value_get_enum(value));
        break;

    default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
        break;
    }
}

static void stigant_generate_model_class_init(StigantGenerateModelClass *klass)
{
    GObjectClass *object_class = G_OBJECT_CLASS(klass);

    object_class->finalize = stigant_generate_model_finalize;
    object_class->get_property = stigant_generate_model_get_property;
    object_class->set_property = stigant_generate_model_set_property;

    properties[PROP_STEP] = g_param_spec_enum(
        "step", NULL, NULL, STIGANT_TYPE_GENERATE_STEP,
        STIGANT_GENERATE_ONBORDING,
        G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

    properties[PROP_STATE] = g_param_spec_enum(
        "state", NULL, NULL, STIGANT_TYPE_GENERATE_STATE,
        STIGANT_GENERATE_STATE_IDLE,
        G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

    properties[PROP_TITLE] = g_param_spec_string(
        "title", NULL, NULL, "Mon mot Caché",
        G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

    properties[PROP_GENERATE_GRID] = g_param_spec_pointer(
        "generate-grid", NULL, NULL,
        G_PARAM_READABLE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

    properties[PROP_SIZE] = g_param_spec_enum(
        "size", NULL, NULL, STIGANT_TYPE_GENERATE_SIZE,
        STIGANT_GENERATE_SIZE_12,
        G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

    properties[PROP_LEVEL] = g_param_spec_enum(
        "level", NULL, NULL, STIGANT_TYPE_GENERATE_LEVEL,
        STIGANT_GENERATE_LEVEL_MEDIUM,
        G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

    properties[PROP_WORDS] =
        g_param_spec_boxed("words", NULL, NULL, G_TYPE_STRV,
                           G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

    properties[PROP_REMAINING_WORDS] =
        g_param_spec_int("remaining-words", NULL, NULL, 0, G_MAXINT, 10,
                         G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

    properties[PROP_NB_WORDS] =
        g_param_spec_int("nb-words", NULL, NULL, 0, G_MAXINT, 0,
                         G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

    g_object_class_install_properties(object_class, N_PROPERTIES, properties);
}

static void stigant_generate_model_init(StigantGenerateModel *self)
{
    self->title = g_strdup("Mon mot Caché");
    self->size = STIGANT_GENERATE_SIZE_12;
    self->level = STIGANT_GENERATE_LEVEL_MEDIUM;
    self->max_words = 10;
    self->nb_word = 0;
    self->words = linked_list_new((size_t)self->max_words);
}

// Takes ownership of generate_grid (the previous one is freed)
void stigant_generate_model_set_generate_grid(StigantGenerateModel *self,
                                              GeneratedGrid *generate_grid)
{
    g_return_if_fail(STIGANT_IS_GENERATE_MODEL(self));

    if (self->generate_grid == generate_grid)
        return;

    generated_grid_free(self->generate_grid);
    self->generate_grid = generate_grid;
    g_object_notify_by_pspec(G_OBJECT(self), properties[PROP_GENERATE_GRID]);
}

void stigant_generate_model_set_title(StigantGenerateModel *self,
                                      const char *title)
{
    g_return_if_fail(STIGANT_IS_GENERATE_MODEL(self));

    if (g_set_str(&self->title, title))
    {
        g_debug("title = %s", self->title);
        g_object_notify_by_pspec(G_OBJECT(self), properties[PROP_TITLE]);
    }
}

void stigant_generate_model_set_step(StigantGenerateModel *self,
                                     StigantGenerateStep step)
{
    g_return_if_fail(STIGANT_IS_GENERATE_MODEL(self));
    if (self->step == step)
    {
        return;
    }
    self->step = step;
    g_debug("size = %d", self->step);
    g_object_notify_by_pspec(G_OBJECT(self), properties[PROP_STEP]);
}

void stigant_generate_model_set_state(StigantGenerateModel *self,
                                      StigantGenerateState state)
{
    g_return_if_fail(STIGANT_IS_GENERATE_MODEL(self));

    if (self->state == state)
        return;

    self->state = state;
    g_debug("state = %d", self->state);
    g_object_notify_by_pspec(G_OBJECT(self), properties[PROP_STATE]);
}

StigantGenerateState
stigant_generate_model_get_state(StigantGenerateModel *self)
{
    g_return_val_if_fail(STIGANT_IS_GENERATE_MODEL(self),
                         STIGANT_GENERATE_STATE_IDLE);
    return self->state;
}

void stigant_generate_model_set_level(StigantGenerateModel *self,
                                      StigantGenerateLevel level)
{
    g_return_if_fail(STIGANT_IS_GENERATE_MODEL(self));
    g_return_if_fail(level >= STIGANT_GENERATE_LEVEL_EASY &&
                     level <= STIGANT_GENERATE_LEVEL_HARD);

    if (self->level == level)
        return;

    self->level = level;
    g_debug("level = %d", self->level);
    g_object_notify_by_pspec(G_OBJECT(self), properties[PROP_LEVEL]);
}

void stigant_generate_model_set_size(StigantGenerateModel *self,
                                     StigantGenerateSize size)
{
    g_return_if_fail(STIGANT_IS_GENERATE_MODEL(self));
    g_return_if_fail(size >= STIGANT_GENERATE_SIZE_10 &&
                     size <= STIGANT_GENERATE_SIZE_15);

    if (self->size == size)
        return;

    self->size = size;
    g_debug("size = %d", self->size);
    g_object_notify_by_pspec(G_OBJECT(self), properties[PROP_SIZE]);
}

static void stigant_generate_model_notify_words(StigantGenerateModel *self)
{
    g_object_freeze_notify(G_OBJECT(self));
    g_object_notify_by_pspec(G_OBJECT(self), properties[PROP_WORDS]);
    g_object_notify_by_pspec(G_OBJECT(self), properties[PROP_NB_WORDS]);
    g_object_notify_by_pspec(G_OBJECT(self), properties[PROP_REMAINING_WORDS]);
    g_object_thaw_notify(G_OBJECT(self));
}

int stigant_generate_model_add_word(StigantGenerateModel *self,
                                    const char *word)
{
    g_return_val_if_fail(STIGANT_IS_GENERATE_MODEL(self), 0);

    if (linked_list_add_last(self->words, word) == 1)
    {
        self->nb_word++;
        stigant_generate_model_notify_words(self);
        return 1;
    }
    return 0;
}

int stigant_generate_model_remove_word(StigantGenerateModel *self,
                                       const char *word)
{
    g_return_val_if_fail(STIGANT_IS_GENERATE_MODEL(self), 0);

    if (linked_list_remove(self->words, word) == 1)
    {
        self->nb_word--;
        stigant_generate_model_notify_words(self);
        return 1;
    }
    return 0;
}

StigantGenerateLevel
stigant_generate_model_get_level(StigantGenerateModel *self)
{
    g_return_val_if_fail(STIGANT_IS_GENERATE_MODEL(self),
                         STIGANT_GENERATE_LEVEL_MEDIUM);
    return self->level;
}

StigantGenerateStep stigant_generate_model_get_step(StigantGenerateModel *self)
{
    g_return_val_if_fail(STIGANT_IS_GENERATE_MODEL(self),
                         STIGANT_GENERATE_ONBORDING);
    return self->step;
}

GeneratedGrid *
stigant_generate_model_get_generate_grid(StigantGenerateModel *self)
{
    g_return_val_if_fail(STIGANT_IS_GENERATE_MODEL(self), NULL);
    return self->generate_grid;
}

int stigant_generate_model_get_nb_words(StigantGenerateModel *self)
{
    g_return_val_if_fail(STIGANT_IS_GENERATE_MODEL(self), 0);
    return self->nb_word;
}

char **stigant_generate_model_dup_words(StigantGenerateModel *self)
{
    g_return_val_if_fail(STIGANT_IS_GENERATE_MODEL(self), NULL);

    GStrvBuilder *builder = g_strv_builder_new();
    for (LinkedListNode *node = self->words ? self->words->head : NULL; node;
         node = node->next)
        g_strv_builder_add(builder, node->data);

    char **words = g_strv_builder_end(builder);
    g_strv_builder_unref(builder);
    return words;
}

int stigant_generate_model_get_grid_size(StigantGenerateModel *self)
{
    g_return_val_if_fail(STIGANT_IS_GENERATE_MODEL(self), 12);

    switch (self->size)
    {
    case STIGANT_GENERATE_SIZE_10:
        return 10;
    case STIGANT_GENERATE_SIZE_12:
        return 12;
    case STIGANT_GENERATE_SIZE_15:
        return 15;
    default:
        return 12;
    }
}

void stigant_generate_model_print_data(StigantGenerateModel *self)
{
    g_print("Niveau : %d\n", self->level);
    g_print("Size : %d\n", self->size);
    g_print("Titre : %s\n", self->title);
    g_print("Words : ");
    linked_list_print(self->words);
}

StigantGenerateModel *stigant_generate_model_new(void)
{
    return g_object_new(STIGANT_TYPE_GENERATE_MODEL, NULL);
}

const char *stigant_generate_model_get_title(StigantGenerateModel *self)
{
    return self->title;
}
