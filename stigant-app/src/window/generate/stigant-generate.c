#include "window/generate/model/stigant-generate-model.h"
#include "window/generate/controller/stigant-generate-controller.h"
#include "window/generate/stigant-generate.h"
#include "widgets/stigant-grid-builder.h"
#include "window/generate/views/onboarding/stigant-generate-view-onboarding.h"
#include "window/generate/views/result/stigant-generate-view-result.h"

struct _StigantGenerate
{

    GtkStack parent_instance;

    GHashTable *pages;
    StigantGenerateModel *model;
    StigantGenerateController *controller;
};

G_DEFINE_FINAL_TYPE(StigantGenerate, stigant_generate, GTK_TYPE_STACK)

void add_generate_page(StigantGenerate *self, const char *resource,
                       const char *page, const char *name)
{
    GtkBuilder *builder = gtk_builder_new_from_resource(resource);
    GtkWidget *root = GTK_WIDGET(gtk_builder_get_object(builder, page));

    gtk_stack_add_named(GTK_STACK(self), root, name);
    g_hash_table_insert(self->pages, g_strdup(page), builder);
}

static void stigant_generate_finalize(GObject *object)
{
    StigantGenerate *self = STIGANT_GENERATE(object);

    g_clear_object(&self->controller);
    g_clear_object(&self->model);
    g_hash_table_unref(self->pages); // Free all the builder
    G_OBJECT_CLASS(stigant_generate_parent_class)
        ->finalize(object); // let the parent free itself
}

static void stigant_generate_class_init(StigantGenerateClass *klass)
{
    G_OBJECT_CLASS(klass)->finalize = stigant_generate_finalize;
}

static void stigant_generate_init(StigantGenerate *self)
{
    self->model = stigant_generate_model_new();
    self->controller = stigant_generate_controller_new(self->model);
    self->pages = g_hash_table_new_full(g_str_hash, g_str_equal, g_free,
                                        g_object_unref); // create a dictionary

    stigant_generate_setup_onboarding(self);
    stigant_generate_setup_result(self);

    // Binding function

    g_signal_connect(self->model, "notify::step",
                     G_CALLBACK(on_stigant_step_changed), self);
}

StigantGenerate *stigant_generate_new()
{
    return g_object_new(STIGANT_TYPE_GENERATE, NULL);
}

void on_stigant_step_changed(GObject *object, GParamSpec *pspec,
                             gpointer user_data)
{
    StigantGenerate *self = STIGANT_GENERATE(user_data);
    StigantGenerateStep mode = stigant_generate_model_get_step(self->model);
    switch (mode)
    {
    case STIGANT_GENERATE_ONBORDING:
        gtk_stack_set_visible_child_name(GTK_STACK(self), "generate-onbording");
        break;

    case STIGANT_GENERATE_RESULT:
        gtk_stack_set_visible_child_name(GTK_STACK(self), "generate-result");
        break;
    }
}

GObject *stigant_generate_lookup(StigantGenerate *self, const char *page,
                                 const char *id)
{
    GtkBuilder *builder = g_hash_table_lookup(self->pages, page);
    return builder ? gtk_builder_get_object(builder, id) : NULL;
}

// Get methode

StigantGenerateController *
stigant_generate_get_controller(StigantGenerate *self)
{
    g_return_val_if_fail(STIGANT_IS_GENERATE(self), NULL);
    return self->controller;
}

StigantGenerateModel *stigant_generate_get_model(StigantGenerate *self)
{
    g_return_val_if_fail(STIGANT_IS_GENERATE(self), NULL);
    return self->model;
}
