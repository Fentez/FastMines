#pragma once

static int musTrack = 0, musVol = 6, sfxLevel = 2;
static bool musPlaying, musPaused, sideDirty, panicOn, musShuffle;
static int musRepeat = 1;
static wchar_t musFiles[64][96];
static int nMusFiles, sideScroll;
static int preTrack;
static bool prePlaying, prePaused;
static const int SFX_PCT[4] = { 0, 30, 65, 100 };

enum { MAXPL = 8, PLCAP = 64 };
struct Playlist { wchar_t name[32]; int n; wchar_t items[PLCAP][96]; };
static Playlist pls[MAXPL];
static int nPls, viewPl = -1, playPl = -1;

static bool musExt(const wchar_t* n) {
    return wends(n, L".mp3") || wends(n, L".wav") || wends(n, L".wma") || wends(n, L".mid") || wends(n, L".midi") || wends(n, L".ogg") ||
           wends(n, L".oga") || wends(n, L".flac") || wends(n, L".m4a") || wends(n, L".aac");
}
static void scanMusic() {
    wchar_t pat[MAX_PATH + 8];
    wcpy(pat, musicDir);
    wcat(pat, L"*");
    nMusFiles = 0;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        if (!musExt(fd.cFileName) || wlen(fd.cFileName) >= 96 || nMusFiles >= 64) continue;
        wcpy(musFiles[nMusFiles++], fd.cFileName);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    for (int i = 1; i < nMusFiles; ++i)
        for (int j = i; j > 0 && lstrcmpiW(musFiles[j - 1], musFiles[j]) > 0; --j) {
            wchar_t t[96];
            wcpy(t, musFiles[j]); wcpy(musFiles[j], musFiles[j - 1]); wcpy(musFiles[j - 1], t);
        }
}
static bool ownTracks() { return owns(CAT_EXTRA, X_MUSIC); }
static int trackCount() { return NSONGS + nMusFiles; }
static int trackAt(int k) { return k < NSONGS ? k : 100 + (k - NSONGS); }
static bool trackPlayable(int t) {
    if (t < 0) return false;
    return t < 100 ? (t < NSONGS && owns(CAT_MUSIC, t)) : (t - 100 < nMusFiles && ownTracks());
}
static void trackName(int t, wchar_t* out) {
    if (t < 0) { out[0] = 0; return; }
    if (t < 100) { const Item* it = findItem(CAT_MUSIC, t); wcpy(out, it ? iname(*it) : L"?"); return; }
    wcpyn(out, musFiles[t - 100], 96);
    int n = wlen(out);
    while (n > 0 && out[n - 1] != '.') --n;
    if (n > 1) out[n - 1] = 0;
}
static void trackRef(int t, wchar_t* out) {
    if (t < 100) wsprintfW(out, L"#%d", t);
    else wcpyn(out, musFiles[t - 100], 96);
}
static int refTrack(const wchar_t* r) {
    if (r[0] == '#') { const int k = (int)wtoi(r + 1); return k >= 0 && k < NSONGS ? k : -1; }
    for (int k = 0; k < nMusFiles; ++k) if (!lstrcmpiW(musFiles[k], r)) return 100 + k;
    return -1;
}

static int listCount(int pl) {
    if (pl < 0 || pl >= nPls) return trackCount();
    int c = 0;
    for (int i = 0; i < pls[pl].n; ++i) c += refTrack(pls[pl].items[i]) >= 0;
    return c;
}
static int listTrack(int pl, int k, int* item = nullptr) {
    if (pl < 0 || pl >= nPls) { if (item) *item = k; return k < trackCount() ? trackAt(k) : -1; }
    for (int i = 0; i < pls[pl].n; ++i) {
        const int t = refTrack(pls[pl].items[i]);
        if (t < 0) continue;
        if (!k--) { if (item) *item = i; return t; }
    }
    return -1;
}
static int listPos(int pl, int t) {
    const int n = listCount(pl);
    for (int k = 0; k < n; ++k) if (listTrack(pl, k) == t) return k;
    return -1;
}

