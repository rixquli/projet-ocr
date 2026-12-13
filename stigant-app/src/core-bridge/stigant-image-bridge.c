// Bridge between the core images (Image, gray) and GTK images (GdkPixbuf).

#include <string.h>

#include "stigant-image-bridge.h"

Image *stigant_image_from_pixbuf(GdkPixbuf *pixbuf)
{
    int width = gdk_pixbuf_get_width(pixbuf);
    int height = gdk_pixbuf_get_height(pixbuf);
    int channels = gdk_pixbuf_get_n_channels(pixbuf);
    int stride = gdk_pixbuf_get_rowstride(pixbuf);
    gboolean alpha = gdk_pixbuf_get_has_alpha(pixbuf);
    const guchar *data = gdk_pixbuf_read_pixels(pixbuf);

    Image *image = image_create(width, height);
    if (!image)
        return NULL;

    for (int y = 0; y < height; y++)
    {
        const guchar *row = data + (size_t)y * stride;
        for (int x = 0; x < width; x++)
        {
            const guchar *p = row + (size_t)x * channels;
            int gray = (p[0] + p[1] + p[2]) / 3;

            if (alpha && p[3] == 0)
                gray = 255;
            image->pixels[(size_t)y * width + x] = (unsigned char)gray;
        }
    }
    return image;
}

GdkPixbuf *stigant_image_to_pixbuf(const Image *image)
{
    GdkPixbuf *pixbuf = gdk_pixbuf_new(GDK_COLORSPACE_RGB, FALSE, 8,
                                       image->width, image->height);
    for (int y = 0; y < image->height; y++)
    {
        guchar *row = gdk_pixbuf_get_pixels(pixbuf) +
                      y * gdk_pixbuf_get_rowstride(pixbuf);
        // Same gray value for red, green and blue
        for (int x = 0; x < image->width; x++)
            memset(row + x * 3, image->pixels[y * image->width + x], 3);
    }
    return pixbuf;
}
