/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * PvZ2 Thyme on Windows: the settings window.
 *
 * A plain Win32 window with common controls v6, the system's own message font
 * at the window's DPI, and five pages: General, Gameplay, Keyboard, Files and
 * About. The Files page manages the save (pp.dat) and the game's own APK and
 * OBB. The look follows the mock-up the player approved; the controls are laid
 * out from the DPI, and the page windows answer WM_CTLCOLORSTATIC themselves so
 * their labels do not sit on grey boxes.
 *
 * The shortcuts are the Mac host's, named the same way in the file: "1", "Q",
 * "Space", "Tab", "F1", "Up", or an empty string for "None".
 */
#define _WIN32_WINNT 0x0A00
#define WINVER 0x0A00
#include <windows.h>
#include <bcrypt.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <wchar.h>

#include "pvz2-windows-settings.h"
#include "pvz2-windows-darkmode.h"
#include "pvz2-windows-identity.h"
#include "pvz2-windows-updates.h"
#include "pvz2-game.h"

#pragma comment(lib, "comctl32.lib")

/* ------------------------------------------------------------- the values */

void pvz2_settings_defaults(pvz2_settings *s)
{
    memset(s, 0, sizeof(*s));
    for (int i = 0; i < PVZ2_SLOT_COUNT; i++)
        snprintf(s->slot[i], sizeof(s->slot[i]), "%s", pvz2_default_slot_keys[i]);
    snprintf(s->shovel, sizeof(s->shovel), "%s", PVZ2_DEFAULT_SHOVEL_KEY);
    snprintf(s->fast_forward, sizeof(s->fast_forward), "%s", PVZ2_DEFAULT_FAST_FORWARD_KEY);
    snprintf(s->plant_food, sizeof(s->plant_food), "%s", PVZ2_DEFAULT_PLANT_FOOD_KEY);
    snprintf(s->collect_sun, sizeof(s->collect_sun), "Space");
    snprintf(s->pause, sizeof(s->pause), "Esc");
    for (int i = 0; i < PVZ2_POWERUP_COUNT; i++)
        snprintf(s->powerup[i], sizeof(s->powerup[i]), "%s", pvz2_default_powerup_keys[i]);
    s->start_fullscreen = 0;
    s->confirm_quit = 1;
    s->adapt_shape = 0;
    snprintf(s->fixed_aspect, sizeof(s->fixed_aspect), "display");
    s->show_level_keys = 1;
    s->show_cursor_plant = 1;
    s->cursor_cross_brightness = 45;
    s->automatic_updates = 1;
    s->render_scale = 0;
}

/* A value that is missing from the file is the default; a value that is there
 * but empty is "None", which is a setting of its own. */
static void ini_string(const char *path, const char *section, const char *key,
                       const char *fallback, char *out, size_t n)
{
    char buf[128];
    GetPrivateProfileStringA(section, key, "\x01", buf, sizeof(buf), path);
    if (!strcmp(buf, "\x01")) snprintf(out, n, "%s", fallback);
    else snprintf(out, n, "%s", buf);
}

static int ini_int(const char *path, const char *section, const char *key, int fallback)
{
    return (int)GetPrivateProfileIntA(section, key, fallback, path);
}

void pvz2_settings_load(const char *path, pvz2_settings *s)
{
    pvz2_settings d;
    pvz2_settings_defaults(&d);
    pvz2_settings_defaults(s);
    for (int i = 0; i < PVZ2_SLOT_COUNT; i++) {
        char key[24];
        snprintf(key, sizeof(key), "seed%d", i + 1);
        ini_string(path, "keys", key, d.slot[i], s->slot[i], sizeof(s->slot[i]));
    }
    ini_string(path, "keys", "shovel", d.shovel, s->shovel, sizeof(s->shovel));
    ini_string(path, "keys", "fastForward", d.fast_forward, s->fast_forward, sizeof(s->fast_forward));
    ini_string(path, "keys", "plantFood", d.plant_food, s->plant_food, sizeof(s->plant_food));
    ini_string(path, "keys", "collectSun", d.collect_sun, s->collect_sun, sizeof(s->collect_sun));
    ini_string(path, "keys", "pause", d.pause, s->pause, sizeof(s->pause));
    for (int i = 0; i < PVZ2_POWERUP_COUNT; i++) {
        char key[24];
        snprintf(key, sizeof(key), "powerup%d", i + 1);
        ini_string(path, "keys", key, d.powerup[i], s->powerup[i], sizeof(s->powerup[i]));
    }
    s->start_fullscreen = ini_int(path, "window", "startFullScreen", d.start_fullscreen);
    s->confirm_quit = ini_int(path, "window", "confirmQuit", d.confirm_quit) != 0;
    char mode[16];
    ini_string(path, "window", "resizeMode", "", mode, sizeof(mode));
    s->adapt_shape = *mode ? !_stricmp(mode, "Adapt") :
        ini_int(path, "window", "adaptShape", ini_int(path, "window", "adapt", 0)) != 0;
    ini_string(path, "window", "fixedAspect", d.fixed_aspect, s->fixed_aspect, sizeof(s->fixed_aspect));
    const char *valid[] = { "display", "game", "16:9", "16:10", "3:2", "4:3", "21:9" };
    int known = 0;
    for (int i = 0; i < 7; i++) if (!strcmp(valid[i], s->fixed_aspect)) known = 1;
    if (!known) snprintf(s->fixed_aspect, sizeof(s->fixed_aspect), "display");
    /* A locked window size: both sides present and plausible is a lock, anything
     * else (missing, zero, one-sided) is the default of any size. */
    s->fixed_width = ini_int(path, "window", "fixedWidth", 0);
    s->fixed_height = ini_int(path, "window", "fixedHeight", 0);
    if (s->fixed_width < 320 || s->fixed_width > 7680 || s->fixed_height < 240 || s->fixed_height > 4320) {
        s->fixed_width = 0;
        s->fixed_height = 0;
    }
    s->show_level_keys = ini_int(path, "keys", "showLevelKeys", d.show_level_keys);
    s->plant_on_press = ini_int(path, "keys", "plantOnPress", d.plant_on_press) == 1;
    s->automatic_updates = ini_int(path, "updates", "automaticChecks", d.automatic_updates) != 0;
    s->render_scale = ini_int(path, "display", "renderScale", d.render_scale);
    if (s->render_scale < 50 || s->render_scale > 300) s->render_scale = 0;
    s->show_cursor_plant = ini_int(path, "pointer", "showCursorPlant", d.show_cursor_plant) != 0;
    s->cursor_cross_brightness = ini_int(path, "pointer", "crossBrightness", d.cursor_cross_brightness);
    if (s->cursor_cross_brightness < 0) s->cursor_cross_brightness = 0;
    if (s->cursor_cross_brightness > 100) s->cursor_cross_brightness = 100;
}

int pvz2_settings_save(const char *path, const pvz2_settings *s)
{
    WritePrivateProfileStringA("keys", "seed1", NULL, path);   /* make sure the file exists */
    for (int i = 0; i < PVZ2_SLOT_COUNT; i++) {
        char key[24];
        snprintf(key, sizeof(key), "seed%d", i + 1);
        WritePrivateProfileStringA("keys", key, s->slot[i], path);
    }
    WritePrivateProfileStringA("keys", "shovel", s->shovel, path);
    WritePrivateProfileStringA("keys", "fastForward", s->fast_forward, path);
    WritePrivateProfileStringA("keys", "plantFood", s->plant_food, path);
    WritePrivateProfileStringA("keys", "collectSun", s->collect_sun, path);
    WritePrivateProfileStringA("keys", "pause", s->pause, path);
    for (int i = 0; i < PVZ2_POWERUP_COUNT; i++) {
        char key[24];
        snprintf(key, sizeof(key), "powerup%d", i + 1);
        WritePrivateProfileStringA("keys", key, s->powerup[i], path);
    }
    WritePrivateProfileStringA("window", "startFullScreen", s->start_fullscreen ? "1" : "0", path);
    WritePrivateProfileStringA("window", "confirmQuit", s->confirm_quit ? "1" : "0", path);
    WritePrivateProfileStringA("window", "resizeMode", s->adapt_shape ? "Adapt" : "Fixed", path);
    WritePrivateProfileStringA("window", "fixedAspect", s->fixed_aspect, path);
    WritePrivateProfileStringA("window", "adaptShape", s->adapt_shape ? "1" : "0", path);
    {
        char size[24];
        snprintf(size, sizeof(size), "%d", s->fixed_width);
        WritePrivateProfileStringA("window", "fixedWidth", size, path);
        snprintf(size, sizeof(size), "%d", s->fixed_height);
        WritePrivateProfileStringA("window", "fixedHeight", size, path);
    }
    WritePrivateProfileStringA("keys", "showLevelKeys", s->show_level_keys ? "1" : "0", path);
    WritePrivateProfileStringA("keys", "plantOnPress", s->plant_on_press ? "1" : "0", path);
    WritePrivateProfileStringA("updates", "automaticChecks", s->automatic_updates ? "1" : "0", path);
    {
        char pct[16];
        snprintf(pct, sizeof(pct), "%d", s->render_scale);
        WritePrivateProfileStringA("display", "renderScale", pct, path);
    }
    WritePrivateProfileStringA("pointer", "showCursorPlant", s->show_cursor_plant ? "1" : "0", path);
    {
        char pct[16];
        snprintf(pct, sizeof(pct), "%d", s->cursor_cross_brightness);
        WritePrivateProfileStringA("pointer", "crossBrightness", pct, path);
    }
    WritePrivateProfileStringA(NULL, NULL, NULL, path);          /* flush */
    return 1;
}

double pvz2_settings_aspect(const pvz2_settings *s, HMONITOR monitor)
{
    if (!strcmp(s->fixed_aspect, "game")) return 1748.0 / 804.0;
    int w, h;
    if (sscanf(s->fixed_aspect, "%d:%d", &w, &h) == 2 && w > 0 && h > 0)
        return (double)w / h;
    MONITORINFO mi = { .cbSize = sizeof(mi) };
    double a = 16.0 / 9.0;
    if (GetMonitorInfoW(monitor, &mi))
        a = (double)(mi.rcMonitor.right - mi.rcMonitor.left) / (mi.rcMonitor.bottom - mi.rcMonitor.top);
    /* These are the limits the game's layout supports, as on the Mac. */
    if (a < 4.0 / 3.0) a = 4.0 / 3.0;
    if (a > 2.4) a = 2.4;
    return a;
}

/* ---------------------------------------------------------------- the keys */

int pvz2_settings_key_name(WPARAM vk, char *out, size_t n)
{
    const char *named = NULL;
    switch (vk) {
    case VK_SPACE: named = "Space"; break;
    case VK_TAB: named = "Tab"; break;
    case VK_ESCAPE: named = "Esc"; break;
    case VK_LEFT: named = "Left"; break;
    case VK_RIGHT: named = "Right"; break;
    case VK_UP: named = "Up"; break;
    case VK_DOWN: named = "Down"; break;
    case VK_F1: named = "F1"; break;
    case VK_F2: named = "F2"; break;
    case VK_F3: named = "F3"; break;
    case VK_F4: named = "F4"; break;
    case VK_F5: named = "F5"; break;
    case VK_F6: named = "F6"; break;
    case VK_F7: named = "F7"; break;
    case VK_F8: named = "F8"; break;
    case VK_F9: named = "F9"; break;
    case VK_F10: named = "F10"; break;
    case VK_F11: named = "F11"; break;
    case VK_F12: named = "F12"; break;
    default: break;
    }
    if (named) { snprintf(out, n, "%s", named); return 1; }
    /* Return belongs to the game's text input; Backspace and Delete clear a
     * key field. The modifiers and lock keys cannot be shortcuts on their own. */
    if (vk == VK_RETURN || vk == VK_BACK || vk == VK_DELETE ||
        vk == VK_SHIFT || vk == VK_CONTROL || vk == VK_MENU ||
        vk == VK_LSHIFT || vk == VK_RSHIFT || vk == VK_LCONTROL || vk == VK_RCONTROL ||
        vk == VK_LMENU || vk == VK_RMENU || vk == VK_LWIN || vk == VK_RWIN ||
        vk == VK_CAPITAL || vk == VK_NUMLOCK || vk == VK_SCROLL)
        return 0;
    if ((vk >= '0' && vk <= '9') || (vk >= 'A' && vk <= 'Z')) {
        snprintf(out, n, "%c", (char)vk);
        return 1;
    }
    LONG ch = MapVirtualKeyW((UINT)vk, MAPVK_VK_TO_CHAR) & 0x7fff;
    if (ch < 0x21 || ch > 0x7e) return 0;
    snprintf(out, n, "%c", (char)ch);
    return 1;
}

