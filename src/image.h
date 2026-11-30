#ifndef KITTIES_IMAGE_H
#define KITTIES_IMAGE_H

#include <windows.h>

typedef struct {
    HBITMAP bitmap;
    int width;
    int height;
} DecodedImage;

/* Decodes JPEG/PNG bytes into a 32-bpp DIB section using Windows Imaging Component. */
BOOL image_decode(const char *bytes, DWORD len, DecodedImage *out);
void image_free(DecodedImage *image);

/* Aspect-preserving centered draw into the given client rectangle. */
void image_draw(HDC hdc, const RECT *client, const DecodedImage *image);

#endif
