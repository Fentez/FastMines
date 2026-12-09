#pragma once

struct KvE { wchar_t k[40]; wchar_t v[64]; };
struct Kv { KvE* e; int n, cap; };
static KvE appE[64], profE[1024];
static Kv appKv = { appE, 0, 64 }, profKv = { profE, 0, 1024 };

static wchar_t gameDir[MAX_PATH], saveDir[MAX_PATH], musicDir[MAX_PATH];
static wchar_t profName[32] = L"Гравець";
static bool saveAppPending, saveProfPending;

static KvE* kvFind(Kv& kv, const wchar_t* k) {
    for (int i = 0; i < kv.n; ++i) if (!wcmp(kv.e[i].k, k)) return &kv.e[i];
    return nullptr;
}
static const wchar_t* kvStr(Kv& kv, const wchar_t* k, const wchar_t* def) {
    KvE* e = kvFind(kv, k);
    return e ? e->v : def;
}
static int64_t kvInt(Kv& kv, const wchar_t* k, int64_t def) {
    KvE* e = kvFind(kv, k);
    return e ? wtoi(e->v) : def;
}
static void kvSetStr(Kv& kv, const wchar_t* k, const wchar_t* v) {
    KvE* e = kvFind(kv, k);
    if (!e) {
        if (kv.n >= kv.cap) return;
        e = &kv.e[kv.n++];
        wcpyn(e->k, k, 40);
    }
    wcpyn(e->v, v, 64);
}
static void kvSetInt(Kv& kv, const wchar_t* k, int64_t v) {
    wchar_t b[32];
    wsprintfW(b, L"%I64d", v);
    kvSetStr(kv, k, b);
}
static void kvAdd(Kv& kv, const wchar_t* k, int64_t d) { kvSetInt(kv, k, kvInt(kv, k, 0) + d); }

static char fileBuf[1 << 18];
static wchar_t wideBuf[1 << 18];

static bool readKv(const wchar_t* path, Kv& kv) {
    kv.n = 0;
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return false;
    DWORD got = 0;
    const BOOL ok = ReadFile(f, fileBuf, sizeof fileBuf - 1, &got, NULL);
    CloseHandle(f);
    if (!ok) return false;
    int off = got >= 3 && (uint8_t)fileBuf[0] == 0xEF && (uint8_t)fileBuf[1] == 0xBB && (uint8_t)fileBuf[2] == 0xBF ? 3 : 0;
    const int wn = MultiByteToWideChar(CP_UTF8, 0, fileBuf + off, (int)got - off, wideBuf, (int)(sizeof wideBuf / sizeof *wideBuf) - 1);
    wideBuf[wn < 0 ? 0 : wn] = 0;
    wchar_t* p = wideBuf;
    while (*p) {
        wchar_t* line = p;
        while (*p && *p != '\n') ++p;
        if (*p) *p++ = 0;
        int len = wlen(line);
        while (len && (line[len - 1] == '\r' || line[len - 1] == ' ')) line[--len] = 0;
        while (*line == ' ') ++line;
        if (!*line || *line == '#' || *line == ';' || *line == '[') continue;
        wchar_t* eq = line;
        while (*eq && *eq != '=') ++eq;
        if (!*eq) continue;
        *eq = 0;
        wchar_t* ke = eq;
        while (ke > line && ke[-1] == ' ') *--ke = 0;
        wchar_t* v = eq + 1;
        while (*v == ' ') ++v;
        kvSetStr(kv, line, v);
    }
    return true;
}