static const char *owner_name(const pvz2_settings *s, const char *name)
{
    for (int i = 0; i < PVZ2_SLOT_COUNT; i++) {
        static char label[32];
        if (s->slot[i][0] && _stricmp(s->slot[i], name) == 0) {
            snprintf(label, sizeof(label), "种子包 %d", i + 1);
            return label;
        }
    }
    if (s->shovel[0] && _stricmp(s->shovel, name) == 0) return "铲子";
    if (s->fast_forward[0] && _stricmp(s->fast_forward, name) == 0) return "快进";
    if (s->plant_food[0] && _stricmp(s->plant_food, name) == 0) return "植物食物";
    if (s->collect_sun[0] && _stricmp(s->collect_sun, name) == 0) return "收集阳光";
    if (s->pause[0] && _stricmp(s->pause, name) == 0) return "暂停";
    for (int i = 0; i < PVZ2_POWERUP_COUNT; i++)
        if (s->powerup[i][0] && _stricmp(s->powerup[i], name) == 0) {
            static char label[32];
            snprintf(label, sizeof(label), "强化道具 %d", i + 1);
            return label;
        }
    return NULL;
}

const char *pvz2_settings_key_owner(const pvz2_settings *s, const char *name)
{
    if (!name || !*name) return NULL;
    return owner_name(s, name);
}

/* ------------------------------------------------------------- the window */

#define ID_TABS          100
#define ID_PAGE_GENERAL  110
#define ID_PAGE_GAMEPLAY 111
#define ID_PAGE_KEYBOARD 112
#define ID_PAGE_FILES    113
#define ID_PAGE_ABOUT    114

#define ID_START_FULL    200
#define ID_FIXED_SHAPE   201
#define ID_OPEN_SAVES    202
#define ID_OPEN_DATA     203
#define ID_ADAPT_SHAPE   204
#define ID_SHOW_KEYS     205
#define ID_PLANT_ON      219
#define ID_SHOW_CURSOR   206
#define ID_CROSS_BRIGHTNESS 207
#define ID_CROSS_VALUE   208
#define ID_OPEN_LOG      209
#define ID_ASPECT        210
#define ID_ASPECT_LABEL  211
#define ID_MODE_FOOTER   212
#define ID_CONFIRM_QUIT  213
#define ID_WINDOW_GROUP  214
#define ID_QUIT_FOOTER   215
#define ID_AUTOMATIC_UPDATES 216
#define ID_CHECK_NOW     217
#define ID_LAST_CHECK    218
#define ID_AA_GROUP      228
#define ID_AA_LABEL      229
#define ID_AA_COMBO      230
#define ID_AA_FOOTER     231
#define ID_IMPORT_SAVE   232
#define ID_EXPORT_SAVE   233
#define ID_IMPORT_APK    234
#define ID_IMPORT_OBB    235
#define ID_OPEN_GAME     236
#define ID_SAVE_PATH     237
#define ID_GAME_PATH     238
#define ID_DATA_PATH     239
#define ID_APK_STATUS    240
#define ID_OBB_STATUS    241
#define ID_SIZE_LABEL    223
#define ID_SIZE_COMBO    224
#define ID_SIZE_W        225
#define ID_SIZE_H        226
#define ID_SIZE_X        227

#define ID_RESTORE       300
#define ID_APPLY         301
#define ID_CHECK_TIMER   302

/* The key fields, in the order the pages lay them out. */
#define ID_KEY_BASE 1000
enum {
    FIELD_SLOT0 = 0, FIELD_SLOT_LAST = PVZ2_SLOT_COUNT - 1,
    FIELD_SHOVEL, FIELD_PLANT_FOOD, FIELD_FAST_FORWARD,
    FIELD_POWERUP1, FIELD_POWERUP2, FIELD_POWERUP3, FIELD_COLLECT_SUN, FIELD_PAUSE, FIELD_COUNT
};
static const int g_field_ids[FIELD_COUNT] = {
    ID_KEY_BASE + FIELD_SLOT0, ID_KEY_BASE + FIELD_SLOT0 + 1, ID_KEY_BASE + FIELD_SLOT0 + 2,
    ID_KEY_BASE + FIELD_SLOT0 + 3, ID_KEY_BASE + FIELD_SLOT0 + 4, ID_KEY_BASE + FIELD_SLOT0 + 5,
    ID_KEY_BASE + FIELD_SLOT0 + 6, ID_KEY_BASE + FIELD_SLOT0 + 7, ID_KEY_BASE + FIELD_SLOT0 + 8,
    ID_KEY_BASE + FIELD_SLOT0 + 9,
    ID_KEY_BASE + FIELD_SHOVEL, ID_KEY_BASE + FIELD_PLANT_FOOD, ID_KEY_BASE + FIELD_FAST_FORWARD,
    ID_KEY_BASE + FIELD_POWERUP1, ID_KEY_BASE + FIELD_POWERUP2,
    ID_KEY_BASE + FIELD_POWERUP3, ID_KEY_BASE + FIELD_COLLECT_SUN, ID_KEY_BASE + FIELD_PAUSE
};

enum { GENERAL, GAMEPLAY, KEYBOARD, FILES, ABOUT, PAGE_COUNT };
static HWND g_self, g_tabs, g_page[PAGE_COUNT];
static HFONT g_font;
static HBRUSH g_page_bg, g_dialog_bg;
static int g_tab;
static int g_capture = -1;
static int g_check_ticks;
static pvz2_settings g_pending;
static pvz2_settings *g_live;
static pvz2_settings_host g_host;
static HWND g_owner;
static const char *g_aspect_tags[] = { "display", "game", "", "16:9", "16:10", "3:2", "4:3", "21:9" };

static int S(int v) { return MulDiv(v, (int)GetDpiForWindow(g_self), 96); }

static HFONT make_font(int dpi)
{
    NONCLIENTMETRICSW ncm = { .cbSize = sizeof(ncm) };
    if (!SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0, (UINT)dpi))
        SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0);
    return CreateFontIndirectW(&ncm.lfMessageFont);
}

/* How a control follows the window's width and height. Every control is made at
 * its position for the minimum size (in 96-dpi units); the page layout then moves
 * and stretches it from these rules, so the minimum looks exactly as it always
 * did and a larger window only adds room where it is useful. */
enum {
    A_RIGHT  = 1,    /* x moves with the right edge (a button at the right) */
    A_HALF   = 2,    /* x moves by half the extra width, up to 120 units (the second column) */
    W_FULL   = 4,    /* w grows with all the extra width */
    W_HALF   = 8,    /* w grows with half of it */
    A_BOTTOM = 16    /* sits at the bottom of the page when the page is taller */
};
typedef struct { HWND h; int x, y, w, ht, rule, cap; } item;
#define ITEM_MAX 64
static item g_items[PAGE_COUNT][ITEM_MAX];
static int g_item_count[PAGE_COUNT];
#define MIN_CLIENT_W 560   /* the client size the window opens at, in 96-dpi units */
#define MIN_CLIENT_H 540
#define PAGE_BASE_W  500   /* the width of a group box at that size */
/* A normal resizable frame: edges and corners, no maximize button. */
#ifndef SWP_STATECHANGED
#define SWP_STATECHANGED 0x8000   /* set when the window is shown, hidden, minimized or maximized */
#endif
#define SETTINGS_STYLE (WS_CAPTION | WS_SYSMENU | WS_THICKFRAME)

static HWND add_ruled(HWND parent, const wchar_t *cls, const wchar_t *text, DWORD style,
                      int x, int y, int w, int h, int id, int rule, int cap)
{
    if ((!wcscmp(cls, L"BUTTON") && (style & BS_TYPEMASK) != BS_GROUPBOX) ||
        !wcscmp(cls, L"EDIT") || !wcscmp(cls, L"msctls_trackbar32")) style |= WS_TABSTOP;
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, S(x), S(y), S(w), S(h),
                             parent, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)g_font, TRUE);
    for (int i = 0; i < PAGE_COUNT; i++)
        if (g_page[i] == parent && g_item_count[i] < ITEM_MAX)
            g_items[i][g_item_count[i]++] = (item){ c, x, y, w, h, rule, cap };
    return c;
}

static HWND add(HWND parent, const wchar_t *cls, const wchar_t *text, DWORD style,
                int x, int y, int w, int h, int id)
{
    return add_ruled(parent, cls, text, style, x, y, w, h, id, 0, 0);
}

static item *item_of(int page, int id)
{
    HWND c = g_page[page] ? GetDlgItem(g_page[page], id) : NULL;
    for (int i = 0; c && i < g_item_count[page]; i++)
        if (g_items[page][i].h == c) return &g_items[page][i];
    return NULL;
}

static HWND add_page(HWND parent, int x, int y, int w, int h, int id)
{
    HWND p = CreateWindowExW(WS_EX_CONTROLPARENT, L"PvZ2SettingsPage", L"", WS_CHILD | WS_VSCROLL | WS_HSCROLL,
                             S(x), S(y), S(w), S(h), parent, (HMENU)(INT_PTR)id,
                             GetModuleHandleW(NULL), NULL);
    SendMessageW(p, WM_SETFONT, (WPARAM)g_font, TRUE);
    return p;
}

static const wchar_t *field_label(int field)
{
    static const wchar_t *labels[FIELD_COUNT] = {
        L"种子包 1", L"种子包 2", L"种子包 3", L"种子包 4",
        L"种子包 5", L"种子包 6", L"种子包 7", L"种子包 8",
        L"种子包 9", L"种子包 10",
        L"铲子", L"植物食物", L"快进",
        L"强化道具 1", L"强化道具 2", L"强化道具 3", L"收集阳光、金币、宝石与植物食物",
        L"暂停"
    };
    return labels[field];
}

static void field_get(int field, char *out, size_t n)
{
    const char *v = "";
    if (field <= FIELD_SLOT_LAST) v = g_pending.slot[field];
    else if (field == FIELD_SHOVEL) v = g_pending.shovel;
    else if (field == FIELD_PLANT_FOOD) v = g_pending.plant_food;
    else if (field == FIELD_FAST_FORWARD) v = g_pending.fast_forward;
    else if (field == FIELD_COLLECT_SUN) v = g_pending.collect_sun;
    else if (field == FIELD_PAUSE) v = g_pending.pause;
    else if (field == FIELD_POWERUP1) v = g_pending.powerup[0];
    else if (field == FIELD_POWERUP2) v = g_pending.powerup[1];
    else if (field == FIELD_POWERUP3) v = g_pending.powerup[2];
    snprintf(out, n, "%s", v && *v ? v : "无");
}

static char *field_value(int field)
{
    if (field <= FIELD_SLOT_LAST) return g_pending.slot[field];
    if (field == FIELD_SHOVEL) return g_pending.shovel;
    if (field == FIELD_PLANT_FOOD) return g_pending.plant_food;
    if (field == FIELD_FAST_FORWARD) return g_pending.fast_forward;
    if (field == FIELD_COLLECT_SUN) return g_pending.collect_sun;
    if (field == FIELD_PAUSE) return g_pending.pause;
    if (field == FIELD_POWERUP1) return g_pending.powerup[0];
    if (field == FIELD_POWERUP2) return g_pending.powerup[1];
    if (field == FIELD_POWERUP3) return g_pending.powerup[2];
    return NULL;
}

static void field_set(int field, const char *value)
{
    char *v = field_value(field);
    if (v) snprintf(v, PVZ2_KEY_NAME_MAX, "%s", value ? value : "");
}

static void field_refresh(HWND field_hwnd, int field)
{
    char text[32];
    field_get(field, text, sizeof(text));
    SetWindowTextA(field_hwnd, text);
}

/* One key field: clicking it, or tabbing into it, asks for a key; leaving the
 * field cancels capture, Delete clears it, and a key another shortcut already has
 * is refused with the name of that shortcut. */
