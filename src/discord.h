#pragma once
// Discord Rich Presence over Discord's local IPC pipe: no SDK, no DLL, no network code.
// All pipe I/O runs on a background thread, so a missing or frozen Discord never blocks the game.
// The Application ID comes from DISCORD_APP_ID below or from "discord.id=" in save\app.ini.

static const wchar_t DISCORD_APP_ID[] = L"1579187917761286258";
static const char DISCORD_LOGO[] = "logo";

enum { DC_OFF, DC_NOID, DC_NODISCORD, DC_BADID, DC_LIVE };
static bool discordOn = true;
static volatile LONG dcStatus = DC_OFF;
static CRITICAL_SECTION dcLock;
static HANDLE dcEvent;
static char dcJson[1400], dcId[40];
static LONG dcSerial;
static bool dcWant;
static uint64_t dcSig = ~0ull;
static int64_t dcAppStart;

static int64_t unixNow() {
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    return (int64_t)((((uint64_t)ft.dwHighDateTime << 32) | ft.dwLowDateTime) / 10000000ull) - 11644473600ll;
}

static int dcPut(char* d, int cap, const wchar_t* s) {
    char u[400];
    const int n = WideCharToMultiByte(CP_UTF8, 0, s, -1, u, sizeof u, NULL, NULL);
    int k = 0;
    for (int i = 0; i < n - 1 && k < cap - 8; ++i) {
        const unsigned char c = (unsigned char)u[i];
        if (c == '"' || c == '\\') { d[k++] = '\\'; d[k++] = (char)c; }
        else if (c < 32) d[k++] = ' ';
        else d[k++] = (char)c;
    }
    d[k] = 0;
    return k;
}

static bool dcWrite(HANDLE p, int op, const char* body, int len) {
    char b[1600];
    if (len > (int)sizeof b - 8) return false;
    __builtin_memcpy(b, &op, 4);
    __builtin_memcpy(b + 4, &len, 4);
    __builtin_memcpy(b + 8, body, (size_t)len);
    DWORD w = 0;
    return WriteFile(p, b, (DWORD)(len + 8), &w, NULL) && w == (DWORD)(len + 8);
}

// Reads every complete frame already waiting in the pipe, without ever blocking.
// Returns -1 if the pipe is broken or Discord closed it, else the opcode of the last frame (0 if none).
static int dcDrain(HANDLE p, char* last, int cap) {
    int got = 0;
    for (;;) {
        DWORD avail = 0;
        if (!PeekNamedPipe(p, NULL, 0, NULL, &avail, NULL)) return -1;
        if (avail < 8) return got;
        int hdr[2];
        DWORD r = 0;
        if (!ReadFile(p, hdr, 8, &r, NULL) || r != 8) return -1;
        int left = hdr[1];
        if (left < 0 || left > (1 << 20)) return -1;
        int k = 0;
        while (left > 0) {
            char tmp[512];
            const DWORD want = (DWORD)imin(left, (int)sizeof tmp);
            if (!ReadFile(p, tmp, want, &r, NULL) || !r) return -1;
            for (DWORD i = 0; i < r && k < cap - 1; ++i) last[k++] = tmp[i];
            left -= (int)r;
        }
        last[k] = 0;
        if (hdr[0] == 3) dcWrite(p, 4, last, k);
        if (hdr[0] == 2) return -1;
        got = hdr[0];
    }
}

static HANDLE dcConnect(const char* id, bool* badId) {
    *badId = false;
    for (int k = 0; k < 10; ++k) {
        wchar_t name[32];
        wsprintfW(name, L"\\\\.\\pipe\\discord-ipc-%d", k);
        HANDLE p = CreateFileW(name, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
        if (p == INVALID_HANDLE_VALUE) continue;
        char hs[96];
        const int n = wsprintfA(hs, "{\"v\":1,\"client_id\":\"%s\"}", id);
        if (dcWrite(p, 0, hs, n)) {
            char resp[1024];
            for (int t = 0; t < 60; ++t) {
                Sleep(50);
                const int op = dcDrain(p, resp, sizeof resp);
                if (op == 1) return p;
                if (op < 0) {
                    for (int i = 0; resp[i] && resp[i + 1] && resp[i + 2] && resp[i + 3]; ++i)
                        if (resp[i] == '4' && resp[i + 1] == '0' && resp[i + 2] == '0' && resp[i + 3] == '0') *badId = true;
                    break;
                }
            }
        }
        CloseHandle(p);
        if (*badId) return INVALID_HANDLE_VALUE;
    }
    return INVALID_HANDLE_VALUE;
}

enum { WM_APP_DISCORD = WM_APP + 23 };
static void dcSetStatus(LONG s) {
    if (InterlockedExchange(&dcStatus, s) != s && hwnd) PostMessageW(hwnd, WM_APP_DISCORD, 0, 0);
}

static DWORD WINAPI dcThread(LPVOID) {
    HANDLE pipe = INVALID_HANDLE_VALUE;
    LONG sent = -1;
    uint64_t retryAt = 0, lastSend = 0;
    char json[1400], id[40], resp[1024], frame[1600];
    unsigned nonce = 0;
    DWORD wait = INFINITE;
    for (;;) {
        WaitForSingleObject(dcEvent, wait);
        EnterCriticalSection(&dcLock);
        const bool want = dcWant;
        const LONG ser = dcSerial;
        __builtin_memcpy(json, dcJson, sizeof json);
        __builtin_memcpy(id, dcId, sizeof id);
        LeaveCriticalSection(&dcLock);
        const uint64_t now = GetTickCount64();
        wait = INFINITE;
        if (!want || !id[0]) {
            if (pipe != INVALID_HANDLE_VALUE) { CloseHandle(pipe); pipe = INVALID_HANDLE_VALUE; }
            sent = -1;
            dcSetStatus(want ? DC_NOID : DC_OFF);
            continue;
        }
        if (pipe != INVALID_HANDLE_VALUE && dcDrain(pipe, resp, sizeof resp) < 0) {
            CloseHandle(pipe);
            pipe = INVALID_HANDLE_VALUE;
            sent = -1;
        }
        if (pipe == INVALID_HANDLE_VALUE) {
            if (now < retryAt) { wait = (DWORD)(retryAt - now); continue; }
            bool bad;
            pipe = dcConnect(id, &bad);
            if (pipe == INVALID_HANDLE_VALUE) {
                dcSetStatus(bad ? DC_BADID : DC_NODISCORD);
                retryAt = now + (bad ? 120000 : 15000);
                wait = (DWORD)(retryAt - now);
                continue;
            }
            dcSetStatus(DC_LIVE);
            sent = -1;
        }
        if (ser != sent) {
            if (lastSend && now - lastSend < 4200) { wait = (DWORD)(lastSend + 4200 - now); continue; }
            const int n = wsprintfA(frame, "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":%lu%s%s},\"nonce\":\"%u\"}",
                                    GetCurrentProcessId(), json[0] ? ",\"activity\":" : "", json, ++nonce);
            if (!dcWrite(pipe, 1, frame, n)) {
                CloseHandle(pipe);
                pipe = INVALID_HANDLE_VALUE;
                retryAt = now + 3000;
                wait = 3000;
                continue;
            }
            sent = ser;
            lastSend = now;
        }
        wait = 20000;
    }
}

