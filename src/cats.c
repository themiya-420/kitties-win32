#include "cats.h"
#include "http.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *CAT_NAMES[] = {
    "Garfield", "Gary", "Goober", "Gully", "Rory"
};
#define CAT_COUNT (sizeof(CAT_NAMES) / sizeof(CAT_NAMES[0]))

static BOOL json_number(const char *json, const char *key, int *out)
{
    char needle[64];
    const char *p;
    char *end;
    long value;

    snprintf(needle, sizeof(needle), "\"%s\":", key);
    p = strstr(json, needle);
    if (!p) {
        return FALSE;
    }
    p += strlen(needle);
    while (isspace((unsigned char)*p)) {
        p++;
    }
    value = strtol(p, &end, 10);
    if (end == p) {
        return FALSE;
    }
    *out = (int)value;
    return TRUE;
}

static BOOL json_string(const char *json, const char *key,
                        char *out, size_t cap)
{
    char needle[64];
    const char *p;
    size_t n = 0;

    snprintf(needle, sizeof(needle), "\"%s\"", key);
    p = strstr(json, needle);
    if (!p) {
        return FALSE;
    }
    p += strlen(needle);
    while (*p && *p != ':') {
        p++;
    }
    if (*p != ':') {
        return FALSE;
    }
    p++;
    while (isspace((unsigned char)*p)) {
        p++;
    }
    if (*p != '"') {
        return FALSE;
    }
    p++;

    while (*p && *p != '"' && n + 1 < cap) {
        if (*p == '\\' && p[1]) {
            p++;
            switch (*p) {
            case '/':  out[n++] = '/';  break;
            case '"':  out[n++] = '"';  break;
            case '\\': out[n++] = '\\'; break;
            default:   out[n++] = *p;   break;
            }
            p++;
        } else {
            out[n++] = *p++;
        }
    }
    out[n] = '\0';
    return n > 0;
}

static BOOL to_wide(const char *ascii, wchar_t *out, size_t cap)
{
    int written = MultiByteToWideChar(CP_UTF8, 0, ascii, -1, out, (int)cap);
    return written > 0;
}

BOOL cats_fetch_random(CatImage *out)
{
    const char *name;
    BOOL is_rory;
    char api_url[256];
    char image_url[1024];
    wchar_t wide_url[2048];
    char *json = NULL;
    DWORD json_len = 0;
    int id = 0;
    BOOL ok = FALSE;

    if (!out) {
        return FALSE;
    }
    memset(out, 0, sizeof(*out));

    name = CAT_NAMES[rand() % CAT_COUNT];
    is_rory = (strcmp(name, "Rory") == 0);
    snprintf(out->name, sizeof(out->name), "%s", name);

    if (is_rory) {
        snprintf(api_url, sizeof(api_url), "https://rory.cat/purr");
    } else {
        snprintf(api_url, sizeof(api_url), "https://api.garythe.cat/%s", name);
    }

    if (!to_wide(api_url, wide_url, sizeof(wide_url) / sizeof(wide_url[0])) ||
        !http_get(wide_url, &json, &json_len)) {
        goto cleanup;
    }
    (void)json_len;

    if (!json_number(json, is_rory ? "id" : "number", &id) || id <= 0) {
        goto cleanup;
    }
    out->id = id;

    if (is_rory) {
        char detail_url[256];
        char *detail = NULL;
        DWORD detail_len = 0;

        snprintf(detail_url, sizeof(detail_url), "https://rory.cat/purr/%d", id);
        if (!to_wide(detail_url, wide_url, sizeof(wide_url) / sizeof(wide_url[0])) ||
            !http_get(wide_url, &detail, &detail_len)) {
            goto cleanup;
        }
        (void)detail_len;
        if (!json_string(detail, "url", image_url, sizeof(image_url)) ||
            strcmp(image_url, "this rory does not exist") == 0) {
            http_free(detail);
            goto cleanup;
        }
        http_free(detail);
    } else {
        snprintf(image_url, sizeof(image_url),
                 "https://cdn.garythe.cat/%s/%s%d.jpg", name, name, id);
    }

    out->url = (char *)malloc(strlen(image_url) + 1);
    if (!out->url) {
        goto cleanup;
    }
    strcpy(out->url, image_url);

    if (!to_wide(image_url, wide_url, sizeof(wide_url) / sizeof(wide_url[0])) ||
        !http_get(wide_url, &out->bytes, &out->len) ||
        !out->bytes || out->len == 0) {
        goto cleanup;
    }

    ok = TRUE;

cleanup:
    http_free(json);
    if (!ok) {
        cat_image_free(out);
    }
    return ok;
}

void cat_image_free(CatImage *image)
{
    if (!image) {
        return;
    }
    free(image->url);
    free(image->bytes);
    image->url = NULL;
    image->bytes = NULL;
    image->len = 0;
}