static LRESULT CALLBACK keyfield_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp,
                                      UINT_PTR id, DWORD_PTR ref)
{
    int field = -1;
    for (int i = 0; i < FIELD_COUNT; i++) if ((UINT_PTR)g_field_ids[i] == id) field = i;
    (void)ref;
    switch (msg) {
    case WM_GETDLGCODE: return DLGC_WANTALLKEYS | DLGC_WANTCHARS;
    case WM_LBUTTONDOWN:
        SetFocus(h);
        /* Fall through in case this field already has focus. */
    case WM_SETFOCUS:
        if (field >= 0 && g_capture < 0) {
            g_capture = field;
            SetWindowTextW(h, L"请按一个键…");
        }
        return 0;
    case WM_KILLFOCUS:
        if (field >= 0 && g_capture == field) {
            g_capture = -1;
            field_refresh(h, field);
        }
        break;
    case WM_CHAR: return 0;
    case WM_SYSKEYDOWN:
        if (wp != VK_F10 || GetKeyState(VK_MENU) < 0) break;
        /* Windows sends an unmodified F10 as a system key. */
    case WM_KEYDOWN: {
        if (field < 0 || g_capture != field) return 0;
        if (wp == VK_DELETE || wp == VK_BACK) {
            field_set(field, "");
            g_capture = -1;
            field_refresh(h, field);
            return 0;
        }
        char name[PVZ2_KEY_NAME_MAX];
        if (!pvz2_settings_key_name(wp, name, sizeof(name))) return 0;
        /* The field being edited is not "already used": pressing the same key
         * again is how a player keeps it. */
        char *own = field_value(field);
        char old[PVZ2_KEY_NAME_MAX];
        snprintf(old, sizeof(old), "%s", own ? own : "");
        if (own) *own = 0;
        const char *owner = pvz2_settings_key_owner(&g_pending, name);
        if (own) snprintf(own, PVZ2_KEY_NAME_MAX, "%s", old);
        if (owner) {
            char text[160];
            snprintf(text, sizeof(text), "按键 %s 已被「%s」占用。\n请换一个键。", name, owner);
            MessageBoxA(g_self, text, "PvZ2 Thyme 设置", MB_ICONINFORMATION | MB_OK);
            return 0;
        }
        field_set(field, name);
        g_capture = -1;
        field_refresh(h, field);
        return 0;
    }
    case WM_NCDESTROY: RemoveWindowSubclass(h, keyfield_proc, id); break;
    default: break;
    }
    return DefSubclassProc(h, msg, wp, lp);
}

static void key_row(HWND page, int field, int x, int y, int label_w, int key_w)
{
    /* The second column moves with half the extra width, and the key fields
     * widen a little with it (up to 120 units). */
    int col2 = x > 100;
    add_ruled(page, L"STATIC", field_label(field), 0, x, y + 3, label_w, 20, 0, col2 ? A_HALF : 0, 0);
    HWND e = add_ruled(page, L"EDIT", L"", WS_BORDER | ES_CENTER | ES_READONLY,
                       x + label_w + 8, y, key_w, 24, g_field_ids[field],
                       (col2 ? A_HALF : 0) | (key_w < 100 ? W_HALF : 0), 64);
    SetWindowSubclass(e, keyfield_proc, (UINT_PTR)g_field_ids[field], 0);
    field_refresh(e, field);
}

static void build_keyboard_page(HWND p)
{
    add_ruled(p, L"BUTTON", L"种子包", BS_GROUPBOX, 10, 8, 500, 168, 0, W_FULL, 0);
    /* Two columns of five: packets 1-5 at the left, 6-10 at the right. */
    for (int i = 0; i < PVZ2_SLOT_COUNT; i++)
        key_row(p, FIELD_SLOT0 + i, i < 5 ? 22 : 272, 32 + (i % 5) * 26, 96, 56);
    add_ruled(p, L"BUTTON", L"操作", BS_GROUPBOX, 10, 182, 500, 172, 0, W_FULL, 0);
    key_row(p, FIELD_SHOVEL, 22, 206, 96, 56);
    key_row(p, FIELD_PLANT_FOOD, 22, 234, 96, 56);
    key_row(p, FIELD_FAST_FORWARD, 22, 262, 96, 56);
    key_row(p, FIELD_PAUSE, 22, 290, 96, 56);
    key_row(p, FIELD_POWERUP1, 272, 206, 96, 56);
    key_row(p, FIELD_POWERUP2, 272, 234, 96, 56);
    key_row(p, FIELD_POWERUP3, 272, 262, 96, 56);
    key_row(p, FIELD_COLLECT_SUN, 22, 320, 346, 100);
    add_ruled(p, L"STATIC", L"点击按键框，然后按下想要的键：字母、数字、标点、空格、Tab、Esc、方向键或 F1–F12。离开按键框取消，Delete 清除。一个键只能属于一个快捷键。",
              0, 22, 364, 476, 48, 0, W_FULL, 204);
    /* At the right, and at the foot of the page when the page is taller. */
    add_ruled(p, L"BUTTON", L"恢复默认", BS_PUSHBUTTON, 390, 418, 120, 26, ID_RESTORE,
              A_RIGHT | A_BOTTOM, 0);
}

static void pointer_page_label(void)
{
    if (!g_page[GAMEPLAY]) return;
    HWND label = GetDlgItem(g_page[GAMEPLAY], ID_CROSS_VALUE);
    if (!label) return;
    wchar_t text[16];
    swprintf(text, sizeof(text) / sizeof(text[0]), L"%d%%", g_pending.cursor_cross_brightness);
    SetWindowTextW(label, text);
}

static void build_pointer_page(HWND p)
{
    add_ruled(p, L"BUTTON", L"游戏中", BS_GROUPBOX, 10, 8, 500, 116, 0, W_FULL, 0);
    HWND keys = add(p, L"BUTTON", L"在关卡中显示按键", BS_AUTOCHECKBOX, 24, 30, 440, 22, ID_SHOW_KEYS);
    SendMessageW(keys, BM_SETCHECK, g_pending.show_level_keys ? BST_CHECKED : BST_UNCHECKED, 0);
    add_ruled(p, L"STATIC", L"「在关卡中显示按键」会在每个控件的角落标出对应按键，用游戏自带的字体绘制（种子包、铲子、快进、植物食物和关卡强化道具）；默认开启。",
              0, 24, 60, 460, 54, 0, W_FULL, 220);
    add_ruled(p, L"BUTTON", L"指针", BS_GROUPBOX, 10, 134, 500, 176, 0, W_FULL, 0);
    HWND show = add(p, L"BUTTON", L"在指针处显示选中的植物", BS_AUTOCHECKBOX,
                    24, 158, 440, 22, ID_SHOW_CURSOR);
    SendMessageW(show, BM_SETCHECK, g_pending.show_cursor_plant ? BST_CHECKED : BST_UNCHECKED, 0);
    add(p, L"STATIC", L"十字标记亮度", 0, 24, 206, 140, 20, 0);
    /* The slider takes the extra width; its percentage stays at the right. */
    HWND bar = add_ruled(p, L"msctls_trackbar32", L"", TBS_HORZ | TBS_NOTICKS,
                         180, 200, 220, 32, ID_CROSS_BRIGHTNESS, W_FULL, 0);
    SendMessageW(bar, TBM_SETRANGE, TRUE, MAKELONG(0, 100));
    SendMessageW(bar, TBM_SETPOS, TRUE, g_pending.cursor_cross_brightness);
    add_ruled(p, L"STATIC", L"", 0, 410, 206, 60, 20, ID_CROSS_VALUE, A_RIGHT, 0);
    add_ruled(p, L"STATIC", L"手中的植物、铲子或植物食物会跟随指针，就像在手指下一样，十字标记指出它将落下的格子；不能种植的地方不显示十字。「十字标记亮度」决定十字的亮度，默认 45%。",
              0, 24, 238, 460, 60, 0, W_FULL, 220);
    add_ruled(p, L"BUTTON", L"键盘选种子与铲子", BS_GROUPBOX, 10, 320, 500, 112, 0, W_FULL, 0);
    add(p, L"STATIC", L"种植时机：", 0, 24, 346, 120, 22, 0);
    HWND plant = add(p, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL,
                     180, 342, 160, 100, ID_PLANT_ON);
    SendMessageW(plant, CB_ADDSTRING, 0, (LPARAM)L"松开时");
    SendMessageW(plant, CB_ADDSTRING, 0, (LPARAM)L"按下时");
    SendMessageW(plant, CB_SETCURSEL, g_pending.plant_on_press, 0);
    add_ruled(p, L"STATIC", L"默认是松开时。按下时会在键盘选好后立刻用点击种植；从种子包拖动不受影响。",
              0, 24, 376, 460, 42, 0, W_FULL, 220);
    pointer_page_label();

}

static void mode_refresh(HWND p)
{
    CheckRadioButton(p, ID_FIXED_SHAPE, ID_ADAPT_SHAPE,
                     g_pending.adapt_shape ? ID_ADAPT_SHAPE : ID_FIXED_SHAPE);
    ShowWindow(GetDlgItem(p, ID_ASPECT), g_pending.adapt_shape ? SW_HIDE : SW_SHOW);
    ShowWindow(GetDlgItem(p, ID_ASPECT_LABEL), g_pending.adapt_shape ? SW_HIDE : SW_SHOW);
    SetWindowTextW(GetDlgItem(p, ID_MODE_FOOTER), g_pending.adapt_shape ?
        L"窗口可以是 4:3 到 2.4:1 之间的任意形状，游戏按窗口形状开局。游戏只排版一次，改形状后画面会保持旧形状、带黑边：\u21BB 会存档并按新形状重启，\u2715 裁掉黑边。实验性功能。「窗口大小」把窗口锁定为所填像素数，画面一一对应、绝不拉伸变形；「可调」保留可拖拽的边框。" :
        L"窗口保持一种形状，游戏填满它，大小随意。新形状要等游戏重启才生效：点角落的 \u21BB 立刻重启（先存档），\u2715 裁掉黑边并保持当前形状到下次启动。「当前显示器」是游戏所在显示器的形状，全屏时没有黑边。「窗口大小」把窗口锁定为所填像素数，画面一一对应、绝不拉伸变形；「可调」保留可拖拽的边框。");
    /* The footer's height and the rows below it follow its wrapped text, which
     * the page layout measures at the page's current width. */
    SendMessageW(p, WM_SIZE, SIZE_RESTORED, 0);
}

/* A control's width at `dw` extra units of page width (in pixels), by its rule. */
static int item_width(const item *it, int dw)
{
    int grow = it->rule & W_FULL ? dw : it->rule & W_HALF ? dw / 2 : 0;
    if (it->cap && grow > S(it->cap)) grow = S(it->cap);
    return S(it->w) + grow;
}

/* Hiding the aspect row removes its space, and neither mode leaves a
 * fixed-height plaque: the footer is measured in the message font at its real
 * width and the rows below follow it. Called by the page layout, before it
 * places the controls. */
