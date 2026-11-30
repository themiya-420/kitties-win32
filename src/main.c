#include <windows.h>

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "cats.h"
#include "image.h"
#include "resource.h"

#define WINDOW_WIDTH   800
#define WINDOW_HEIGHT  600
#define REFRESH_SECONDS 30
#define TIMER_ID       1
#define WM_FETCH_DONE  (WM_APP + 1)
#define WM_FETCH_FAIL  (WM_APP + 2)

static DecodedImage g_image = {0};
static wchar_t g_status[512] = L"Loading a cat...";
static DWORD g_remaining = REFRESH_SECONDS;
static BOOL g_loading = FALSE;

static void update_title(HWND hwnd)
{
    wchar_t title[600];
    swprintf_s(title, 600, L"Kitties — %ls — next in %lus", g_status, g_remaining);
    SetWindowTextW(hwnd, title);
}

static DWORD WINAPI fetch_thread(LPVOID parameter)
{
    HWND hwnd = (HWND)parameter;
    CatImage image;
    CatImage *result;

    if (cats_fetch_random(&image)) {
        result = (CatImage *)malloc(sizeof(*result));
        if (result) {
            *result = image;
            if (!PostMessageW(hwnd, WM_FETCH_DONE, 0, (LPARAM)result)) {
                cat_image_free(result);
                free(result);
            }
        } else {
            cat_image_free(&image);
            PostMessageW(hwnd, WM_FETCH_FAIL, 0, 0);
        }
    } else {
        PostMessageW(hwnd, WM_FETCH_FAIL, 0, 0);
    }
    return 0;
}

static void start_fetch(HWND hwnd)
{
    HANDLE thread;

    if (g_loading) {
        return;
    }
    g_loading = TRUE;
    swprintf_s(g_status, 512, L"fetching a fresh cat...");
    update_title(hwnd);

    thread = CreateThread(NULL, 0, fetch_thread, hwnd, 0, NULL);
    if (thread) {
        CloseHandle(thread);
    } else {
        g_loading = FALSE;
        swprintf_s(g_status, 512, L"could not start fetch thread");
        update_title(hwnd);
    }
    InvalidateRect(hwnd, NULL, FALSE);
}