static void dcStart() {
    InitializeCriticalSection(&dcLock);
    dcEvent = CreateEventW(NULL, FALSE, FALSE, NULL);
    dcAppStart = unixNow();
    const wchar_t* id = kvStr(appKv, L"discord.id", DISCORD_APP_ID);
    int k = 0;
    bool ok = true;
    for (; id[k] && k < (int)sizeof dcId - 1; ++k) {
        if (id[k] < L'0' || id[k] > L'9') ok = false;
        dcId[k] = (char)id[k];
    }
    dcId[k] = 0;
    if (!ok || id[k]) dcId[0] = 0;
    HANDLE t = CreateThread(NULL, 64 * 1024, dcThread, NULL, 0, NULL);
    if (t) CloseHandle(t);
}

// Builds the activity from the current game state and wakes the thread when anything visible changed.
static void dcTick() {
    if (!dcEvent) return;
    const bool on = discordOn && dcId[0];
    const bool live = state == PLAYING || state == PARRY;
    const int lvl = playerLevel();
    const int extra = mode == ENDLESS ? iSolved : diff * 4096 + (diff == 3 ? W * 64 + H : 0);
    static bool wasLive;
    static int64_t liveStart;
    if (live && !wasLive) liveStart = unixNow() - nowMs() / 1000;
    wasLive = live;
    const int64_t gameStart = live && mode != ENDLESS ? liveStart : 0;
    const uint64_t sig = ((uint64_t)on << 63) ^ ((uint64_t)mode << 56) ^ ((uint64_t)state << 52) ^ ((uint64_t)langEn << 51) ^
                         ((uint64_t)(lvl & 1023) << 40) ^ ((uint64_t)(extra & 0xFFFFFF) << 16) ^ (uint64_t)gameStart;
    if (sig == dcSig) return;
    dcSig = sig;
    wchar_t det[96], st[96];
    if (mode == ENDLESS) {
        wcpy(det, T(L"Нескінченний режим", L"Endless mode"));
        wsprintfW(st, T(L"Розв'язано секторів: %d · рівень %d", L"Sectors solved: %d · level %d"), iSolved, lvl);
    } else {
        if (diff < 3) wsprintfW(det, L"%s · %s", MODE_NAMES[mode], T(LEVELS[diff].name, LEVELS[diff].en));
        else wsprintfW(det, L"%s · %d×%d, %d", MODE_NAMES[mode], W, H, M0);
        const wchar_t* what = state == WON ? T(L"Перемога!", L"Victory!") : state == LOST ? T(L"Бабах!", L"Boom!")
                            : live ? T(L"У грі", L"In a game") : T(L"Обирає клітинку", L"Picking a cell");
        wsprintfW(st, T(L"%s · рівень %d", L"%s · level %d"), what, lvl);
    }
    char a[160], b[160];
    dcPut(a, sizeof a, det);
    dcPut(b, sizeof b, st);
    EnterCriticalSection(&dcLock);
    dcWant = on;
    if (on)
        wsprintfA(dcJson, "{\"details\":\"%s\",\"state\":\"%s\",\"timestamps\":{\"start\":%lu},"
                          "\"assets\":{\"large_image\":\"%s\",\"large_text\":\"FastMines\"}}",
                  a, b, (unsigned long)(gameStart ? gameStart : dcAppStart), DISCORD_LOGO);
    ++dcSerial;
    LeaveCriticalSection(&dcLock);
    SetEvent(dcEvent);
}

static void discordSet(bool on) {
    discordOn = on;
    dcSig = ~0ull;
    dcTick();
}
