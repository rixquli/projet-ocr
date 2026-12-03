#ifndef EXPORT_H
#define EXPORT_H

// row0 < 0 if the word was not found
typedef struct
{
    const char *word;
    int row0, col0;
    int row1, col1;
} FoundWord;

// Saves the solved grid as PDF -> returns 1 on success and 0 on failure
int export_pdf(const char *path, const char *letters, int rows, int columns,
               const FoundWord *words, int count);

#endif