static void general_vertical(HWND p, int dw)
{
    item *footer = item_of(GENERAL, ID_MODE_FOOTER);
    if (!footer) return;
    int w = item_width(footer, dw);
    wchar_t text[512];
    GetWindowTextW(footer->h, text, 512);
    HDC dc = GetDC(p);
    HGDIOBJ old = SelectObject(dc, g_font);
    RECT measured = { 0, 0, w, 0 };
    DrawTextW(dc, text, -1, &measured, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
    SelectObject(dc, old);
    ReleaseDC(p, dc);
    int dpi = (int)GetDpiForWindow(g_self);
    /* The size row takes the slot the footer used to have (the aspect row's
     * slot in Fixed mode, the free one under Mode in Adapt), and the footer
     * follows it. */
    int size_y = g_pending.adapt_shape ? 72 : 112;
    int y = size_y + 40;
    int height = (measured.bottom * 96 + dpi - 1) / dpi;      /* back to 96-dpi units */
    int bottom = y + height + 16;
    footer->y = y;
    footer->ht = height;
    item *it;
    if ((it = item_of(GENERAL, ID_SIZE_LABEL))) it->y = size_y + 6;
    if ((it = item_of(GENERAL, ID_SIZE_COMBO))) it->y = size_y;
    if ((it = item_of(GENERAL, ID_SIZE_X))) it->y = size_y + 6;
    if ((it = item_of(GENERAL, ID_SIZE_W))) it->y = size_y + 2;
    if ((it = item_of(GENERAL, ID_SIZE_H))) it->y = size_y + 2;
    if ((it = item_of(GENERAL, ID_WINDOW_GROUP))) { it->y = 8; it->ht = bottom - 8; }
    if ((it = item_of(GENERAL, ID_START_FULL))) it->y = bottom + 20;
    if ((it = item_of(GENERAL, ID_CONFIRM_QUIT))) it->y = bottom + 62;
    if ((it = item_of(GENERAL, ID_QUIT_FOOTER))) it->y = bottom + 98;
    if ((it = item_of(GENERAL, ID_AA_GROUP))) it->y = bottom + 168;
    if ((it = item_of(GENERAL, ID_AA_LABEL))) it->y = bottom + 192;
    if ((it = item_of(GENERAL, ID_AA_COMBO))) it->y = bottom + 188;
    if ((it = item_of(GENERAL, ID_AA_FOOTER))) it->y = bottom + 222;
}

/* The locked window sizes the list offers: 0x0 is "any size", the rest are
 * whole pixels of the window's client area. Custom keeps whatever the two
 * fields say. */
static const struct { int w, h; } g_size_presets[] = {
    { 0, 0 }, { 1280, 720 }, { 1600, 900 }, { 1920, 1080 }, { 2560, 1440 }
};
#define SIZE_PRESET_COUNT ((int)(sizeof(g_size_presets) / sizeof(g_size_presets[0])))
#define SIZE_CUSTOM       SIZE_PRESET_COUNT

/* The fields and the list agree with g_pending: a preset fills the fields, a
 * lock that is none of them is Custom with its own numbers, and no lock at all
 * greys the fields out. */
static void size_refresh(HWND p)
{
    HWND combo = GetDlgItem(p, ID_SIZE_COMBO);
    HWND ew = GetDlgItem(p, ID_SIZE_W), eh = GetDlgItem(p, ID_SIZE_H);
    if (!combo || !ew || !eh) return;
    int sel = 0;
    for (int i = 1; i < SIZE_PRESET_COUNT; i++)
        if (g_pending.fixed_width == g_size_presets[i].w && g_pending.fixed_height == g_size_presets[i].h)
            sel = i;
    if (g_pending.fixed_width > 0 && sel == 0) sel = SIZE_CUSTOM;
    SendMessageW(combo, CB_SETCURSEL, sel, 0);
    wchar_t num[16];
    if (g_pending.fixed_width > 0) {
        swprintf(num, 16, L"%d", g_pending.fixed_width);
        SetWindowTextW(ew, num);
        swprintf(num, 16, L"%d", g_pending.fixed_height);
        SetWindowTextW(eh, num);
    } else {
        SetWindowTextW(ew, L"");
        SetWindowTextW(eh, L"");
    }
    EnableWindow(ew, g_pending.fixed_width > 0);
    EnableWindow(eh, g_pending.fixed_width > 0);
}

static void size_fields_read(HWND p)
{
    wchar_t buf[16];
    GetWindowTextW(GetDlgItem(p, ID_SIZE_W), buf, 16);
    int w = _wtoi(buf);
    GetWindowTextW(GetDlgItem(p, ID_SIZE_H), buf, 16);
    int h = _wtoi(buf);
    if (w >= 320 && w <= 7680 && h >= 240 && h <= 4320) {
        g_pending.fixed_width = w;
        g_pending.fixed_height = h;
    }
}

static void build_general_page(HWND p)
{
    add_ruled(p, L"BUTTON", L"窗口", BS_GROUPBOX, 10, 8, 500, 242, ID_WINDOW_GROUP, W_FULL, 0);
    add(p, L"STATIC", L"模式", 0, 24, 36, 120, 22, 0);
    add(p, L"BUTTON", L"固定", BS_AUTORADIOBUTTON | WS_GROUP, 180, 32, 100, 24, ID_FIXED_SHAPE);
    add(p, L"BUTTON", L"自适应", BS_AUTORADIOBUTTON, 292, 32, 100, 24, ID_ADAPT_SHAPE);
    add(p, L"STATIC", L"画面比例", 0, 24, 78, 140, 22, ID_ASPECT_LABEL);
    /* The list grows with the window, but not past a width that reads well. */
    HWND combo = add_ruled(p, WC_COMBOBOXW, L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
                           180, 72, 302, 240, ID_ASPECT, W_FULL, 150);
    MONITORINFO mi = { .cbSize = sizeof(mi) };
    GetMonitorInfoW(MonitorFromWindow(g_owner, MONITOR_DEFAULTTONEAREST), &mi);
    double a = (double)(mi.rcMonitor.right - mi.rcMonitor.left) / (mi.rcMonitor.bottom - mi.rcMonitor.top);
    const double ratios[] = { 16.0/9, 1.6, 1.5, 4.0/3, 21.0/9 };
    const wchar_t *ratio_names[] = { L"16:9", L"16:10", L"3:2", L"4:3", L"21:9" };
    wchar_t shape[32], display[80];
    swprintf(shape, 32, L"%.2f:1", a);
    for (int i = 0; i < 5; i++)
        if (a / ratios[i] > .985 && a / ratios[i] < 1.015) swprintf(shape, 32, L"%ls", ratio_names[i]);
    swprintf(display, 80, L"当前显示器（%ls）", shape);
    const wchar_t *names[] = { display, L"游戏原生（2.17:1）", L"────────────────", L"16:9", L"16:10", L"3:2", L"4:3", L"21:9" };
    for (int i = 0; i < 8; i++) {
        SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)names[i]);
        if (!strcmp(g_aspect_tags[i], g_pending.fixed_aspect)) SendMessageW(combo, CB_SETCURSEL, i, 0);
    }
    /* The locked window size: a preset, or the two fields for one of your own.
     * general_vertical moves the row under Mode in Adapt mode, where the aspect
     * row is hidden. */
    add(p, L"STATIC", L"窗口大小", 0, 24, 118, 140, 22, ID_SIZE_LABEL);
    HWND size = add(p, WC_COMBOBOXW, L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
                    180, 112, 158, 240, ID_SIZE_COMBO);
    const wchar_t *size_names[] = {
        L"可调（任意大小）", L"1280 × 720", L"1600 × 900",
        L"1920 × 1080", L"2560 × 1440", L"自定义…"
    };
    for (int i = 0; i <= SIZE_CUSTOM; i++)
        SendMessageW(size, CB_ADDSTRING, 0, (LPARAM)size_names[i]);
    add(p, L"EDIT", L"", WS_BORDER | ES_CENTER | ES_NUMBER, 344, 114, 48, 22, ID_SIZE_W);
    add(p, L"STATIC", L"×", 0, 394, 118, 12, 22, ID_SIZE_X);
    add(p, L"EDIT", L"", WS_BORDER | ES_CENTER | ES_NUMBER, 408, 114, 48, 22, ID_SIZE_H);
    size_refresh(p);
    add_ruled(p, L"STATIC", L"", 0, 24, 120, 460, 112, ID_MODE_FOOTER, W_FULL, 220);
    HWND full = add(p, L"BUTTON", L"启动时全屏", BS_AUTOCHECKBOX, 24, 276, 440, 24, ID_START_FULL);
    SendMessageW(full, BM_SETCHECK, g_pending.start_fullscreen ? BST_CHECKED : BST_UNCHECKED, 0);
    HWND confirm = add(p, L"BUTTON", L"退出前确认", BS_AUTOCHECKBOX, 24, 318, 440, 24, ID_CONFIRM_QUIT);
    SendMessageW(confirm, BM_SETCHECK, g_pending.confirm_quit ? BST_CHECKED : BST_UNCHECKED, 0);
    add_ruled(p, L"STATIC", L"关窗口或按 Alt+F4 会存档并退出。想暂停并保留进度就最小化。开启此项后，退出前会先询问。",
              0, 24, 354, 460, 58, ID_QUIT_FOOTER, W_FULL, 220);
    /* Last on General, as on the Mac; general_vertical places it under the
     * quit footer. */
    add_ruled(p, L"BUTTON", L"画质", BS_GROUPBOX, 10, 424, 500, 88, ID_AA_GROUP, W_FULL, 0);
    add(p, L"STATIC", L"抗锯齿强度", 0, 24, 450, 140, 22, ID_AA_LABEL);
    HWND aa = add(p, WC_COMBOBOXW, L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
                  180, 446, 220, 240, ID_AA_COMBO);
    const wchar_t *aa_names[] = {
        L"自动（推荐）", L"关闭（100%）", L"125%", L"150%", L"200%", L"250%", L"300%"
    };
    static const int aa_values[] = { 0, 100, 125, 150, 200, 250, 300 };
    /* A hand-edited value lands on the nearest offered row; 0 (auto) is its own
     * row and always wins ties against 100. */
    int aa_sel = 0, aa_best = 1000;
    for (int i = 0; i < 7; i++) {
        SendMessageW(aa, CB_ADDSTRING, 0, (LPARAM)aa_names[i]);
        int d = aa_values[i] - g_pending.render_scale;
        if (d < 0) d = -d;
        if (g_pending.render_scale == 0 ? i == 0 : d < aa_best) {
            aa_best = d;
            aa_sel = i;
        }
    }
    SendMessageW(aa, CB_SETCURSEL, aa_sel, 0);
    add_ruled(p, L"STATIC", L"抗锯齿（超采样）让游戏以更高分辨率绘制、再平滑缩回窗口，数值越高画面越平滑、字体越清晰，也越吃显卡。100% 是不缩放；「自动」按显卡预算取最大。改动立即生效。",
              0, 24, 476, 460, 32, ID_AA_FOOTER, W_FULL, 220);
    mode_refresh(p);
}

static void about_refresh_check_time(HWND page)
{
    HWND label = GetDlgItem(page, ID_LAST_CHECK);
    if (!label) return;
    long long t = pvz2_updates_last_check();
    wchar_t text[96];
    if (t <= 0) {
        wcscpy(text, L"上次检查：从未");
    } else {
        time_t tt = (time_t)t;
        struct tm *tmv = localtime(&tt);
        if (!tmv)
            wcscpy(text, L"上次检查：从未");
        else
            swprintf(text, 96, L"上次检查：%d/%02d/%02d %02d:%02d",
                     tmv->tm_year + 1900, tmv->tm_mon + 1, tmv->tm_mday,
                     tmv->tm_hour, tmv->tm_min);
    }
    SetWindowTextW(label, text);
}

static void build_about_page(HWND p)
{
    add(p, L"STATIC", L"PvZ2 Thyme", 0, 24, 20, 460, 24, 0);
    add(p, L"STATIC", L"版本 " L"" PVZ2_APP_VERSION, 0, 24, 50, 460, 20, 0);
    add_ruled(p, L"STATIC", L"植物大战僵尸2：PvZ2 Thyme，Windows 版——游戏自己的 Android 代码，通过 Direct3D 11 绘制。",
              0, 24, 80, 460, 42, 0, W_FULL, 220);
    int y = 138;
    if (pvz2_updates_configured()) {
        /* The Mac's Updates section, word for word, with its own last check
         * time; the portable build has no updater, so nothing here. */
        add_ruled(p, L"BUTTON", L"更新", BS_GROUPBOX, 10, y, 500, 120, 0, W_FULL, 0);
        HWND auto_check = add(p, L"BUTTON", L"自动检查更新", BS_AUTOCHECKBOX,
                              24, y + 24, 440, 22, ID_AUTOMATIC_UPDATES);
        SendMessageW(auto_check, BM_SETCHECK, g_pending.automatic_updates ? BST_CHECKED : BST_UNCHECKED, 0);
        add_ruled(p, L"STATIC", L"", 0, 24, y + 52, 340, 20, ID_LAST_CHECK, W_FULL, 0);
        add_ruled(p, L"BUTTON", L"立即检查", BS_PUSHBUTTON, 382, y + 48, 112, 26, ID_CHECK_NOW, A_RIGHT, 0);
        add_ruled(p, L"STATIC", L"程序每天在 GitHub 上查一次新版本，安装前会先询问。存档和设置保持不变。",
                  0, 24, y + 80, 460, 34, 0, W_FULL, 220);
        y += 130;
    }
    add_ruled(p, L"STATIC", L"存档、游戏文件和日志可以在「文件」页面里管理。",
              0, 24, y, 460, 34, 0, W_FULL, 220);
    about_refresh_check_time(p);
}

