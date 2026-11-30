#ifndef KITTIES_HTTP_H
#define KITTIES_HTTP_H

#include <windows.h>

/* Downloads a URL into a NUL-terminated heap buffer. Caller frees with http_free(). */
BOOL http_get(const wchar_t *url, char **out_data, DWORD *out_len);
void http_free(char *data);

#endif