static void savePlaylists() {
    wchar_t* w = wideBuf;
    const wchar_t* end = wideBuf + sizeof wideBuf / sizeof *wideBuf - 200;
    auto put = [&](const wchar_t* s) { while (*s && w < end) *w++ = *s++; };
    put(T(L"# FastMines: плейлисти (рядок [Назва], далі треки: #номер вбудованого або ім'я файлу з папки music)\r\n", L"# FastMines: playlists ([Name] line, then tracks: #built-in number or a file name from the music folder)\r\n"));
    for (int p = 0; p < nPls; ++p) {
        put(L"["); put(pls[p].name); put(L"]\r\n");
        for (int i = 0; i < pls[p].n; ++i) { put(pls[p].items[i]); put(L"\r\n"); }
    }
    const int n = WideCharToMultiByte(CP_UTF8, 0, wideBuf, (int)(w - wideBuf), fileBuf, sizeof fileBuf, NULL, NULL);
    wchar_t path[MAX_PATH + 24];
    wcpy(path, saveDir);
    wcat(path, L"playlists.txt");
    HANDLE f = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return;
    DWORD put2 = 0;
    if (n > 0) WriteFile(f, fileBuf, (DWORD)n, &put2, NULL);
    CloseHandle(f);
}
static void loadPlaylists() {
    nPls = 0;
    wchar_t path[MAX_PATH + 24];
    wcpy(path, saveDir);
    wcat(path, L"playlists.txt");
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return;
    DWORD got = 0;
    const BOOL ok = ReadFile(f, fileBuf, sizeof fileBuf - 1, &got, NULL);
    CloseHandle(f);
    if (!ok) return;
    const int off = got >= 3 && (uint8_t)fileBuf[0] == 0xEF ? 3 : 0;
    const int wn = MultiByteToWideChar(CP_UTF8, 0, fileBuf + off, (int)got - off, wideBuf, (int)(sizeof wideBuf / sizeof *wideBuf) - 1);
    wideBuf[wn < 0 ? 0 : wn] = 0;
    wchar_t* p = wideBuf;
    while (*p) {
        wchar_t* line = p;
        while (*p && *p != '\n') ++p;
        if (*p) *p++ = 0;
        int len = wlen(line);
        while (len && (line[len - 1] == '\r' || line[len - 1] == ' ')) line[--len] = 0;
        if (!len || line[0] == ';' || (line[0] == '#' && (line[1] < '0' || line[1] > '9'))) continue;
        if (line[0] == '[' && line[len - 1] == ']') {
            if (nPls >= MAXPL) break;
            line[len - 1] = 0;
            wcpyn(pls[nPls].name, line + 1, 32);
            pls[nPls++].n = 0;
        } else if (nPls && pls[nPls - 1].n < PLCAP && len < 96) wcpy(pls[nPls - 1].items[pls[nPls - 1].n++], line);
    }
}
static int plNew(const wchar_t* name) {
    if (nPls >= MAXPL) return -1;
    wcpyn(pls[nPls].name, name, 32);
    pls[nPls].n = 0;
    ++nPls;
    savePlaylists();
    return nPls - 1;
}
static bool plHas(int p, int t) {
    wchar_t r[96];
    trackRef(t, r);
    for (int i = 0; i < pls[p].n; ++i) if (!lstrcmpiW(pls[p].items[i], r)) return true;
    return false;
}
static bool plAdd(int p, int t) {
    if (p < 0 || p >= nPls || pls[p].n >= PLCAP || plHas(p, t)) return false;
    trackRef(t, pls[p].items[pls[p].n++]);
    savePlaylists();
    return true;
}
static void plRemoveItem(int p, int item) {
    if (p < 0 || p >= nPls || item < 0 || item >= pls[p].n) return;
    for (int i = item; i + 1 < pls[p].n; ++i) wcpy(pls[p].items[i], pls[p].items[i + 1]);
    --pls[p].n;
    savePlaylists();
}
static void plMoveItem(int p, int item, int dir) {
    const int j = item + dir;
    if (p < 0 || p >= nPls || item < 0 || j < 0 || item >= pls[p].n || j >= pls[p].n) return;
    wchar_t t[96];
    wcpy(t, pls[p].items[item]); wcpy(pls[p].items[item], pls[p].items[j]); wcpy(pls[p].items[j], t);
    savePlaylists();
}
static void plDelete(int p) {
    if (p < 0 || p >= nPls) return;
    for (int i = p; i + 1 < nPls; ++i) pls[i] = pls[i + 1];
    --nPls;
    if (viewPl == p) viewPl = -1; else if (viewPl > p) --viewPl;
    if (playPl == p) playPl = -1; else if (playPl > p) --playPl;
    savePlaylists();
}

