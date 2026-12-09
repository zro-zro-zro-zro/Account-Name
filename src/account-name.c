/*
 * account-name.asi: a VISE plugin that gives the game your Ignition account's name as your gamertag.
 *
 * larp and Darner have one offline user, and they call it "Player". The game shows that name in the bottom right
 * corner, beside the account picker's key ("ACCOUNT PICKER [E]  PLAYER"). Ignition starts the game with the name of
 * the account you play with (Settings > Accounts) in IGNITION_ACCOUNT_NAME; this plugin answers the game's gamertag
 * question with it (find.h says how). Without that variable (without Ignition) it changes nothing.
 *
 * Only the few pieces of VISE's C ABI (sdk/include/vise.h, ABI 1.x, MIT) this needs are declared here.
 * Build: build.cmd (MSVC, x64). MIT licence.
 */
#include "find.h"
#include <stddef.h>

typedef enum { VISE_OK = 0, VISE_ERR_INVALID_ARG = 1, VISE_ERR_ABI_MISMATCH = 2 } vise_status_t;
typedef struct { const char *data; size_t len; } vise_str_view_t;
typedef enum { VISE_LOG_INFO = 2, VISE_LOG_WARN = 3, VISE_LOG_ERROR = 4 } vise_log_level_t;

typedef struct vise_host_api_v1 {
    uint32_t size;
    uint16_t abi_major;
    uint16_t abi_minor;
    void *ctx;
    void (__cdecl *log)(void *ctx, vise_log_level_t level, vise_str_view_t message);
    /* the rest of the table isn't used */
} vise_host_api_v1;

typedef struct vise_plugin_info_v1 {
    uint32_t size;
    uint16_t abi_major;
    uint16_t abi_minor;
    vise_str_view_t name, version, author;
} vise_plugin_info_v1;

#define VERSION "1.0.0"
#define E_NOT_SUFFICIENT_BUFFER_ ((HRESULT)0x8007007AL)
#define MODERN_SUFFIX 2 /* XUserGamertagComponent: the "#1234" part, which an offline name doesn't have */

static char g_name[128]; /* UTF-8 */
static size_t g_len;

static vise_str_view_t view(const char *s) { vise_str_view_t v = { s, (size_t)lstrlenA(s) }; return v; }

/* The gamertag, as larp's get_gamertag answers it, with our name. A name too long for the game's buffer is cut
 * (never in the middle of a letter); larp's own answer would fail there. */
static HRESULT __stdcall get_gamertag(void *self, void *user, uint32_t component, size_t size, char *buffer, size_t *used)
{
    (void)self; (void)user;
    const char *text = component == MODERN_SUFFIX ? "" : g_name;
    size_t len = component == MODERN_SUFFIX ? 0 : g_len;
    if (!buffer || size < 1) return E_NOT_SUFFICIENT_BUFFER_;
    if (len > size - 1) {
        len = size - 1;
        while (len > 0 && ((unsigned char)text[len] & 0xC0) == 0x80) len--; /* back to the start of a letter */
    }
    memcpy(buffer, text, len);
    buffer[len] = 0;
    if (used) *used = len + 1;
    return S_OK;
}

/* IGNITION_ACCOUNT_NAME in UTF-8, trimmed; false when there's none. */
static BOOL read_name(void)
{
    WCHAR w[64];
    DWORD n = GetEnvironmentVariableW(L"IGNITION_ACCOUNT_NAME", w, 64);
    if (n == 0 || n >= 64) return FALSE;
    int bytes = WideCharToMultiByte(CP_UTF8, 0, w, (int)n, g_name, (int)sizeof g_name - 1, NULL, NULL);
    if (bytes <= 0) return FALSE;
    g_name[bytes] = 0;
    char *s = g_name;
    while (*s == ' ') s++;
    g_len = strlen(s);
    while (g_len > 0 && s[g_len - 1] == ' ') g_len--;
    memmove(g_name, s, g_len);
    g_name[g_len] = 0;
    return g_len > 0;
}

__declspec(dllexport) vise_status_t __cdecl vise_plugin_init(const vise_host_api_v1 *host, vise_plugin_info_v1 *info)
{
    HMODULE pinned = NULL;
    char line[256];
    if (!host || !info || host->size < sizeof(vise_host_api_v1)) return VISE_ERR_INVALID_ARG;
    if (host->abi_major != 1) return VISE_ERR_ABI_MISMATCH;
    /* VISE zeroes this and turns away (and unloads) a plugin whose size is too small: every field is filled */
    info->size = (uint32_t)sizeof(vise_plugin_info_v1);
    info->abi_major = 1;
    info->abi_minor = 1;
    info->name = view("account-name");
    info->version = view(VERSION);
    info->author = view("zro");

    if (!read_name()) {
        if (host->log) host->log(host->ctx, VISE_LOG_INFO, view("account-name " VERSION ": no IGNITION_ACCOUNT_NAME, the name stays"));
        return VISE_OK;
    }
    uintptr_t theirs = find_gamertag_method(GetModuleHandleW(NULL));
    if (!theirs) {
        if (host->log) host->log(host->ctx, VISE_LOG_WARN, view("account-name: this larp or Darner has no gamertag object the plugin knows"));
        return VISE_OK;
    }
    /* the game calls into this file from now on: it must never be unloaded */
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, (LPCWSTR)(void *)&get_gamertag, &pinned);
    int places = replace_method(GetModuleHandleW(NULL), theirs, (uintptr_t)&get_gamertag);
    wsprintfA(line, "account-name " VERSION ": the gamertag is now \"%s\" (%d places)", g_name, places);
    if (host->log) host->log(host->ctx, places ? VISE_LOG_INFO : VISE_LOG_WARN, view(line));
    return VISE_OK;
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID reserved)
{
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(h);
    return TRUE;
}