/* ------------------------------------------------ the Files page */

#define FILE_PATH_MAX 2048

static char g_save_dir[FILE_PATH_MAX];
static wchar_t g_save_dir_w[FILE_PATH_MAX];
static char g_game_dir[FILE_PATH_MAX];
static wchar_t g_game_dir_w[FILE_PATH_MAX];
static char g_data_dir[FILE_PATH_MAX];
static wchar_t g_data_dir_w[FILE_PATH_MAX];
static wchar_t g_apk_path_w[FILE_PATH_MAX];
static wchar_t g_obb_path_w[FILE_PATH_MAX];
static wchar_t g_obb_name_w[128];

static void utf8_to_wide(const char *s, wchar_t *out, int n)
{
    if (!out || n <= 0) return;
    if (!s || !MultiByteToWideChar(CP_UTF8, 0, s, -1, out, n)) out[0] = 0;
}

static void wide_to_utf8(const wchar_t *s, char *out, int n)
{
    if (!out || n <= 0) return;
    if (!s || !WideCharToMultiByte(CP_UTF8, 0, s, -1, out, n, NULL, NULL)) out[0] = 0;
}

/* Join two parts with one backslash, turning '/' into '\' and dropping
 * repeated separators so the path shown to the player reads as a real
 * Windows path. */
static void join_win(char *out, size_t n, const char *a, const char *b)
{
    size_t len = 0;
    for (size_t i = 0; a && a[i] && len + 1 < n; i++)
        out[len++] = a[i] == '/' ? '\\' : a[i];
    while (len > 1 && out[len - 1] == '\\') len--;
    if (len + 1 < n) out[len++] = '\\';
    for (size_t i = 0; b && b[i] && len + 1 < n; i++) {
        char c = b[i] == '/' ? '\\' : b[i];
        if (c == '\\' && len > 0 && out[len - 1] == '\\') continue;
        out[len++] = c;
    }
    if (n) out[len < n ? len : n - 1] = 0;
}

static void join_win_w(wchar_t *out, size_t n, const wchar_t *a, const wchar_t *b)
{
    size_t len = 0;
    for (size_t i = 0; a && a[i] && len + 1 < n; i++)
        out[len++] = a[i] == L'/' ? L'\\' : a[i];
    while (len > 1 && out[len - 1] == L'\\') len--;
    if (len + 1 < n) out[len++] = L'\\';
    for (size_t i = 0; b && b[i] && len + 1 < n; i++) {
        wchar_t c = b[i] == L'/' ? L'\\' : b[i];
        if (c == L'\\' && len > 0 && out[len - 1] == L'\\') continue;
        out[len++] = c;
    }
    if (n) out[len < n ? len : n - 1] = 0;
}

/* The three folders the Files page shows: the save folder the game writes
 * pp.dat to, the Game folder beside the program, and the data folder with
 * pvz2.log. */
static void files_paths_init(void)
{
    join_win(g_save_dir, sizeof(g_save_dir), g_host.saves_dir ? g_host.saves_dir : ".",
             "sdcard\\Android\\data\\" PVZ2_PKG "\\files\\No_Backup");
    utf8_to_wide(g_save_dir, g_save_dir_w, FILE_PATH_MAX);

    wchar_t exe[FILE_PATH_MAX];
    if (!GetModuleFileNameW(NULL, exe, FILE_PATH_MAX)) wcscpy(exe, L".");
    wchar_t *slash = wcsrchr(exe, L'\\');
    if (!slash) slash = wcsrchr(exe, L'/');
    if (slash) *slash = 0;
    join_win_w(g_game_dir_w, FILE_PATH_MAX, exe, L"Game");
    wide_to_utf8(g_game_dir_w, g_game_dir, FILE_PATH_MAX);

    snprintf(g_data_dir, sizeof(g_data_dir), "%s", g_host.data_dir ? g_host.data_dir : ".");
    for (char *p = g_data_dir; *p; p++) if (*p == '/') *p = '\\';
    utf8_to_wide(g_data_dir, g_data_dir_w, FILE_PATH_MAX);

    utf8_to_wide(PVZ2_OBB_NAME, g_obb_name_w, 128);
    join_win_w(g_apk_path_w, FILE_PATH_MAX, g_game_dir_w, L"pvz2.apk");
    join_win_w(g_obb_path_w, FILE_PATH_MAX, g_game_dir_w, g_obb_name_w);
}

static void set_page_text_utf8(HWND page, int id, const char *text)
{
    HWND c = page ? GetDlgItem(page, id) : NULL;
    if (!c) return;
    wchar_t w[FILE_PATH_MAX];
    utf8_to_wide(text, w, FILE_PATH_MAX);
    SetWindowTextW(c, w);
}

static int file_size_wide(const wchar_t *path, ULONGLONG *size)
{
    WIN32_FILE_ATTRIBUTE_DATA fad;
    if (!GetFileAttributesExW(path, GetFileExInfoStandard, &fad)) return 0;
    if (fad.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) return 0;
    if (size) *size = ((ULONGLONG)fad.nFileSizeHigh << 32) | fad.nFileSizeLow;
    return 1;
}

static void files_refresh(void)
{
    HWND p = g_page[FILES];
    if (!p) return;
    set_page_text_utf8(p, ID_SAVE_PATH, g_save_dir);
    set_page_text_utf8(p, ID_GAME_PATH, g_game_dir);
    set_page_text_utf8(p, ID_DATA_PATH, g_data_dir);
    HWND apk = GetDlgItem(p, ID_APK_STATUS), obb = GetDlgItem(p, ID_OBB_STATUS);
    const wchar_t *paths[2] = { g_apk_path_w, g_obb_path_w };
    HWND labels[2] = { apk, obb };
    for (int i = 0; i < 2; i++) {
        if (!labels[i]) continue;
        wchar_t status[96];
        ULONGLONG size = 0;
        if (!file_size_wide(paths[i], &size)) wcscpy(status, L"未导入");
        else if (size != (ULONGLONG)(i ? PVZ2_OBB_SIZE : PVZ2_APK_SIZE)) wcscpy(status, L"文件大小不匹配");
        else {
            int tenths = (int)((size * 10 + 524288) / 1048576);
            swprintf(status, 96, L"已导入（%d.%d MB）", tenths / 10, tenths % 10);
        }
        SetWindowTextW(labels[i], status);
    }
}

static int mkdirs_wide(const wchar_t *path)
{
    wchar_t tmp[FILE_PATH_MAX];
    if (!path || !*path || wcslen(path) >= FILE_PATH_MAX) return 0;
    wcscpy(tmp, path);
    for (wchar_t *p = tmp; *p; p++) if (*p == L'/') *p = L'\\';
    while (wcslen(tmp) > 1 && tmp[wcslen(tmp) - 1] == L'\\') tmp[wcslen(tmp) - 1] = 0;
    wchar_t *start = tmp;
    if (tmp[0] && tmp[1] == L':') start = tmp + 2;
    for (wchar_t *p = start; *p; p++) {
        if (*p != L'\\') continue;
        if (p == tmp || p[-1] == L'\\' || p[-1] == L':') continue;
        wchar_t saved = *p;
        *p = 0;
        CreateDirectoryW(tmp, NULL);
        *p = saved;
    }
    if (CreateDirectoryW(tmp, NULL)) return 1;
    DWORD e = GetLastError();
    if (e == ERROR_ALREADY_EXISTS) {
        DWORD a = GetFileAttributesW(tmp);
        return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
    }
    return 0;
}

static DWORD copy_replace_wide(const wchar_t *src, const wchar_t *dst)
{
    HCURSOR old = SetCursor(LoadCursorW(NULL, (LPCWSTR)IDC_WAIT));
    BOOL ok = CopyFileW(src, dst, FALSE);
    DWORD err = ok ? 0 : GetLastError();
    SetCursor(old);
    return err;
}

static int same_path_wide(const wchar_t *a, const wchar_t *b)
{
    wchar_t fa[FILE_PATH_MAX], fb[FILE_PATH_MAX];
    DWORD la = GetFullPathNameW(a, FILE_PATH_MAX, fa, NULL);
    DWORD lb = GetFullPathNameW(b, FILE_PATH_MAX, fb, NULL);
    if (!la || !lb || la >= FILE_PATH_MAX || lb >= FILE_PATH_MAX) return _wcsicmp(a, b) == 0;
    return _wcsicmp(fa, fb) == 0;
}

static void file_error(HWND owner, const wchar_t *what, const wchar_t *path, DWORD err)
{
    wchar_t msg[FILE_PATH_MAX + 512];
    wchar_t sys[256] = L"";
    if (err)
        FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, err, 0,
                       sys, 256, NULL);
    size_t n = wcslen(sys);
    while (n && (sys[n - 1] == L'\n' || sys[n - 1] == L'\r' || sys[n - 1] == L' ')) sys[--n] = 0;
    if (err)
        swprintf(msg, FILE_PATH_MAX + 512, L"%ls失败：\n%ls\n\n%ls（错误 %lu）",
                 what, path, sys, (unsigned long)err);
    else
        swprintf(msg, FILE_PATH_MAX + 512, L"%ls失败：\n%ls", what, path);
    MessageBoxW(owner, msg, L"PvZ2 Thyme 设置", MB_OK | MB_ICONERROR);
}

static void open_folder_wide(HWND owner, const wchar_t *path, int create)
{
    if (create) mkdirs_wide(path);
    INT_PTR r = (INT_PTR)ShellExecuteW(owner, L"open", path, NULL, NULL, SW_SHOWNORMAL);
    if (r <= 32) {
        wchar_t msg[FILE_PATH_MAX + 256];
        swprintf(msg, FILE_PATH_MAX + 256, L"无法打开文件夹：\n%ls", path);
        MessageBoxW(owner, msg, L"PvZ2 Thyme 设置", MB_OK | MB_ICONERROR);
    }
}

