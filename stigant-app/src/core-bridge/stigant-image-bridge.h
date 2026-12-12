#pragma once
#include <gtk/gtk.h>

#include "image.h"

G_BEGIN_DECLS

// Color pixbuf -> gray Image of the core (NULL on failure)
Image *stigant_image_from_pixbuf(GdkPixbuf *pixbuf);

// Gray Image of the core -> RGB pixbuf to show it (NULL on failure)
GdkPixbuf *stigant_image_to_pixbuf(const Image *image);

G_END_DECLS
