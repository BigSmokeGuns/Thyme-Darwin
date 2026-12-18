/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * PvZ2 Thyme Settings: the small program beside the game that changes the keys
 * and the window without starting the game.
 *
 * It is a thin host for the same settings window the game opens with Ctrl+, so
 * what you see here is exactly what the game reads: the Keyboard page names
 * every shortcut and the key that works it, and the General page's "Window
 * size" locks the window to a fixed size so the picture is never stretched.
 *
 * The settings live in settings.ini where the game keeps its state -- the
 * folder "data" beside this program when the file "portable" is here, and
 * %APPDATA%\PvZ2 Thyme otherwise (TL_DATA names the folder outright). This
 * program only edits that file; the game picks the changes up at its next
 * start, and the ones it can take while running it takes when you press OK in
 * its own copy of this window.
 */
#define _WIN32_WINNT 0x0A00
#define WINVER 0x0A00
#include <windows.h>
#include <shlobj.h>
#include <stdio.h>
#include <string.h>

#include "pvz2-windows-settings.h"

/* The settings window's updates section logs through the game's logger; this
 * program is not the game, so the logger is a quiet stand-in. */
void tl_log_line(const char *fmt, ...) { (void)fmt; }

#define WATCH_TIMER 1

static int g_seen_open;

static LRESULT CALLBACK watch_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_TIMER && wp == WATCH_TIMER) {
        if (pvz2_settings_is_open()) {
            g_seen_open = 1;
        } else if (g_seen_open) {
            /* OK, Cancel or the close box: the window is gone, so the program's
             * work is done. */
            PostQuitMessage(0);
        }
    }
    return DefWindowProcW(h, msg, wp, lp);
}

/* Where the game keeps settings.ini and its saves root: the same answers as the
 * game's own start-up, in the same order. The data folder (the OBB and pvz2.log)
 * is the same in portable and TL_DATA modes, and %LOCALAPPDATA%\PvZ2 Thyme in
 * the installed one. */
static void resolve_folders(char *folder, size_t n, char *data, size_t dn)
{
    char exe[MAX_PATH] = ".", dir[MAX_PATH] = ".", portable[MAX_PATH + 16];
    if (GetModuleFileNameA(NULL, exe, MAX_PATH)) {
        snprintf(dir, sizeof(dir), "%s", exe);
        char *slash = strrchr(dir, '\\');
        if (slash) *slash = 0;
    }
    snprintf(portable, sizeof(portable), "%s\\portable", dir);
    const char *tl = getenv("TL_DATA");
    if (tl && *tl) {
        snprintf(folder, n, "%s", tl);
        snprintf(data, dn, "%s", tl);
    } else if (GetFileAttributesA(portable) != INVALID_FILE_ATTRIBUTES) {
        snprintf(folder, n, "%s\\data", dir);
        snprintf(data, dn, "%s\\data", dir);
    } else {
        char roaming[MAX_PATH] = ".", local[MAX_PATH] = ".";
        if (SUCCEEDED(SHGetFolderPathA(NULL, CSIDL_APPDATA, NULL, 0, roaming)))
            snprintf(folder, n, "%s\\PvZ2 Thyme", roaming);
        else
            snprintf(folder, n, "%s\\data", dir);
        if (SUCCEEDED(SHGetFolderPathA(NULL, CSIDL_LOCAL_APPDATA, NULL, 0, local)))
            snprintf(data, dn, "%s\\PvZ2 Thyme", local);
        else
            snprintf(data, dn, "%s\\data", dir);
    }
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show)
{
    (void)inst; (void)prev; (void)cmd; (void)show;
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);

    char folder[MAX_PATH], data_folder[MAX_PATH], settings[MAX_PATH + 32];
    resolve_folders(folder, sizeof(folder), data_folder, sizeof(data_folder));
    snprintf(settings, sizeof(settings), "%s\\settings.ini", folder);
    CreateDirectoryA(folder, NULL);

    pvz2_settings live;
    pvz2_settings_load(settings, &live);
    pvz2_settings_host host = {
        .apply = NULL,
        .settings_path = settings,
        .saves_dir = folder,
        .data_dir = data_folder,
        .user = NULL
    };

    /* A hidden window whose only job is to notice the settings window closing. */
    WNDCLASSEXW wc = { sizeof(wc) };
    wc.lpfnWndProc = watch_proc;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.lpszClassName = L"PvZ2ThymeSettingsTool";
    RegisterClassExW(&wc);
    HWND watch = CreateWindowExW(0, wc.lpszClassName, L"", 0, 0, 0, 0, 0,
                                 HWND_MESSAGE, NULL, wc.hInstance, NULL);
    if (!watch) {
        MessageBoxA(NULL, "无法打开设置窗口。", "PvZ2 Thyme 设置",
                    MB_OK | MB_ICONERROR);
        return 1;
    }
    SetTimer(watch, WATCH_TIMER, 150, NULL);

    pvz2_settings_open(NULL, &live, &host);
    if (!pvz2_settings_is_open()) {
        MessageBoxA(NULL, "无法打开设置窗口。", "PvZ2 Thyme 设置",
                    MB_OK | MB_ICONERROR);
        return 1;
    }

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}
