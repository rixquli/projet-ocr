#include "window/generate/controller/stigant-generate-controller.h"
#include "window/generate/model/stigant-generate-model.h"

#include <stdlib.h>



struct _StigantGenerateController
{
  GObject               parent_instance;
  StigantGenerateModel *model;
};

G_DEFINE_FINAL_TYPE(StigantGenerateController, stigant_generate_controller, G_TYPE_OBJECT)

static void
stigant_generate_controller_finalize(GObject *object)
{
  StigantGenerateController *self = STIGANT_GENERATE_CONTROLLER(object);
  g_clear_object(&self->model);
  G_OBJECT_CLASS(stigant_generate_controller_parent_class)->finalize(object); // let the parent free itself
}

static void
stigant_generate_controller_class_init(StigantGenerateControllerClass *klass)
{
  G_OBJECT_CLASS(klass)->finalize = stigant_generate_controller_finalize;
}

static void
stigant_generate_controller_init(StigantGenerateController *self)
{
}

void stigant_generate_controller_update_title(StigantGenerateController *self,const char *title){
    stigant_generate_model_set_title(self->model,title);
}

void stigant_generate_controller_update_level(StigantGenerateController *self,int level){
    stigant_generate_model_set_level(self->model,level);
}

void stigant_generate_controller_update_size(StigantGenerateController *self,int size){
    stigant_generate_model_set_size(self->model,size);
}

int stigant_generate_controller_add_word(StigantGenerateController *self,const char* word){
    return stigant_generate_model_add_word(self->model,word);
}

void stigant_generate_controller_remove_word(StigantGenerateController *self,const char* word){
    stigant_generate_model_remove_word(self->model,word);
}

typedef struct
{
  int             size;
  GridDifficulty  difficulty;
  char          **words;
  int             nb_words;
} GenerateTaskData;

static void
generate_task_data_free(gpointer data)
{
  GenerateTaskData *task_data = data;
  g_strfreev(task_data->words);
  g_free(task_data);
}

// Only used if the task result is never handed to the model
static void
generated_grid_free(gpointer data)
{
  freeGeneratedGrid(data);
  free(data);
}

static GridDifficulty
level_to_grid_difficulty(StigantGenerateLevel level)
{
  switch (level)
    {
    case STIGANT_GENERATE_LEVEL_EASY: return GridEasy;
    case STIGANT_GENERATE_LEVEL_HARD: return GridHard;
    default:                          return GridNormal;
    }
}

static void
generate_grid_thread(GTask *task, gpointer source_object, gpointer task_data, GCancellable *cancellable)
{
  GenerateTaskData *data = task_data;

  GeneratedGrid *generated = genGrid((GridSize)data->size, data->words, data->nb_words, data->difficulty);
  if (generated == NULL)
    {
      g_task_return_pointer(task, NULL, NULL);
      return;
    }

  g_task_return_pointer(task, generated, generated_grid_free);
}

// Back on the main thread
static void
on_generate_grid_done(GObject *source_object, GAsyncResult *result, gpointer user_data)
{
  StigantGenerateController *self = STIGANT_GENERATE_CONTROLLER(source_object);

  GeneratedGrid *generated = g_task_propagate_pointer(G_TASK(result), NULL);
  if (generated == NULL)
  {
    stigant_generate_model_set_state(self->model, STIGANT_GENERATE_STATE_ERROR);
    return;
  }

  stigant_generate_model_set_generate_grid(self->model, generated);
  stigant_generate_model_set_state(self->model, STIGANT_GENERATE_STATE_DONE);
  stigant_generate_model_set_step(self->model, STIGANT_GENERATE_RESULT);
}

int stigant_generate_controller_on_generate_clicked(StigantGenerateController *self){

    if (stigant_generate_model_get_nb_words(self->model) < 2)
    {
      return 0;
    }

    // A generation is already running
    if (stigant_generate_model_get_state(self->model) == STIGANT_GENERATE_STATE_LOADING)
      return 1;

    stigant_generate_model_print_data(self->model);

    GenerateTaskData *data = g_new0(GenerateTaskData, 1);
    data->size       = stigant_generate_model_get_grid_size(self->model);
    data->difficulty = level_to_grid_difficulty(stigant_generate_model_get_level(self->model));
    data->words      = stigant_generate_model_dup_words(self->model);
    data->nb_words   = g_strv_length(data->words);

    stigant_generate_model_set_state(self->model, STIGANT_GENERATE_STATE_LOADING);

    GTask *task = g_task_new(self, NULL, on_generate_grid_done, NULL);
    g_task_set_task_data(task, data, generate_task_data_free);
    g_task_run_in_thread(task, generate_grid_thread);
    g_object_unref(task);

    return 1;
}

void stigant_generate_controller_on_back(StigantGenerateController *self){
  stigant_generate_model_set_step(self->model,STIGANT_GENERATE_ONBORDING);
}

StigantGenerateController *
stigant_generate_controller_new(StigantGenerateModel *model)
{
  StigantGenerateController *self = g_object_new(STIGANT_TYPE_GENERATE_CONTROLLER, NULL);
  self->model                     = g_object_ref(model); // the controller keeps its own reference
  return self;
}