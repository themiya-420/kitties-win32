#include "image.h"

#include <wincodec.h>

#define SAFE_RELEASE(p) do { if (p) { (p)->lpVtbl->Release((p)); (p) = NULL; } } while (0)

BOOL image_decode(const char *bytes, DWORD len, DecodedImage *out)
{
    IWICImagingFactory *factory = NULL;
    IWICStream *stream = NULL;
    IWICBitmapDecoder *decoder = NULL;
    IWICBitmapFrameDecode *frame = NULL;
    IWICBitmapSource *converted = NULL;
    HBITMAP bitmap = NULL;
    void *bits = NULL;
    UINT width = 0;
    UINT height = 0;
    BITMAPINFO info = {0};
    HDC screen;
    BOOL ok = FALSE;

    if (!bytes || len == 0 || !out) {
        return FALSE;
    }
    ZeroMemory(out, sizeof(*out));

    if (FAILED(CoCreateInstance(&CLSID_WICImagingFactory, NULL,
                                CLSCTX_INPROC_SERVER,
                                &IID_IWICImagingFactory,
                                (void **)&factory))) {
        goto cleanup;
    }
    if (FAILED(factory->lpVtbl->CreateStream(factory, &stream))) {
        goto cleanup;
    }
    if (FAILED(stream->lpVtbl->InitializeFromMemory(stream, (BYTE *)bytes, len))) {
        goto cleanup;
    }
    if (FAILED(factory->lpVtbl->CreateDecoderFromStream(
            factory, (IStream *)stream, NULL,
            WICDecodeMetadataCacheOnLoad, &decoder))) {
        goto cleanup;
    }
    if (FAILED(decoder->lpVtbl->GetFrame(decoder, 0, &frame))) {
        goto cleanup;
    }
    if (FAILED(frame->lpVtbl->GetSize(frame, &width, &height)) ||
        width == 0 || height == 0) {
        goto cleanup;
    }
    if (FAILED(WICConvertBitmapSource(&GUID_WICPixelFormat32bppBGRA,
                                      (IWICBitmapSource *)frame, &converted))) {
        goto cleanup;
    }

    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = (LONG)width;
    info.bmiHeader.biHeight = -(LONG)height; /* top-down DIB */
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;

    screen = GetDC(NULL);
    bitmap = CreateDIBSection(screen, &info, DIB_RGB_COLORS, &bits, NULL, 0);
    ReleaseDC(NULL, screen);
    if (!bitmap || !bits) {
        goto cleanup;
    }

    if (FAILED(converted->lpVtbl->CopyPixels(converted, NULL,
                                             width * 4, width * height * 4,
                                             (BYTE *)bits))) {
        goto cleanup;
    }

    out->bitmap = bitmap;
    out->width = (int)width;
    out->height = (int)height;
    bitmap = NULL;
    ok = TRUE;

cleanup:
    if (bitmap) DeleteObject(bitmap);
    SAFE_RELEASE(converted);
    SAFE_RELEASE(frame);
    SAFE_RELEASE(decoder);
    SAFE_RELEASE(stream);
    SAFE_RELEASE(factory);
    return ok;
}

void image_free(DecodedImage *image)
{
    if (!image) {
        return;
    }
    if (image->bitmap) {
        DeleteObject(image->bitmap);
        image->bitmap = NULL;
    }
    image->width = 0;
    image->height = 0;
}

void image_draw(HDC hdc, const RECT *client, const DecodedImage *image)
{
    HDC source;
    HGDIOBJ old;
    int cw, ch, iw, ih;
    double scale;
    int w, h, x, y;
    int old_mode;
    POINT old_org;
    RECT target;

    if (!hdc || !client || !image || !image->bitmap) {
        return;
    }

    cw = client->right - client->left;
    ch = client->bottom - client->top;
    iw = image->width;
    ih = image->height;
    if (cw <= 0 || ch <= 0 || iw <= 0 || ih <= 0) {
        return;
    }

    scale = min((double)cw / iw, (double)ch / ih);
    w = (int)(iw * scale);
    h = (int)(ih * scale);
    x = client->left + (cw - w) / 2;
    y = client->top + (ch - h) / 2;

    source = CreateCompatibleDC(hdc);
    old = SelectObject(source, image->bitmap);

    target.left = x;
    target.top = y;
    target.right = x + w;
    target.bottom = y + h;

    /*
     * Default BLACKONWHITE stretching causes visible aliasing/color noise
     * when large photos are downscaled to the window. HALFTONE averages
     * source pixels instead, which is much closer to the original image.
     */
    old_mode = GetStretchBltMode(hdc);
    SetStretchBltMode(hdc, HALFTONE);
    SetBrushOrgEx(hdc, 0, 0, &old_org);

    StretchBlt(hdc, target.left, target.top, w, h,
               source, 0, 0, iw, ih, SRCCOPY);

    SetBrushOrgEx(hdc, old_org.x, old_org.y, NULL);
    SetStretchBltMode(hdc, old_mode);

    SelectObject(source, old);
    DeleteDC(source);
}
