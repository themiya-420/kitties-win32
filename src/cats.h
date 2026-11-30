#ifndef KITTIES_CATS_H
#define KITTIES_CATS_H

#include <windows.h>

typedef struct {
    char name[16];
    int id;
    char *url;   /* heap allocated */
    char *bytes; /* heap allocated JPEG/PNG bytes */
    DWORD len;
} CatImage;

/* Fetches one random cat. Returns TRUE on success; caller owns the buffers. */
BOOL cats_fetch_random(CatImage *out);
void cat_image_free(CatImage *image);

#endif