static void paint(HWND hwnd)
{
    PAINTSTRUCT ps;
    HDC hdc;
    HDC memory;
    HBITMAP buffer;
    HGDIOBJ old_bitmap;
    HGDIOBJ old_font;
    HBRUSH background;
    HFONT font;
    RECT client;
    wchar_t line[128];
    RECT text_rect;

    hdc = BeginPaint(hwnd, &ps);
    GetClientRect(hwnd, &client);

    memory = CreateCompatibleDC(hdc);
    buffer = CreateCompatibleBitmap(hdc, client.right, client.bottom);
    old_bitmap = SelectObject(memory, buffer);

    background = CreateSolidBrush(RGB(18, 19, 24));
    FillRect(memory, &client, background);
    DeleteObject(background);

    image_draw(memory, &client, &g_image);

    font = CreateFontW(20, 0, 0, 0, FW_NORMAL, 0, 0, 0,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                       CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                       DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    old_font = SelectObject(memory, font);
    SetBkMode(memory, TRANSPARENT);
    SetTextColor(memory, RGB(255, 190, 111));

    text_rect.left = 20;
    text_rect.top = 16;
    text_rect.right = client.right - 20;
    text_rect.bottom = 48;
    DrawTextW(memory, g_status, -1, &text_rect,
              DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);

    swprintf_s(line, 128, L"Next cat in %lus", g_remaining);
    text_rect.top = client.bottom - 48;
    text_rect.bottom = client.bottom - 16;
    DrawTextW(memory, line, -1, &text_rect,
              DT_RIGHT | DT_SINGLELINE);

    swprintf_s(line, 128, L"Click or press Space for a new cat");
    text_rect.top = client.bottom - 48;
    text_rect.bottom = client.bottom - 16;
    DrawTextW(memory, line, -1, &text_rect,
              DT_LEFT | DT_SINGLELINE);

    BitBlt(hdc, 0, 0, client.right, client.bottom, memory, 0, 0, SRCCOPY);

    SelectObject(memory, old_font);
    DeleteObject(font);
    SelectObject(memory, old_bitmap);
    DeleteObject(buffer);
    DeleteDC(memory);

    EndPaint(hwnd, &ps);
}

static LRESULT CALLBACK window_proc(HWND hwnd, UINT message,
                                    WPARAM wparam, LPARAM lparam)
{
    switch (message) {
    case WM_CREATE: {
        HICON icon = (HICON)LoadImageW(GetModuleHandleW(NULL),
                                       MAKEINTRESOURCEW(IDI_APP),
                                       IMAGE_ICON, 64, 64, LR_DEFAULTCOLOR);
        if (icon) {
            SendMessageW(hwnd, WM_SETICON, ICON_BIG, (LPARAM)icon);
            SendMessageW(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)icon);
        }
        SetTimer(hwnd, TIMER_ID, 1000, NULL);
        start_fetch(hwnd);
        return 0;
    }

    case WM_FETCH_DONE: {
        CatImage *cat = (CatImage *)lparam;
        DecodedImage decoded;

        if (cat) {
            if (image_decode(cat->bytes, cat->len, &decoded)) {
                image_free(&g_image);
                g_image = decoded;
                swprintf_s(g_status, 512, L"%S #%d", cat->name, cat->id);
                g_remaining = REFRESH_SECONDS;
            } else {
                swprintf_s(g_status, 512, L"could not decode image");
            }
            cat_image_free(cat);
            free(cat);
        }
        g_loading = FALSE;
        update_title(hwnd);
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    }

    case WM_FETCH_FAIL:
        g_loading = FALSE;
        swprintf_s(g_status, 512, L"fetch failed — retrying");
        g_remaining = REFRESH_SECONDS;
        update_title(hwnd);
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;

    case WM_TIMER:
        if (wparam == TIMER_ID && !g_loading) {
            if (g_remaining > 0) {
                g_remaining--;
                update_title(hwnd);
                InvalidateRect(hwnd, NULL, FALSE);
                if (g_remaining == 0) {
                    start_fetch(hwnd);
                }
            }
        }
        return 0;

    case WM_LBUTTONDOWN:
    case WM_KEYDOWN:
        if (message == WM_LBUTTONDOWN || wparam == VK_SPACE) {
            start_fetch(hwnd);
        }
        return 0;

    case WM_SIZE:
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;

    case WM_PAINT:
        paint(hwnd);
        return 0;

    case WM_DESTROY:
        KillTimer(hwnd, TIMER_ID);
        image_free(&g_image);
        PostQuitMessage(0);
        return 0;

    default:
        return DefWindowProcW(hwnd, message, wparam, lparam);
    }
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, PWSTR command_line,
                    int show_command)
{
    WNDCLASSEXW window_class = {0};
    HWND hwnd;
    MSG message;

    (void)previous;
    (void)command_line;

    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    srand((unsigned int)time(NULL) ^ (unsigned int)GetTickCount());

    window_class.cbSize = sizeof(window_class);
    window_class.style = CS_HREDRAW | CS_VREDRAW;
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.hIcon = (HICON)LoadImageW(instance, MAKEINTRESOURCEW(IDI_APP),
                                           IMAGE_ICON, 64, 64, LR_DEFAULTCOLOR);
    window_class.hCursor = LoadCursorW(NULL, IDC_ARROW);
    window_class.hbrBackground = NULL;
    window_class.lpszClassName = L"KittiesWin32Window";
    window_class.hIconSm = window_class.hIcon;

    if (!RegisterClassExW(&window_class)) {
        CoUninitialize();
        return 1;
    }

    hwnd = CreateWindowExW(0, window_class.lpszClassName, L"Kitties",
                           WS_OVERLAPPEDWINDOW,
                           CW_USEDEFAULT, CW_USEDEFAULT,
                           WINDOW_WIDTH, WINDOW_HEIGHT,
                           NULL, NULL, instance, NULL);
    if (!hwnd) {
        CoUninitialize();
        return 1;
    }

    ShowWindow(hwnd, show_command);
    UpdateWindow(hwnd);

    while (GetMessageW(&message, NULL, 0, 0)) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    CoUninitialize();
    return (int)message.wParam;
}
