#include "http.h"

#include <winhttp.h>
#include <stdlib.h>

#ifndef ARRAYSIZE
#define ARRAYSIZE(a) (sizeof(a) / sizeof((a)[0]))
#endif

#define HTTP_TIMEOUT_MS 10000

BOOL http_get(const wchar_t *url, char **out_data, DWORD *out_len)
{
    HINTERNET session = NULL;
    HINTERNET connect = NULL;
    HINTERNET request = NULL;
    URL_COMPONENTS parts = {0};
    wchar_t host[256];
    wchar_t path[2048];
    BOOL ok = FALSE;
    char *buffer = NULL;
    DWORD total = 0;
    DWORD capacity = 0;

    if (!url || !out_data || !out_len) {
        return FALSE;
    }
    *out_data = NULL;
    *out_len = 0;

    parts.dwStructSize = sizeof(parts);
    parts.lpszHostName = host;
    parts.dwHostNameLength = ARRAYSIZE(host);
    parts.lpszUrlPath = path;
    parts.dwUrlPathLength = ARRAYSIZE(path);

    if (!WinHttpCrackUrl(url, 0, 0, &parts)) {
        goto cleanup;
    }

    session = WinHttpOpen(L"KittiesWin32/1.0",
                          WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                          WINHTTP_NO_PROXY_NAME,
                          WINHTTP_NO_PROXY_BYPASS,
                          0);
    if (!session) {
        goto cleanup;
    }
    WinHttpSetTimeouts(session, HTTP_TIMEOUT_MS, HTTP_TIMEOUT_MS,
                       HTTP_TIMEOUT_MS, HTTP_TIMEOUT_MS);

    connect = WinHttpConnect(session, host, parts.nPort, 0);
    if (!connect) {
        goto cleanup;
    }

    request = WinHttpOpenRequest(connect, L"GET", path, NULL,
                                 WINHTTP_NO_REFERER,
                                 WINHTTP_DEFAULT_ACCEPT_TYPES,
                                 (parts.nScheme == INTERNET_SCHEME_HTTPS)
                                     ? WINHTTP_FLAG_SECURE : 0);
    if (!request) {
        goto cleanup;
    }

    if (!WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                            WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) {
        goto cleanup;
    }
    if (!WinHttpReceiveResponse(request, NULL)) {
        goto cleanup;
    }

    DWORD status = 0;
    DWORD status_size = sizeof(status);
    WinHttpQueryHeaders(request,
                        WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                        WINHTTP_HEADER_NAME_BY_INDEX,
                        &status, &status_size, WINHTTP_NO_HEADER_INDEX);
    if (status != 200) {
        goto cleanup;
    }

    for (;;) {
        DWORD available = 0;
        if (!WinHttpQueryDataAvailable(request, &available)) {
            goto cleanup;
        }
        if (available == 0) {
            break;
        }
        if (total + available + 1 > capacity) {
            DWORD next = capacity ? capacity : 4096;
            while (next < total + available + 1) {
                next *= 2;
            }
            char *grown = (char *)realloc(buffer, next);
            if (!grown) {
                goto cleanup;
            }
            buffer = grown;
            capacity = next;
        }
        DWORD read = 0;
        if (!WinHttpReadData(request, buffer + total, available, &read)) {
            goto cleanup;
        }
        total += read;
    }

    if (!buffer) {
        buffer = (char *)malloc(1);
        if (!buffer) {
            goto cleanup;
        }
    }
    buffer[total] = '\0';

    *out_data = buffer;
    *out_len = total;
    buffer = NULL;
    ok = TRUE;

cleanup:
    free(buffer);
    if (request) WinHttpCloseHandle(request);
    if (connect) WinHttpCloseHandle(connect);
    if (session) WinHttpCloseHandle(session);
    return ok;
}

void http_free(char *data)
{
    free(data);
}
