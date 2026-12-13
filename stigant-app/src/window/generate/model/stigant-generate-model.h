#pragma once
#include <gtk/gtk.h>

#include "grid-gen.h"

G_BEGIN_DECLS

typedef enum
{
    STIGANT_GENERATE_SIZE_10,
    STIGANT_GENERATE_SIZE_12,
    STIGANT_GENERATE_SIZE_15
} StigantGenerateSize;

typedef enum
{
    STIGANT_GENERATE_LEVEL_EASY,
    STIGANT_GENERATE_LEVEL_MEDIUM,
    STIGANT_GENERATE_LEVEL_HARD
} StigantGenerateLevel;

typedef enum
{
    STIGANT_GENERATE_ONBORDING,
    STIGANT_GENERATE_RESULT
} StigantGenerateStep;

typedef enum
{
    STIGANT_GENERATE_STATE_IDLE,
    STIGANT_GENERATE_STATE_LOADING,
    STIGANT_GENERATE_STATE_DONE,
    STIGANT_GENERATE_STATE_ERROR
} StigantGenerateState;

GType stigant_generate_size_get_type(void);
GType stigant_generate_level_get_type(void);
GType stigant_generate_step_get_type(void);
GType stigant_generate_state_get_type(void);
#define STIGANT_TYPE_GENERATE_SIZE (stigant_generate_size_get_type())
#define STIGANT_TYPE_GENERATE_LEVEL (stigant_generate_level_get_type())
#define STIGANT_TYPE_GENERATE_STEP (stigant_generate_step_get_type())
#define STIGANT_TYPE_GENERATE_STATE (stigant_generate_state_get_type())

#define STIGANT_TYPE_GENERATE_MODEL (stigant_generate_model_get_type())
G_DECLARE_FINAL_TYPE(StigantGenerateModel, stigant_generate_model, STIGANT,
                     GENERATE_MODEL, GObject)

StigantGenerateModel *stigant_generate_model_new(void);

void stigant_generate_model_set_title(StigantGenerateModel *self,
                                      const char *title);
void stigant_generate_model_set_level(StigantGenerateModel *self,
                                      StigantGenerateLevel level);
void stigant_generate_model_set_step(StigantGenerateModel *self,
                                     StigantGenerateStep level);
void stigant_generate_model_set_size(StigantGenerateModel *self,
                                     StigantGenerateSize size);
int stigant_generate_model_add_word(StigantGenerateModel *self,
                                    const char *word);
int stigant_generate_model_remove_word(StigantGenerateModel *self,
                                       const char *word);

StigantGenerateLevel
stigant_generate_model_get_level(StigantGenerateModel *self);
const char *stigant_generate_model_get_title(StigantGenerateModel *self);
int stigant_generate_model_get_nb_words(StigantGenerateModel *self);
char **stigant_generate_model_dup_words(StigantGenerateModel *self);
void stigant_generate_model_print_data(StigantGenerateModel *self);
StigantGenerateStep stigant_generate_model_get_step(StigantGenerateModel *self);
int stigant_generate_model_get_grid_size(StigantGenerateModel *self);
void stigant_generate_model_set_state(StigantGenerateModel *self,
                                      StigantGenerateState state);
StigantGenerateState
stigant_generate_model_get_state(StigantGenerateModel *self);
void stigant_generate_model_set_generate_grid(StigantGenerateModel *self,
                                              GeneratedGrid *generate_grid);
GeneratedGrid *
stigant_generate_model_get_generate_grid(StigantGenerateModel *self);
G_END_DECLS