static bool writeKv(const wchar_t* path, Kv& kv, const wchar_t* header) {
    wchar_t* w = wideBuf;
    const wchar_t* end = wideBuf + sizeof wideBuf / sizeof *wideBuf - 200;
    auto put = [&](const wchar_t* s) { while (*s && w < end) *w++ = *s++; };
    if (header) put(header);
    for (int i = 0; i < kv.n && w < end; ++i) { put(kv.e[i].k); put(L"="); put(kv.e[i].v); put(L"\r\n"); }
    const int n = WideCharToMultiByte(CP_UTF8, 0, wideBuf, (int)(w - wideBuf), fileBuf, sizeof fileBuf, NULL, NULL);
    if (n <= 0 && w != wideBuf) return false;
    wchar_t tmp[MAX_PATH + 8];
    wcpy(tmp, path);
    wcat(tmp, L".tmp");
    HANDLE f = CreateFileW(tmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return false;
    DWORD put2 = 0;
    const BOOL ok = WriteFile(f, fileBuf, (DWORD)n, &put2, NULL) && put2 == (DWORD)n;
    CloseHandle(f);
    if (!ok) { DeleteFileW(tmp); return false; }
    if (!MoveFileExW(tmp, path, MOVEFILE_REPLACE_EXISTING)) { DeleteFileW(tmp); return false; }
    return true;
}

static bool dirWritable(const wchar_t* dir) {
    CreateDirectoryW(dir, NULL);
    wchar_t t[MAX_PATH + 16];
    wcpy(t, dir);
    wcat(t, L"~probe.tmp");
    HANDLE f = CreateFileW(t, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, NULL);
    if (f == INVALID_HANDLE_VALUE) return false;
    CloseHandle(f);
    return true;
}

static void initPaths() {
    const DWORD n = GetModuleFileNameW(NULL, gameDir, MAX_PATH);
    int cut = 0;
    for (DWORD i = 0; i < n; ++i) if (gameDir[i] == '\\' || gameDir[i] == '/') cut = (int)i + 1;
    gameDir[cut] = 0;
    wcpy(saveDir, gameDir); wcat(saveDir, L"save\\");
    wcpy(musicDir, gameDir); wcat(musicDir, L"music\\");
    if (wlen(saveDir) > MAX_PATH - 40 || !dirWritable(saveDir)) {
        wchar_t la[MAX_PATH];
        const DWORD k = GetEnvironmentVariableW(L"LOCALAPPDATA", la, MAX_PATH);
        if (k && k < MAX_PATH - 40) {
            wcpy(saveDir, la); wcat(saveDir, L"\\FastMines\\");
            CreateDirectoryW(saveDir, NULL);
            wcat(saveDir, L"save\\");
            CreateDirectoryW(saveDir, NULL);
        }
    }
    CreateDirectoryW(musicDir, NULL);
}

static void appPath(wchar_t* b) { wcpy(b, saveDir); wcat(b, L"app.ini"); }
static void profPath(wchar_t* b, const wchar_t* name) { wcpy(b, saveDir); wcat(b, name); wcat(b, L".profile"); }
static void worldPathOf(wchar_t* b, const wchar_t* name) { wcpy(b, saveDir); wcat(b, name); wcat(b, L".world"); }
static bool sameName(const wchar_t* a, const wchar_t* b) { return CompareStringOrdinal(a, -1, b, -1, TRUE) == CSTR_EQUAL; }

static bool validName(const wchar_t* s) {
    const int n = wlen(s);
    if (n < 1 || n > 24 || s[0] == ' ' || s[n - 1] == ' ' || s[n - 1] == '.') return false;
    for (int i = 0; i < n; ++i) {
        const wchar_t c = s[i];
        if (c < 32 || c == '\\' || c == '/' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|') return false;
    }
    return true;
}

static bool profileExists(const wchar_t* name) {
    wchar_t p[MAX_PATH + 40];
    profPath(p, name);
    return GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES;
}

static int listProfiles(wchar_t (*names)[32], int cap) {
    wchar_t pat[MAX_PATH + 16];
    wcpy(pat, saveDir);
    wcat(pat, L"*.profile");
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pat, &fd);
    int n = 0;
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        int len = wlen(fd.cFileName) - 8;
        if (len < 1 || len > 24 || n >= cap) continue;
        for (int i = 0; i < len; ++i) names[n][i] = fd.cFileName[i];
        names[n][len] = 0;
        ++n;
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return n;
}

static void saveAppNow() {
    wchar_t p[MAX_PATH + 16];
    appPath(p);
    kvSetStr(appKv, L"profile", profName);
    writeKv(p, appKv, T(L"# FastMines: налаштування програми\r\n", L"# FastMines: app settings\r\n"));
    saveAppPending = false;
}
static void saveProfNow() {
    wchar_t p[MAX_PATH + 40];
    profPath(p, profName);
    writeKv(p, profKv, T(L"# FastMines: профіль гравця (рівень, монети, статистика, рекорди)\r\n", L"# FastMines: player profile (level, coins, stats, records)\r\n"));
    saveProfPending = false;
}
static void loadProfile(const wchar_t* name) {
    wchar_t p[MAX_PATH + 40];
    wcpyn(profName, name, 32);
    profPath(p, profName);
    readKv(p, profKv);
}

static bool migrateRegistry() {
    HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\FastMines", 0, KEY_READ, &k) != ERROR_SUCCESS) return false;
    for (DWORD i = 0;; ++i) {
        wchar_t name[64];
        DWORD nl = 64, type = 0, v = 0, vs = sizeof v;
        if (RegEnumValueW(k, i, name, &nl, NULL, &type, (BYTE*)&v, &vs) != ERROR_SUCCESS) break;
        if (type != REG_DWORD) continue;
        wchar_t key[64];
        if (!wcmp(name, L"Level")) kvSetInt(profKv, L"diff", v);
        else if (!wcmp(name, L"CustomW")) kvSetInt(profKv, L"customW", v);
        else if (!wcmp(name, L"CustomH")) kvSetInt(profKv, L"customH", v);
        else if (!wcmp(name, L"CustomM")) kvSetInt(profKv, L"customM", v);
        else if (!wcmp(name, L"Scale")) kvSetInt(appKv, L"scale", v);
        else if (!wcmp(name, L"Fullscreen")) kvSetInt(appKv, L"fullscreen", v);
        else if (name[0] == 'B' && name[1] == 'e' && name[2] == 's' && name[3] == 't' && v) {
            if (name[4] >= '0' && name[4] <= '2' && !name[5]) wsprintfW(key, L"best.0.%c", name[4]);
            else if (name[4] == '_') {
                wsprintfW(key, L"best.0.%s", name + 5);
                for (wchar_t* q = key; *q; ++q) if (*q == '_') *q = 'x';
            } else continue;
            kvSetInt(profKv, key, v);
        }
    }
    RegCloseKey(k);
    return true;
}

static void initStore() {
    initPaths();
    wchar_t p[MAX_PATH + 16];
    appPath(p);
    const bool haveApp = readKv(p, appKv);
    const wchar_t* lg = kvStr(appKv, L"lang", L"");
    langEn = lg[0] ? lg[0] == L'e' : !haveApp && PRIMARYLANGID(GetUserDefaultUILanguage()) != LANG_UKRAINIAN;
    const wchar_t* pn = kvStr(appKv, L"profile", T(L"Гравець", L"Player"));
    wchar_t name[32];
    wcpyn(name, validName(pn) ? pn : T(L"Гравець", L"Player"), 32);
    if (!profileExists(name)) {
        wchar_t names[1][32];
        if (listProfiles(names, 1) == 1) wcpy(name, names[0]);
    }
    loadProfile(name);
    if (!haveApp && migrateRegistry()) {
        saveProfNow();
        saveAppNow();
        RegDeleteKeyW(HKEY_CURRENT_USER, L"Software\\FastMines");
    }
}