static void persistMusic() {
    wchar_t b[96];
    trackRef(musTrack, b);
    kvSetStr(appKv, L"mtrack", b);
    kvSetInt(appKv, L"mplay", musPlaying && !musPaused);
    kvSetInt(appKv, L"mvol", musVol);
    kvSetInt(appKv, L"mshuffle", musShuffle);
    kvSetInt(appKv, L"mrepeat", musRepeat);
    kvSetInt(appKv, L"mlist", playPl);
    saveAppPending = true;
}

static void musStart(int t, bool persist = true) {
    if (!trackPlayable(t)) return;
    musTrack = t;
    musPlaying = true;
    musPaused = false;
    if (t < 100) audioPost(AC_BUILTIN, (WPARAM)t, musRepeat == 2 ? 0 : 1);
    else {
        wchar_t* p = (wchar_t*)HeapAlloc(GetProcessHeap(), 0, (MAX_PATH + 100) * sizeof(wchar_t));
        if (p) { wcpy(p, musicDir); wcat(p, musFiles[t - 100]); audioPost(AC_FILE, 0, (LPARAM)p); }
    }
    sideDirty = true;
    if (persist) persistMusic();
}
static void musStop() {
    musPlaying = musPaused = false;
    audioPost(AC_STOP);
    sideDirty = true;
    persistMusic();
}
static void musNext(int dir, bool atEnd = false) {
    const int pl = playPl, n = listCount(pl);
    if (musShuffle && n > 1) {
        int cand[160], c = 0;
        for (int k = 0; k < n && c < 160; ++k) { const int t = listTrack(pl, k); if (trackPlayable(t) && t != musTrack) cand[c++] = t; }
        if (c) { musStart(cand[rndBelow(c)]); return; }
    }
    int k = listPos(pl, musTrack);
    if (k < 0) k = dir > 0 ? -1 : n;
    for (int s = 0; s < n; ++s) {
        k += dir;
        if (k >= n || k < 0) {
            if (atEnd && musRepeat == 0) { musStop(); return; }
            k = (k + n) % n;
        }
        const int t = listTrack(pl, k);
        if (trackPlayable(t)) { musStart(t); return; }
    }
    if (atEnd) musStop();
}
static void musToggle() {
    if (panicOn) return;
    if (!musPlaying) {
        if (trackPlayable(musTrack)) musStart(musTrack); else musNext(1);
        return;
    }
    musPaused = !musPaused;
    audioPost(musPaused ? AC_PAUSE : AC_RESUME);
    sideDirty = true;
    persistMusic();
}
static void setMusVol(int v) {
    musVol = iclamp(v, 0, 10);
    audioPost(AC_MVOL, (WPARAM)musVol);
    sideDirty = true;
    persistMusic();
}
static void setSfxLevel(int l) {
    sfxLevel = iclamp(l, 0, 3);
    audioPost(AC_SVOL, (WPARAM)SFX_PCT[sfxLevel]);
    kvSetInt(appKv, L"sfx", sfxLevel);
    saveAppPending = true;
}
static void sound(int id) { if (sfxLevel) audioPost(AC_SFX, (WPARAM)id); }