static int pick_file_wide(HWND owner, const wchar_t *title, const wchar_t *filter,
                          const wchar_t *def_ext, int save, const wchar_t *suggested,
                          wchar_t *out, DWORD out_chars)
{
    OPENFILENAMEW ofn;
    memset(&ofn, 0, sizeof(ofn));
    out[0] = 0;
    if (suggested) {
        wcsncpy(out, suggested, out_chars - 1);
        out[out_chars - 1] = 0;
    }
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = filter;
    ofn.lpstrFile = out;
    ofn.nMaxFile = out_chars;
    ofn.lpstrTitle = title;
    ofn.lpstrDefExt = def_ext;
    ofn.Flags = OFN_EXPLORER | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY |
                (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    return save ? GetSaveFileNameW(&ofn) : GetOpenFileNameW(&ofn);
}

static const wchar_t k_filter_save_import[] =
    L"存档文件 (pp.dat, *.dat)\0" L"*.dat\0" L"所有文件 (*.*)\0" L"*.*\0";
static const wchar_t k_filter_save_export[] =
    L"存档文件 (pp.dat)\0" L"pp.dat\0" L"所有文件 (*.*)\0" L"*.*\0";
static const wchar_t k_filter_apk[] =
    L"APK 文件 (*.apk)\0" L"*.apk\0" L"所有文件 (*.*)\0" L"*.*\0";
static const wchar_t k_filter_obb[] =
    L"OBB 数据文件 (*.obb)\0" L"*.obb\0" L"所有文件 (*.*)\0" L"*.*\0";

static void import_save_file(HWND h)
{
    wchar_t src[FILE_PATH_MAX];
    if (!pick_file_wide(h, L"选择要导入的存档 (pp.dat)", k_filter_save_import, L"dat", 0,
                        NULL, src, FILE_PATH_MAX))
        return;
    wchar_t dst[FILE_PATH_MAX];
    join_win_w(dst, FILE_PATH_MAX, g_save_dir_w, L"pp.dat");
    if (same_path_wide(src, dst)) {
        MessageBoxW(h, L"所选文件就是当前的存档文件，无需导入。", L"PvZ2 Thyme 设置",
                    MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (file_size_wide(dst, NULL)) {
        int r = MessageBoxW(h,
            L"存档文件夹里已经有 pp.dat。\n\n覆盖原存档可能导致原存档丢失！\n\n确定要用所选文件覆盖原存档吗？",
            L"覆盖原存档", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
        if (r != IDYES) return;
    }
    if (!mkdirs_wide(g_save_dir_w)) {
        file_error(h, L"创建存档文件夹", g_save_dir_w, 0);
        return;
    }
    DWORD err = copy_replace_wide(src, dst);
    if (err) {
        file_error(h, L"导入存档", dst, err);
        return;
    }
    wchar_t msg[FILE_PATH_MAX + 256];
    swprintf(msg, FILE_PATH_MAX + 256, L"已导入存档：\n%ls\n\n重新启动游戏后生效。", dst);
    MessageBoxW(h, msg, L"PvZ2 Thyme 设置", MB_OK | MB_ICONINFORMATION);
}

static void export_save_file(HWND h)
{
    wchar_t src[FILE_PATH_MAX];
    join_win_w(src, FILE_PATH_MAX, g_save_dir_w, L"pp.dat");
    if (!file_size_wide(src, NULL)) {
        wchar_t msg[FILE_PATH_MAX + 256];
        swprintf(msg, FILE_PATH_MAX + 256, L"没有找到存档文件：\n%ls\n\n请先启动游戏并保存一次进度。", src);
        MessageBoxW(h, msg, L"PvZ2 Thyme 设置", MB_OK | MB_ICONWARNING);
        return;
    }
    wchar_t dst[FILE_PATH_MAX];
    if (!pick_file_wide(h, L"导出存档 pp.dat", k_filter_save_export, L"dat", 1, L"pp.dat",
                        dst, FILE_PATH_MAX))
        return;
    if (same_path_wide(src, dst)) {
        MessageBoxW(h, L"不能把存档导出到它自己所在的位置，请换一个文件夹或文件名。",
                    L"PvZ2 Thyme 设置", MB_OK | MB_ICONWARNING);
        return;
    }
    DWORD err = copy_replace_wide(src, dst);
    if (err) {
        file_error(h, L"导出存档", dst, err);
        return;
    }
    wchar_t msg[FILE_PATH_MAX + 256];
    swprintf(msg, FILE_PATH_MAX + 256, L"已导出存档：\n%ls", dst);
    MessageBoxW(h, msg, L"PvZ2 Thyme 设置", MB_OK | MB_ICONINFORMATION);
}

/* Verify the exact input build using Win32 file handles, including Unicode paths. */
static int verify_game_file(const wchar_t *path, int is_obb)
{
    const char *expected = is_obb ? PVZ2_OBB_SHA256 : PVZ2_APK_SHA256;
    const LONGLONG expected_size = is_obb ? PVZ2_OBB_SIZE : PVZ2_APK_SIZE;
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                              FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (file == INVALID_HANDLE_VALUE) return 0;
    LARGE_INTEGER size;
    BCRYPT_ALG_HANDLE alg = NULL;
    BCRYPT_HASH_HANDLE hash = NULL;
    BYTE *buffer = NULL, *object = NULL;
    DWORD object_size = 0, got = 0;
    LONGLONG total = 0;
    int ok = 0;
    if (!GetFileSizeEx(file, &size) || size.QuadPart != expected_size) goto done;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, NULL, 0) < 0) goto done;
    if (BCryptGetProperty(alg, BCRYPT_OBJECT_LENGTH, (PUCHAR)&object_size, sizeof(object_size), &got, 0) < 0) goto done;
    object = HeapAlloc(GetProcessHeap(), 0, object_size);
    buffer = HeapAlloc(GetProcessHeap(), 0, 1 << 20);
    if (!object || !buffer || BCryptCreateHash(alg, &hash, object, object_size, NULL, 0, 0) < 0) goto done;
    do {
        if (!ReadFile(file, buffer, 1 << 20, &got, NULL)) goto done;
        if (got && BCryptHashData(hash, buffer, got, 0) < 0) goto done;
        total += got;
    } while (got);
    BYTE digest[32];
    char hex[65];
    if (total != expected_size || BCryptFinishHash(hash, digest, sizeof(digest), 0) < 0) goto done;
    for (int i = 0; i < 32; i++) snprintf(hex + 2 * i, 3, "%02x", digest[i]);
    ok = !_stricmp(hex, expected);
done:
    if (hash) BCryptDestroyHash(hash);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    if (buffer) HeapFree(GetProcessHeap(), 0, buffer);
    if (object) HeapFree(GetProcessHeap(), 0, object);
    CloseHandle(file);
    return ok;
}

static void import_game_file(HWND h, int is_obb)
{
    wchar_t src[FILE_PATH_MAX];
    const wchar_t *target = is_obb ? g_obb_name_w : L"pvz2.apk";
    const wchar_t *title = is_obb ? L"选择 Thyme 版 OBB" : L"选择 Thyme 版 APK";
    const wchar_t *filter = is_obb ? k_filter_obb : k_filter_apk;
    const wchar_t *what = is_obb ? L"导入 OBB" : L"导入 APK";
    const wchar_t *label = is_obb ? L"OBB" : L"APK";
    const wchar_t *ext = is_obb ? L"obb" : L"apk";
    if (!pick_file_wide(h, title, filter, ext, 0, NULL, src, FILE_PATH_MAX)) return;
    HCURSOR old = SetCursor(LoadCursorW(NULL, (LPCWSTR)IDC_WAIT));
    int valid = verify_game_file(src, is_obb);
    SetCursor(old);
    if (!valid) {
        MessageBoxW(h, L"文件校验失败，请选择 Thyme 1.0.thy 对应的 APK 或 OBB。", PVZ2_APP_NAME_W, MB_OK | MB_ICONERROR);
        return;
    }
    wchar_t dst[FILE_PATH_MAX];
    join_win_w(dst, FILE_PATH_MAX, g_game_dir_w, target);
    if (same_path_wide(src, dst)) {
        wchar_t msg[FILE_PATH_MAX + 128];
        swprintf(msg, FILE_PATH_MAX + 128, L"所选文件已经是 Game 文件夹里的 %ls。", target);
        MessageBoxW(h, msg, L"PvZ2 Thyme 设置", MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (!mkdirs_wide(g_game_dir_w)) {
        file_error(h, L"创建 Game 文件夹", g_game_dir_w, 0);
        return;
    }
    wchar_t temp[FILE_PATH_MAX];
    if (!GetTempFileNameW(g_game_dir_w, L"pvz", 0, temp)) {
        file_error(h, what, dst, GetLastError());
        return;
    }
    old = SetCursor(LoadCursorW(NULL, (LPCWSTR)IDC_WAIT));
    DWORD err = 0;
    if (!CopyFileW(src, temp, FALSE)) err = GetLastError();
    else if (!verify_game_file(temp, is_obb)) err = ERROR_CRC;
    else if (!MoveFileExW(temp, dst, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) err = GetLastError();
    DeleteFileW(temp);
    SetCursor(old);
    if (err) {
        file_error(h, what, dst, err);
        return;
    }
    files_refresh();
    wchar_t msg[FILE_PATH_MAX + 256];
    swprintf(msg, FILE_PATH_MAX + 256, L"已导入 %ls：\n%ls\n\n文件名已自动改为 %ls。", label, dst, target);
    MessageBoxW(h, msg, L"PvZ2 Thyme 设置", MB_OK | MB_ICONINFORMATION);
}

static void build_files_page(HWND p)
{
    /* 存档 */
    add_ruled(p, L"BUTTON", L"存档", BS_GROUPBOX, 10, 8, 500, 164, 0, W_FULL, 0);
    add(p, L"STATIC", L"存档文件夹", 0, 24, 30, 220, 20, 0);
    add_ruled(p, L"STATIC", L"", SS_PATHELLIPSIS | SS_NOPREFIX, 24, 52, 346, 20,
              ID_SAVE_PATH, W_FULL, 0);
    add_ruled(p, L"BUTTON", L"打开文件夹", BS_PUSHBUTTON, 382, 38, 112, 26, ID_OPEN_SAVES, A_RIGHT, 0);
    add(p, L"BUTTON", L"导入存档…", BS_PUSHBUTTON, 24, 84, 128, 28, ID_IMPORT_SAVE);
    add(p, L"BUTTON", L"导出存档…", BS_PUSHBUTTON, 162, 84, 128, 28, ID_EXPORT_SAVE);
    add_ruled(p, L"STATIC", L"存档文件为 pp.dat。导入会覆盖当前存档（覆盖前会确认，可能导致原存档丢失）；导出会把当前 pp.dat 另存一份。操作前请先退出游戏。",
              0, 24, 118, 462, 44, 0, W_FULL, 220);

    /* 导入游戏文件 */
    add_ruled(p, L"BUTTON", L"导入游戏文件", BS_GROUPBOX, 10, 180, 500, 188, 0, W_FULL, 0);
    add_ruled(p, L"STATIC", L"选择 Thyme 版 APK 和 OBB，程序会自动改名后复制到游戏旁的 Game 文件夹，不必手动改文件名。",
              0, 24, 202, 462, 36, 0, W_FULL, 220);
    add(p, L"STATIC", L"游戏 APK", 0, 24, 248, 100, 20, 0);
    add(p, L"STATIC", L"", 0, 130, 248, 240, 20, ID_APK_STATUS);
    add_ruled(p, L"BUTTON", L"选择 APK…", BS_PUSHBUTTON, 382, 244, 112, 26, ID_IMPORT_APK, A_RIGHT, 0);
    add(p, L"STATIC", L"游戏 OBB", 0, 24, 282, 100, 20, 0);
    add(p, L"STATIC", L"", 0, 130, 282, 240, 20, ID_OBB_STATUS);
    add_ruled(p, L"BUTTON", L"选择 OBB…", BS_PUSHBUTTON, 382, 278, 112, 26, ID_IMPORT_OBB, A_RIGHT, 0);
    add(p, L"STATIC", L"Game 文件夹", 0, 24, 316, 220, 20, 0);
    add_ruled(p, L"STATIC", L"", SS_PATHELLIPSIS | SS_NOPREFIX, 24, 338, 346, 20,
              ID_GAME_PATH, W_FULL, 0);
    add_ruled(p, L"BUTTON", L"打开文件夹", BS_PUSHBUTTON, 382, 322, 112, 26, ID_OPEN_GAME, A_RIGHT, 0);

    /* 游戏数据与日志 */
    add_ruled(p, L"BUTTON", L"游戏数据与日志", BS_GROUPBOX, 10, 376, 500, 66, 0, W_FULL, 0);
    add(p, L"STATIC", L"pvz2.log 与游戏数据所在文件夹", 0, 24, 394, 250, 20, 0);
    add_ruled(p, L"STATIC", L"", SS_PATHELLIPSIS | SS_NOPREFIX, 24, 416, 346, 18,
              ID_DATA_PATH, W_FULL, 0);
    add_ruled(p, L"BUTTON", L"打开文件夹", BS_PUSHBUTTON, 382, 394, 112, 26, ID_OPEN_DATA, A_RIGHT, 0);
}

static void show_page(int i)
{
    for (int j = 0; j < PAGE_COUNT; j++) ShowWindow(g_page[j], j == i ? SW_SHOW : SW_HIDE);
    if (i == ABOUT && g_page[ABOUT]) about_refresh_check_time(g_page[ABOUT]);
    if (i == FILES && g_page[FILES]) files_refresh();
}

/* Place one page's controls for the page's current size. Controls sit at their
 * minimum-size positions, plus what their rule takes of the extra width; the
 * extra is whatever the page is wider than the minimum one (never negative: a
 * page that is too narrow scrolls, as it always did). */
static void page_layout(int i)
{
    HWND p = g_page[i];
    if (!p || !g_item_count[i]) return;
    RECT r;
    GetClientRect(p, &r);
    int dw = r.right - S(PAGE_BASE_W + 20);
    if (dw < 0) dw = 0;
    int sx = GetScrollPos(p, SB_HORZ), sy = GetScrollPos(p, SB_VERT);
    if (i == GENERAL) general_vertical(p, dw);
    HDWP dwp = BeginDeferWindowPos(g_item_count[i]);
    for (int k = 0; k < g_item_count[i] && dwp; k++) {
        const item *it = &g_items[i][k];
        /* The second column drifts right with the window, but only so far: past
         * that the two columns would read as unrelated. */
        int half = dw / 2 > S(120) ? S(120) : dw / 2;
        int x = S(it->x) + (it->rule & A_RIGHT ? dw : it->rule & A_HALF ? half : 0);
        int y = S(it->y), h = S(it->ht);
        if ((it->rule & A_BOTTOM) && r.bottom - S(12) - h > y) y = r.bottom - S(12) - h;
        dwp = DeferWindowPos(dwp, it->h, NULL, x - sx, y - sy, item_width(it, dw), h,
                             SWP_NOZORDER | SWP_NOACTIVATE);
    }
    if (dwp) EndDeferWindowPos(dwp);
    /* Controls that moved must repaint where they are now. */
    RedrawWindow(p, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

/* The smallest size the window may have: the client area it opens with, at the
 * window's DPI, plus its frame; never more than the screen it is on holds. */
static void min_window_size(HWND h, int *w, int *ht)
{
    UINT dpi = GetDpiForWindow(h);
    if (!dpi) dpi = 96;
    RECT r = { 0, 0, MulDiv(MIN_CLIENT_W, dpi, 96), MulDiv(MIN_CLIENT_H, dpi, 96) };
    AdjustWindowRectExForDpi(&r, SETTINGS_STYLE, FALSE, 0, dpi);
    *w = r.right - r.left;
    *ht = r.bottom - r.top;
    MONITORINFO mi = { .cbSize = sizeof(mi) };
    if (GetMonitorInfoW(MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST), &mi)) {
        if (*w > mi.rcWork.right - mi.rcWork.left) *w = mi.rcWork.right - mi.rcWork.left;
        if (*ht > mi.rcWork.bottom - mi.rcWork.top) *ht = mi.rcWork.bottom - mi.rcWork.top;
    }
}

static void layout(HWND h)
{
    RECT rc;
    GetClientRect(h, &rc);
    if (IsIconic(h) || rc.right <= 0 || rc.bottom <= 0) return;
    /* The tab area fills the window above the buttons; the buttons keep to the
     * bottom right. */
    int bw = S(80), bh = S(26), gap = S(8);
    int x = rc.right - S(10) - bw;
    int y = rc.bottom - S(8) - bh;
    HDWP dwp = BeginDeferWindowPos(8);
    if (g_tabs && dwp) {
        dwp = DeferWindowPos(dwp, g_tabs, NULL, S(10), S(10), rc.right - S(20), rc.bottom - S(60),
                             SWP_NOZORDER | SWP_NOACTIVATE);
        RECT pr = { 0, 0, rc.right - S(20), rc.bottom - S(60) };
        TabCtrl_AdjustRect(g_tabs, FALSE, &pr);
        for (int i = 0; i < PAGE_COUNT && dwp; i++)
            if (g_page[i])
                dwp = DeferWindowPos(dwp, g_page[i], NULL, S(10) + pr.left, S(10) + pr.top,
                                     pr.right - pr.left, pr.bottom - pr.top,
                                     SWP_NOZORDER | SWP_NOACTIVATE);
    }
    static const int buttons[3] = { ID_APPLY, IDCANCEL, IDOK };
    for (int k = 0; k < 3 && dwp; k++, x -= bw + gap) {
        HWND b = GetDlgItem(h, buttons[k]);
        if (b) dwp = DeferWindowPos(dwp, b, NULL, x, y, bw, bh, SWP_NOZORDER | SWP_NOACTIVATE);
    }
    if (dwp) EndDeferWindowPos(dwp);
    RedrawWindow(h, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

static void build(HWND h)
{
    g_dialog_bg = GetSysColorBrush(COLOR_BTNFACE);
    g_page_bg = GetSysColorBrush(COLOR_WINDOW);
    g_font = make_font((int)GetDpiForWindow(h));
    for (int i = 0; i < PAGE_COUNT; i++) if (g_page[i]) DestroyWindow(g_page[i]);
    if (g_tabs) DestroyWindow(g_tabs);
    for (int id = IDOK; id <= ID_APPLY; id++) { HWND old = GetDlgItem(h, id); if (old) DestroyWindow(old); }
    g_tabs = NULL;
    memset(g_page, 0, sizeof(g_page));
    memset(g_item_count, 0, sizeof(g_item_count));

    RECT rc;
    GetClientRect(h, &rc);
    g_tabs = add(h, WC_TABCONTROLW, L"", WS_CLIPSIBLINGS, 10, 10, 520, 400, ID_TABS);
    const wchar_t *names[PAGE_COUNT] = { L"常规", L"游戏", L"键盘", L"文件", L"关于" };
    for (int i = 0; i < PAGE_COUNT; i++) {
        TCITEMW t = { .mask = TCIF_TEXT, .pszText = (wchar_t *)names[i] };
        SendMessageW(g_tabs, TCM_INSERTITEMW, i, (LPARAM)&t);
    }
    RECT pr = { S(10), S(10), rc.right - S(10), rc.bottom - S(50) };
    TabCtrl_AdjustRect(g_tabs, FALSE, &pr);
    g_page[0] = add_page(h, 10, 10, 520, 400, ID_PAGE_GENERAL);
    g_page[GAMEPLAY] = add_page(h, 10, 10, 520, 400, ID_PAGE_GAMEPLAY);
    g_page[KEYBOARD] = add_page(h, 10, 10, 520, 400, ID_PAGE_KEYBOARD);
    g_page[FILES] = add_page(h, 10, 10, 520, 400, ID_PAGE_FILES);
    g_page[ABOUT] = add_page(h, 10, 10, 520, 400, ID_PAGE_ABOUT);
    build_general_page(g_page[GENERAL]);
    build_keyboard_page(g_page[KEYBOARD]);
    build_pointer_page(g_page[GAMEPLAY]);
    build_files_page(g_page[FILES]);
    build_about_page(g_page[ABOUT]);
    files_paths_init();
    files_refresh();
    /* The pages were sized before their children existed; let them measure
     * their scroll ranges now. */
    for (int i = 0; i < PAGE_COUNT; i++) SendMessageW(g_page[i], WM_SIZE, SIZE_RESTORED, 0);

    add(h, L"BUTTON", L"确定", BS_DEFPUSHBUTTON, 0, 0, 80, 26, IDOK);
    add(h, L"BUTTON", L"取消", BS_PUSHBUTTON, 0, 0, 80, 26, IDCANCEL);
    add(h, L"BUTTON", L"应用", BS_PUSHBUTTON, 0, 0, 80, 26, ID_APPLY);
    SendMessageW(g_tabs, TCM_SETCURSEL, g_tab, 0);
    show_page(g_tab);
    layout(h);
}

/* The library themes the window and the controls; the pages need their own
 * colour subclass because WM_CTLCOLORSTATIC goes to a control's parent. */
static void darkmode_apply(HWND h)
{
    tl_win_darkmode_window(h);
    for (int i = 0; i < PAGE_COUNT; i++)
        if (g_page[i]) tl_win_darkmode_page(g_page[i]);
}

static void apply(void)
{
    if (g_live) *g_live = g_pending;
    pvz2_settings_save(g_host.settings_path, &g_pending);
    if (g_host.apply) g_host.apply(g_host.user, g_live);
}

static LRESULT CALLBACK settings_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE:
        g_self = h;
        build(h);
        darkmode_apply(h);
        return 0;
    case WM_NOTIFY: {
        NMHDR *n = (NMHDR *)lp;
        if (n->hwndFrom == g_tabs && n->code == TCN_SELCHANGE) {
            g_tab = (int)SendMessageW(g_tabs, TCM_GETCURSEL, 0, 0);
            show_page(g_tab);
        }
        return 0;
    }
    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC)wp;
        SetBkMode(dc, TRANSPARENT);
        return (LRESULT)g_dialog_bg;
    }
    case WM_HSCROLL:
        if (g_page[GAMEPLAY] && (HWND)lp == GetDlgItem(g_page[GAMEPLAY], ID_CROSS_BRIGHTNESS)) {
            int v = (int)SendMessageW((HWND)lp, TBM_GETPOS, 0, 0);
            if (v < 0) v = 0;
            if (v > 100) v = 100;
            g_pending.cursor_cross_brightness = v;
            pointer_page_label();
        }
        return 0;
    case WM_TIMER:
        if (wp == ID_CHECK_TIMER) {
            about_refresh_check_time(g_page[ABOUT]);
            if (--g_check_ticks <= 0) KillTimer(h, ID_CHECK_TIMER);
            return 0;
        }
        break;
    case PVZ2_WM_UPDATE_CHECK_DONE:
        about_refresh_check_time(g_page[ABOUT]);
        return 0;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDOK: apply(); DestroyWindow(h); return 0;
        case IDCANCEL: DestroyWindow(h); return 0;
        case ID_APPLY: apply(); return 0;
        case ID_START_FULL:
            g_pending.start_fullscreen = (int)SendMessageW((HWND)lp, BM_GETCHECK, 0, 0) == BST_CHECKED;
            return 0;
        case ID_CONFIRM_QUIT:
            g_pending.confirm_quit = (int)SendMessageW((HWND)lp, BM_GETCHECK, 0, 0) == BST_CHECKED;
            return 0;
        case ID_FIXED_SHAPE:
        case ID_ADAPT_SHAPE:
            g_pending.adapt_shape = LOWORD(wp) == ID_ADAPT_SHAPE;
            mode_refresh(g_page[GENERAL]);
            return 0;
        case ID_ASPECT:
            if (HIWORD(wp) == CBN_SELCHANGE) {
                int i = (int)SendMessageW((HWND)lp, CB_GETCURSEL, 0, 0);
                if (i == 2) {
                    /* Skip the separator in either keyboard direction. */
                    i = !strcmp(g_pending.fixed_aspect, "game") ? 3 : 1;
                    SendMessageW((HWND)lp, CB_SETCURSEL, i, 0);
                }
                if (i >= 0 && i < 8 && *g_aspect_tags[i])
                    snprintf(g_pending.fixed_aspect, sizeof(g_pending.fixed_aspect), "%s", g_aspect_tags[i]);
                else for (int j = 0; j < 8; j++) if (!strcmp(g_aspect_tags[j], g_pending.fixed_aspect))
                    SendMessageW((HWND)lp, CB_SETCURSEL, j, 0);
            }
            return 0;
        case ID_SIZE_COMBO:
            if (HIWORD(wp) == CBN_SELCHANGE) {
                int i = (int)SendMessageW((HWND)lp, CB_GETCURSEL, 0, 0);
                if (i == 0) {
                    g_pending.fixed_width = 0;
                    g_pending.fixed_height = 0;
                } else if (i > 0 && i < SIZE_PRESET_COUNT) {
                    g_pending.fixed_width = g_size_presets[i].w;
                    g_pending.fixed_height = g_size_presets[i].h;
                } else if (g_pending.fixed_width <= 0) {
                    /* Custom with no numbers yet: start from Full HD. */
                    g_pending.fixed_width = 1920;
                    g_pending.fixed_height = 1080;
                }
                size_refresh(g_page[GENERAL]);
            }
            return 0;
        case ID_SIZE_W:
        case ID_SIZE_H:
            if (HIWORD(wp) == EN_CHANGE) {
                /* size_refresh writes the fields back, which would notify again. */
                static int sizing;
                if (!sizing) {
                    sizing = 1;
                    size_fields_read(g_page[GENERAL]);
                    size_refresh(g_page[GENERAL]);
                    sizing = 0;
                }
            }
            return 0;
        case ID_SHOW_KEYS:
            g_pending.show_level_keys = (int)SendMessageW((HWND)lp, BM_GETCHECK, 0, 0) == BST_CHECKED;
            return 0;
        case ID_PLANT_ON:
            if (HIWORD(wp) == CBN_SELCHANGE)
                g_pending.plant_on_press = SendMessageW((HWND)lp, CB_GETCURSEL, 0, 0) == 1;
            return 0;
        case ID_SHOW_CURSOR:
            g_pending.show_cursor_plant = (int)SendMessageW((HWND)lp, BM_GETCHECK, 0, 0) == BST_CHECKED;
            return 0;
        case ID_AUTOMATIC_UPDATES:
            g_pending.automatic_updates = (int)SendMessageW((HWND)lp, BM_GETCHECK, 0, 0) == BST_CHECKED;
            return 0;
        case ID_AA_COMBO:
            if (HIWORD(wp) == CBN_SELCHANGE) {
                static const int aa_values[] = { 0, 100, 125, 150, 200, 250, 300 };
                int i = (int)SendMessageW((HWND)lp, CB_GETCURSEL, 0, 0);
                if (i >= 0 && i < 7) g_pending.render_scale = aa_values[i];
            }
            return 0;
        case ID_CHECK_NOW:
            /* WinSparkle's own window reports through the callbacks; the page
             * follows the last check time for a while after the click. */
            pvz2_updates_check(h);
            g_check_ticks = 30;
            SetTimer(h, ID_CHECK_TIMER, 1000, NULL);
            return 0;
        case ID_IMPORT_SAVE: import_save_file(h); return 0;
        case ID_EXPORT_SAVE: export_save_file(h); return 0;
        case ID_IMPORT_APK: import_game_file(h, 0); return 0;
        case ID_IMPORT_OBB: import_game_file(h, 1); return 0;
        case ID_OPEN_SAVES: open_folder_wide(h, g_save_dir_w, 1); return 0;
        case ID_OPEN_GAME: open_folder_wide(h, g_game_dir_w, 1); return 0;
        case ID_OPEN_DATA: open_folder_wide(h, g_data_dir_w, 1); return 0;
        case ID_RESTORE: {
            pvz2_settings d;
            pvz2_settings_defaults(&d);
            /* Restoring keys must not reset the window or gameplay choices. */
            memcpy(g_pending.slot, d.slot, sizeof(d.slot));
            memcpy(g_pending.shovel, d.shovel, sizeof(d.shovel));
            memcpy(g_pending.plant_food, d.plant_food, sizeof(d.plant_food));
            memcpy(g_pending.fast_forward, d.fast_forward, sizeof(d.fast_forward));
            memcpy(g_pending.collect_sun, d.collect_sun, sizeof(d.collect_sun));
            memcpy(g_pending.pause, d.pause, sizeof(d.pause));
            memcpy(g_pending.powerup, d.powerup, sizeof(d.powerup));
            for (int i = 0; i < FIELD_COUNT; i++) {
                HWND f = GetDlgItem(g_page[KEYBOARD], g_field_ids[i]);
                if (f) field_refresh(f, i);
            }
            return 0;
        }
        default: break;
        }
        return 0;
    case WM_DPICHANGED: {
        RECT *r = (RECT *)lp;
        SetWindowPos(h, NULL, r->left, r->top, r->right - r->left, r->bottom - r->top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        DeleteObject(g_font);
        g_font = NULL;
        build(h);
        darkmode_apply(h);
        return 0;
    }
    case WM_SETTINGCHANGE:
        /* Windows' light or dark mode may have changed while this window is
         * open: the library re-reads it and the window redraws in place. */
        if (tl_win_darkmode_system_changed(lp)) {
            darkmode_apply(h);
            tl_win_darkmode_redraw(h);
        }
        return 0;
    case WM_GETMINMAXINFO: {
        /* The edges stop at the minimum... */
        MINMAXINFO *mm = (MINMAXINFO *)lp;
        int w, ht;
        min_window_size(h, &w, &ht);
        mm->ptMinTrackSize.x = w;
        mm->ptMinTrackSize.y = ht;
        return 0;
    }
    case WM_WINDOWPOSCHANGING: {
        /* ...and so does a program that calls SetWindowPos or MoveWindow (a
         * window tool such as AltSnap): the minimum track size does not bind
         * those. When the left or top edge is the one that moved, the opposite
         * edge stays where it was. */
        WINDOWPOS *wpos = (WINDOWPOS *)lp;
        if ((wpos->flags & (SWP_NOSIZE | SWP_STATECHANGED)) || IsIconic(h)) break;
        int w, ht;
        min_window_size(h, &w, &ht);
        if (wpos->cx >= w && wpos->cy >= ht) break;
        RECT cur;
        GetWindowRect(h, &cur);
        if (wpos->cx < w) {
            if (!(wpos->flags & SWP_NOMOVE) && wpos->x != cur.left && wpos->x + wpos->cx == cur.right)
                wpos->x = cur.right - w;
            wpos->cx = w;
        }
        if (wpos->cy < ht) {
            if (!(wpos->flags & SWP_NOMOVE) && wpos->y != cur.top && wpos->y + wpos->cy == cur.bottom)
                wpos->y = cur.bottom - ht;
            wpos->cy = ht;
        }
        return 0;
    }
    case WM_SIZE:
        layout(h);
        return 0;
    case WM_CLOSE:
        DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        g_self = NULL;
        g_tabs = NULL;
        memset(g_page, 0, sizeof(g_page));
        if (g_font) { DeleteObject(g_font); g_font = NULL; }
        return 0;
    default: break;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

static LRESULT CALLBACK page_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_SIZE:
        for (int i = 0; i < PAGE_COUNT; i++)
            if (g_page[i] == h) page_layout(i);
        for (int axis = 0; axis < 2; axis++) {
            int bar = axis ? SB_VERT : SB_HORZ;
            SCROLLINFO si = { .cbSize = sizeof(si), .fMask = SIF_POS };
            GetScrollInfo(h, bar, &si);
            int old = si.nPos;
            si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
            si.nMin = 0;
            /* The range follows the children, so the About page scrolls to
             * its Files section with and without the Updates section. */
            int extent = 0;
            for (HWND c = GetWindow(h, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) {
                RECT r;
                if (!GetWindowRect(c, &r)) continue;
                MapWindowPoints(NULL, h, (POINT *)&r, 2);
                int end = axis ? r.bottom : r.right;
                if (end + old > extent) extent = end + old;
            }
            /* A page scrolls only when its controls do not fit; then it keeps a
             * margin after the last one. At the minimum size the Keyboard page
             * fits, and a larger window takes every scroll bar away. */
            RECT r; GetClientRect(h, &r);
            int room = axis ? r.bottom : r.right;
            si.nMax = extent - 1;
            if (extent > room) si.nMax += S(12);
            if (room && si.nMax < room - 1) si.nMax = room - 1;
            si.nPage = room;
            SetScrollInfo(h, bar, &si, TRUE);
            si.fMask = SIF_POS;
            GetScrollInfo(h, bar, &si);
            if (old != si.nPos) ScrollWindowEx(h, axis ? 0 : old - si.nPos,
                axis ? old - si.nPos : 0, NULL, NULL, NULL, NULL, SW_SCROLLCHILDREN | SW_INVALIDATE | SW_ERASE);
        }
        return 0;
    case WM_MOUSEWHEEL:
        return SendMessageW(h, WM_VSCROLL, GET_WHEEL_DELTA_WPARAM(wp) > 0 ? SB_LINEUP : SB_LINEDOWN, 0);
    case WM_VSCROLL:
    case WM_HSCROLL: {
        /* A trackbar still forwards its own scroll message to Settings. */
        if (lp) return SendMessageW(GetParent(h), msg, wp, lp);
        int bar = msg == WM_VSCROLL ? SB_VERT : SB_HORZ;
        SCROLLINFO si = { .cbSize = sizeof(si), .fMask = SIF_ALL };
        GetScrollInfo(h, bar, &si);
        int old = si.nPos;
        switch (LOWORD(wp)) {
        case SB_LINEUP: si.nPos -= S(32); break;
        case SB_LINEDOWN: si.nPos += S(32); break;
        case SB_PAGEUP: si.nPos -= si.nPage; break;
        case SB_PAGEDOWN: si.nPos += si.nPage; break;
        case SB_THUMBTRACK: si.nPos = si.nTrackPos; break;
        default: return 0;
        }
        si.fMask = SIF_POS;
        SetScrollInfo(h, bar, &si, TRUE);
        GetScrollInfo(h, bar, &si);
        ScrollWindowEx(h, bar == SB_HORZ ? old - si.nPos : 0, bar == SB_VERT ? old - si.nPos : 0,
                       NULL, NULL, NULL, NULL, SW_SCROLLCHILDREN | SW_INVALIDATE | SW_ERASE);
        return 0;
    }
    case WM_ERASEBKGND: {
        RECT r;
        GetClientRect(h, &r);
        FillRect((HDC)wp, &r, g_page_bg ? g_page_bg : GetSysColorBrush(COLOR_WINDOW));
        return 1;
    }
    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC)wp;
        SetBkMode(dc, TRANSPARENT);
        SetBkColor(dc, GetSysColor(COLOR_WINDOW));
        return (LRESULT)(g_page_bg ? g_page_bg : GetSysColorBrush(COLOR_WINDOW));
    }
    /* The page's buttons send their command to the page, not the settings
     * window: pass it on, or Restore defaults and the folder buttons are dead. */
    case WM_COMMAND:
    case WM_NOTIFY:
        return SendMessageW(GetParent(h), msg, wp, lp);
    default: break;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

static void register_classes(void)
{
    static int done;
    if (done) return;
    WNDCLASSEXW pc = { sizeof(pc) };
    pc.lpfnWndProc = page_proc;
    pc.hInstance = GetModuleHandleW(NULL);
    pc.lpszClassName = L"PvZ2SettingsPage";
    pc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClassExW(&pc);
    WNDCLASSEXW wc = { sizeof(wc) };
    wc.lpfnWndProc = settings_proc;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.lpszClassName = L"PvZ2ThymeSettings";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    /* The program's own icon (win-manifest.rc's resource 1), so the settings
     * window is the game in the taskbar and Alt-Tab, not the generic window. */
    wc.hIcon = LoadIconW(wc.hInstance, MAKEINTRESOURCEW(1));
    if (!wc.hIcon) wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hIconSm = wc.hIcon;
    RegisterClassExW(&wc);
    done = 1;
}

void pvz2_settings_open(HWND owner, pvz2_settings *live, const pvz2_settings_host *host)
{
    register_classes();
    if (g_self && IsWindow(g_self)) {
        ShowWindow(g_self, SW_RESTORE);
        SetForegroundWindow(g_self);
        return;
    }
    g_live = live;
    g_pending = *live;
    g_host = *host;
    g_owner = owner;
    g_tab = 0;
    g_capture = -1;

    int dpi = (int)GetDpiForWindow(owner);
    if (!dpi) dpi = (int)GetDpiForSystem();
    RECT r = { 0, 0, MulDiv(560, dpi, 96), MulDiv(530, dpi, 96) };
    AdjustWindowRectExForDpi(&r, SETTINGS_STYLE, FALSE, 0, (UINT)dpi);
    int w = r.right - r.left, h = r.bottom - r.top;
    RECT o = { 0, 0, 0, 0 };
    GetWindowRect(owner ? owner : GetDesktopWindow(), &o);
    HMONITOR mon = MonitorFromWindow(owner ? owner : GetDesktopWindow(), MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi = { .cbSize = sizeof(mi) };
    GetMonitorInfoW(mon, &mi);
    if (w > mi.rcWork.right - mi.rcWork.left) w = mi.rcWork.right - mi.rcWork.left;
    if (h > mi.rcWork.bottom - mi.rcWork.top) h = mi.rcWork.bottom - mi.rcWork.top;
    int x = o.left + ((o.right - o.left) - w) / 2;
    int y = o.top + ((o.bottom - o.top) - h) / 2;
    if (x < mi.rcWork.left) x = mi.rcWork.left;
    if (y < mi.rcWork.top) y = mi.rcWork.top;
    if (x + w > mi.rcWork.right) x = mi.rcWork.right - w;
    if (y + h > mi.rcWork.bottom) y = mi.rcWork.bottom - h;

    HWND win = CreateWindowExW(0, L"PvZ2ThymeSettings", L"PvZ2 Thyme 设置",
                               SETTINGS_STYLE | WS_CLIPCHILDREN, x, y, w, h,
                               owner, NULL, GetModuleHandleW(NULL), NULL);
    if (!win) return;
    pvz2_window_app_id(win);
    ShowWindow(win, SW_SHOW);
    SetForegroundWindow(win);
}

int pvz2_settings_is_open(void) { return g_self && IsWindow(g_self); }
HWND pvz2_settings_window(void) { return g_self && IsWindow(g_self) ? g_self : NULL; }
