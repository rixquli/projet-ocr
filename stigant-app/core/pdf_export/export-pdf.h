#ifndef PDF_EXPORT_H
#define PDF_EXPORT_H

#include <gtk/gtk.h>

typedef struct _PdfExport PdfExport;

// Main thread: records the widget drawing and the word colors
PdfExport *pdf_export_prepare(GtkWidget *grid, const char *title, char **words,
                              int nb_words);

// Any thread: writes the PDF -> returns 1 on success and 0 on failure
int pdf_export_write(PdfExport *export, const char *path);

void pdf_export_free(PdfExport *export);

#endif