enum { NMEDIA = 4 };
static bool customSnd[NSLOT];
static const wchar_t* MEDIA_KEYS[NMEDIA] = { L"m.psnd", L"m.dsnd", L"m.pgif", L"m.dgif" };
static const wchar_t* MEDIA_NAMES[NMEDIA] = { L"m.psnd.n", L"m.dsnd.n", L"m.pgif.n", L"m.dgif.n" };
static void mediaDir(wchar_t* b) { wcpy(b, saveDir); wcat(b, L"media\\"); }
static bool mediaPath(int k, wchar_t* out) {
    const wchar_t* n = kvStr(profKv, MEDIA_KEYS[k], L"");
    if (!n[0]) return false;
    mediaDir(out);
    wcat(out, n);
    return GetFileAttributesW(out) != INVALID_FILE_ATTRIBUTES;
}
static bool mediaOwned(int k) { return owns(CAT_EXTRA, k < 2 ? X_SOUNDS : X_GIFS); }
static void mediaApplySlot(int k) {
    wchar_t p[MAX_PATH + 80];
    const bool have = mediaOwned(k) && mediaPath(k, p);
    if (k < 2) {
        customSnd[k] = have;
        wchar_t* hp = nullptr;
        if (have && (hp = (wchar_t*)HeapAlloc(GetProcessHeap(), 0, sizeof(wchar_t) * (size_t)(wlen(p) + 1)))) wcpy(hp, p);
        audioPost(AC_SETSND, (WPARAM)k, (LPARAM)hp);
    } else if (have) {
        if (!gifLoad(gifs[k - 2], p)) gifFree(gifs[k - 2]);
    } else gifFree(gifs[k - 2]);
}
static void mediaApply() { for (int k = 0; k < NMEDIA; ++k) mediaApplySlot(k); }
static void playDeathSound() {
    if (!sfxLevel) return;
    const int fb = SFX_DEATH0 + equipped(CAT_DEATH);
    if (customSnd[SLOT_DEATH]) audioPost(AC_PLAYSND, SLOT_DEATH, fb);
    else sound(fb);
}
static void playParrySound() {
    if (!sfxLevel) return;
    const int fb = SFX_PARRY0 + fxKind % NFX;
    if (customSnd[SLOT_PARRY]) { audioPost(AC_PLAYSND, SLOT_PARRY, fb); return; }
    sound(fb);
    if (fistOn) sound(SFX_PUNCH);
}

static void panicStart() {
    if (panicOn || musVol == 0 || !trackPlayable(2)) return;
    preTrack = musTrack; prePlaying = musPlaying; prePaused = musPaused;
    panicOn = true;
    musTrack = 2; musPlaying = true; musPaused = false;
    audioPost(AC_BUILTIN, 2, 0);
    sideDirty = true;
}
static void panicEnd() {
    if (!panicOn) return;
    panicOn = false;
    if (prePlaying && trackPlayable(preTrack)) {
        musStart(preTrack, false);
        if (prePaused) { musPaused = true; audioPost(AC_PAUSE); }
    } else {
        musTrack = preTrack;
        musPlaying = musPaused = false;
        audioPost(AC_STOP);
    }
    sideDirty = true;
}
static void onTrackEnd(bool failed) {
    if (!musPlaying || panicOn) return;
    int playable = 0;
    const int n = listCount(playPl);
    for (int k = 0; k < n; ++k) playable += trackPlayable(listTrack(playPl, k));
    if (failed && playable <= 1) { musPlaying = false; sideDirty = true; persistMusic(); return; }
    if (musRepeat == 2 && !failed) { musStart(musTrack); return; }
    musNext(1, true);
}
static void initMusic() {
    scanMusic();
    loadPlaylists();
    musVol = iclamp((int)kvInt(appKv, L"mvol", 6), 0, 10);
    sfxLevel = iclamp((int)kvInt(appKv, L"sfx", 2), 0, 3);
    musShuffle = kvInt(appKv, L"mshuffle", 0) != 0;
    musRepeat = iclamp((int)kvInt(appKv, L"mrepeat", 1), 0, 2);
    playPl = iclamp((int)kvInt(appKv, L"mlist", -1), -1, nPls - 1);
    viewPl = playPl;
    const int t = refTrack(kvStr(appKv, L"mtrack", L"#0"));
    musTrack = t >= 0 ? t : 0;
    if (kvInt(appKv, L"mplay", 0) && trackPlayable(musTrack)) musStart(musTrack, false);
}
