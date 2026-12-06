#pragma once

#ifndef WM_DPICHANGED
#define WM_DPICHANGED 0x02E0
#endif

static const DWORD STYLE = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;

static HWND hwnd;
static HINSTANCE hInst;
static bool fullscreen, musicOpen, hintsOn, assisted, overlayOn;
static WINDOWPLACEMENT prevPlace;
static int scalePct = 100, wheelAcc;
static int diff, customW = 20, customH = 20, customM = 60;
static UINT dpi = 96;
static int cs, gap, margin, hh, boxW, fb, hdrMin, radius, gx, gy, cw, ch, numPx, hdrPx, symPx;
static int bb, sideW, gameW, smallPx, hintPx;
static RECT rcCounter, rcButton, rcFull, rcMenu, rcTimer, rcBar, rcBarBtn[4], rcInfo, rcSide;
static HFONT fNum, fHdr, fHdrS, fSmall, fSmallB, fHint, fTitle, fBarSym, fBig;
static HDC memDC;
static HBITMAP memBmp;
static HGDIOBJ memOld;
static int bufW, bufH;
static int hover = -1, hoverBtn = -1, hoverSide = -1, hoverHdr = -1;
static bool tracking;
static int fxCell = -1, fxKind;
static uint64_t fxUntil;

static uint64_t tick() { return GetTickCount64(); }

typedef BOOL(WINAPI* PSetCtx)(HANDLE);
typedef UINT(WINAPI* PGetDpiWin)(HWND);
typedef BOOL(WINAPI* PAdjDpi)(LPRECT, DWORD, BOOL, DWORD, UINT);
static PGetDpiWin pGetDpiForWindow;
static PAdjDpi pAdjustForDpi;

static void initDpi() {
    HMODULE u = GetModuleHandleW(L"user32.dll");
    PSetCtx setCtx = (PSetCtx)(void*)GetProcAddress(u, "SetProcessDpiAwarenessContext");
    if (!setCtx || !setCtx((HANDLE)-4)) SetProcessDPIAware();
    pGetDpiForWindow = (PGetDpiWin)(void*)GetProcAddress(u, "GetDpiForWindow");
    pAdjustForDpi = (PAdjDpi)(void*)GetProcAddress(u, "AdjustWindowRectExForDpi");
}
static int D(int v) { return MulDiv(v, (int)dpi, 96); }
static int S(int v) { return MulDiv(v, (int)dpi * scalePct, 96 * 100); }
static int uiF = 100;
static int SF(int v) { return MulDiv(v, (int)dpi * scalePct * uiF / 100, 96 * 100); }

static inline void fill(HDC dc, const RECT& r, COLORREF c) {
    SetDCBrushColor(dc, c);
    FillRect(dc, &r, (HBRUSH)GetStockObject(DC_BRUSH));
}
static void solid(HDC dc, COLORREF c) {
    SelectObject(dc, GetStockObject(DC_PEN));
    SelectObject(dc, GetStockObject(DC_BRUSH));
    SetDCPenColor(dc, c);
    SetDCBrushColor(dc, c);
}
static void text(HDC dc, HFONT f, int px, const RECT& r, const wchar_t* s, int n, COLORREF c) {
    SelectObject(dc, f);
    SetTextColor(dc, c);
    ExtTextOutW(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2 + px * 36 / 100, 0, NULL, s, (UINT)n, NULL);
}
static void textAt(HDC dc, HFONT f, int x, int y, const wchar_t* s, COLORREF c, UINT align = TA_LEFT | TA_TOP) {
    const UINT old = SetTextAlign(dc, align);
    SelectObject(dc, f);
    SetTextColor(dc, c);
    ExtTextOutW(dc, x, y, 0, NULL, s, (UINT)wlen(s), NULL);
    SetTextAlign(dc, old);
}
static int textW(HDC dc, HFONT f, const wchar_t* s) {
    SelectObject(dc, f);
    SIZE z = {};
    GetTextExtentPoint32W(dc, s, wlen(s), &z);
    return z.cx;
}
static void textBox(HDC dc, HFONT f, const RECT& r, const wchar_t* s, COLORREF c, UINT fmt) {
    const UINT old = SetTextAlign(dc, TA_LEFT | TA_TOP);
    SelectObject(dc, f);
    SetTextColor(dc, c);
    RECT rr = r;
    DrawTextW(dc, s, -1, &rr, fmt | DT_NOPREFIX);
    SetTextAlign(dc, old);
}
static void fmtFixed(wchar_t* b, int64_t v, int dec) {
    int64_t p = 1;
    for (int i = 0; i < dec; ++i) p *= 10;
    const bool neg = v < 0;
    if (neg) v = -v;
    if (dec == 0) { wsprintfW(b, L"%s%I64d", neg ? L"-" : L"", v); return; }
    wchar_t f[16];
    wsprintfW(f, L"%%s%%I64d.%%0%dI64d", dec);
    wsprintfW(b, f, neg ? L"-" : L"", v / p, v % p);
}

static int64_t elapsedMs() {
    if (state == PLAYING || state == PARRY) return nowMs();
    if (state == WON || state == LOST) return finalMs;
    return 0;
}

enum { T_HIDDEN, T_HOVER, T_FLAG, T_FLAG_HOVER, T_MINE, T_BOOM, T_WRONG, T_PARRY, T_FX, T_OPEN0, T_HINT0 = T_OPEN0 + 9, NTILES = T_HINT0 + 101 };
static HDC tileDC;
static HBITMAP tileBmp;
static HGDIOBJ tileOld;
static uint32_t *tilePx, *bufPx;
static uint8_t shown[MAXN];
static bool needFull = true, hintTiles;

static int tileFor(int i) {
    const uint8_t c = cell[i];
    if (i == fxCell) { if (tick() < fxUntil) return T_FX; fxCell = -1; }
    if (c == OPEN) {
        if (!mine[i]) return T_OPEN0 + adj[i];
        return state == PARRY && i == parryCell ? T_PARRY : T_BOOM;
    }
    if (state == LOST) {
        if (mine[i] && c == HIDDEN) return T_MINE;
        if (!mine[i] && c == FLAG) return T_WRONG;
    }
    const bool hov = i == hover && state != WON && state != LOST;
    if (c == FLAG) return hov ? T_FLAG_HOVER : T_FLAG;
    if (hintsOn && hintTiles && state == PLAYING && probP[i] <= 100) return T_HINT0 + probP[i];
    return hov ? T_HOVER : T_HIDDEN;
}

enum { AK_POP, AK_FADE };
static int smoothPct = 50;
static int64_t animT0[MAXN];
static uint16_t animDur[MAXN];
static uint8_t animFrom[MAXN], animKind[MAXN], animOn[MAXN];
static int animList[MAXN], animN, animOrigin = -1;
static bool animReset = true;

static int64_t animNow() {
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t.QuadPart / (qpf.QuadPart / 1000 ? qpf.QuadPart / 1000 : 1);
}
static bool coverTile(int t) { return t == T_HIDDEN || t == T_HOVER || t == T_FLAG || t == T_FLAG_HOVER || t >= T_HINT0; }
static int smoothDur() { return 40 + smoothPct * 22 / 10; }
static void animClear() {
    for (int k = 0; k < animN; ++k) animOn[animList[k]] = 0;
    animN = 0;
}
static void animStart(int i, int from, int to, int64_t now) {
    if (smoothPct <= 0 || animReset || from == to) return;
    int kind, dur = smoothDur(), delay = 0;
    const bool fc = coverTile(from), tc = coverTile(to);
    if (fc && !tc) {
        if (to == T_PARRY || to == T_FX) return;
        kind = AK_POP;
        if (animOrigin >= 0 && animOrigin < N) {
            const float dx = (float)(i % W - animOrigin % W), dy = (float)(i / W - animOrigin / W);
            delay = imin((int)(flen(dx, dy) * smoothPct * 0.12f), smoothPct * 4);
        }
    } else if (fc && tc) {
        const bool ff = from == T_FLAG || from == T_FLAG_HOVER, tf = to == T_FLAG || to == T_FLAG_HOVER;
        if (ff == tf) return;
        kind = AK_FADE;
        dur = dur * 6 / 10;
    } else if (from == T_FX && !tc) kind = AK_FADE, dur = dur * 2;
    else return;
    if (!animOn[i]) { animOn[i] = 1; animList[animN++] = i; }
    animFrom[i] = (uint8_t)from;
    animKind[i] = (uint8_t)kind;
    animDur[i] = (uint16_t)dur;
    animT0[i] = now + delay;
}

static HBITMAP makeDib(HDC dc, int w, int h, uint32_t** px) {
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
    void* bits = NULL;
    HBITMAP b = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    *px = (uint32_t*)bits;
    return b;
}

static void keyTile(const RECT& r, COLORREF face) {
    const int s = r.right - r.left;
    const float rr = fmaxv(1.f, s * 0.16f);
    rrect(r, rr, blend(face, RGB(0, 0, 0), 84));
    const RECT f = { r.left, r.top, r.right, r.bottom - imax(1, (s + 6) / 14) };
    rrectV(f, rr, blend(face, RGB(255, 255, 255), 26), face);
}
static RECT keyFace(const RECT& r) { return { r.left, r.top, r.right, r.bottom - imax(1, (r.right - r.left + 6) / 14) }; }
static void flatTile(const RECT& r, COLORREF c) { rrect(r, fmaxv(1.f, (r.right - r.left) * 0.12f), c); }

static void burst(float cx, float cy, float s, int kind) {
    const COLORREF w = RGB(255, 255, 255);
    const float lw = fmaxv(1.2f, s * 0.085f);
    if (kind == 3) {
        const float z[8] = { cx + s * 0.17f, cy - s * 0.38f, cx - s * 0.10f, cy + s * 0.03f, cx + s * 0.10f, cy - s * 0.03f, cx - s * 0.17f, cy + s * 0.38f };
        for (int k = 0; k < 3; ++k) lineF(z[2 * k], z[2 * k + 1], z[2 * k + 2], z[2 * k + 3], lw * 1.3f, w);
        return;
    }
    for (int k = 0; k < 8; ++k) {
        const float a = k * PI_F / 4, len = (k & 1) ? s * 0.28f : s * 0.40f, in = s * 0.14f;
        lineF(cx + fcos(a) * in, cy + fsin(a) * in, cx + fcos(a) * len, cy + fsin(a) * len, lw, w);
    }
    circleF(cx, cy, s * 0.09f, w);
}

static void buildTiles() {
    if (tileDC) { SelectObject(tileDC, tileOld); DeleteObject(tileBmp); DeleteDC(tileDC); }
    tileDC = CreateCompatibleDC(NULL);
    tileBmp = makeDib(tileDC, NTILES * cs, cs, &tilePx);
    tileOld = SelectObject(tileDC, tileBmp);
    cv = { tilePx, NTILES * cs, cs };
    SetBkMode(tileDC, TRANSPARENT);
    SetTextAlign(tileDC, TA_CENTER | TA_BASELINE);
    const RECT all = { 0, 0, NTILES * cs, cs };
    fill(tileDC, all, C_BG);
    const int last = hintsOn ? NTILES : T_HINT0, s = cs - gap;
    for (int t = 0; t < last; ++t) {
        const RECT r = { t * cs, 0, t * cs + s, s };
        const float x = (float)r.left, cx = r.left + s * 0.5f, cy = s * 0.5f;
        switch (t) {
        case T_HIDDEN: keyTile(r, C_HIDDEN); break;
        case T_HOVER: keyTile(r, C_HOVER); break;
        case T_FLAG: case T_FLAG_HOVER:
            keyTile(r, t == T_FLAG ? C_HIDDEN : C_HOVER);
            icFlag(x - s * 0.06f, -s * 0.07f, s * 1.1f, C_FLAG, C_POLE);
            break;
        case T_MINE: flatTile(r, C_OPEN); icMine(cx, cy, (float)s, C_MINE, true); break;
        case T_BOOM: flatTile(r, C_BOOM); icMine(cx, cy, (float)s, C_MINE, true); break;
        case T_WRONG:
            flatTile(r, C_OPEN);
            icMine(cx, cy, (float)s, blend(C_MINE, C_OPEN, 140), false);
            icX(cx, cy, s * 0.26f, fmaxv(1.5f, s * 0.11f), C_FLAG);
            break;
        case T_PARRY:
            flatTile(r, blend(C_OPEN, C_ACCENT, 60));
            circleF(cx, cy, s * 0.30f, blend(C_OPEN, RGB(0, 0, 0), 120));
            ringF(cx, cy, s * 0.30f, fmaxv(1.2f, s * 0.06f), C_ACCENT, 200);
            break;
        case T_FX: {
            const COLORREF fc = FX_COLORS[fxKind % NFX];
            const uint32_t ga = px32(blend(C_OPEN, fc, 230)), gb = px32(blend(C_OPEN, fc, 60));
            const float w = (float)s, rr = fmaxv(1.f, w * 0.12f);
            raster(x, 0.f, x + w, w, [=](float px, float py) { return sdRRect(px, py, x, 0.f, w, w, rr); },
                   [=](float px, float py) { return lerp32(ga, gb, flen(px - cx, py - cy) / (w * 0.66f)); });
            burst(cx, cy, w, fxKind % NFX);
            break;
        }
        default:
            if (t < T_HINT0) {
                flatTile(r, C_OPEN);
                const int n = t - T_OPEN0;
                if (n) { const wchar_t d = (wchar_t)(L'0' + n); text(tileDC, fNum, numPx, r, &d, 1, C_NUM[n]); }
            } else {
                const int p = t - T_HINT0;
                const bool sure = p == 0 || p == 100;
                keyTile(r, blend(C_HIDDEN, probColor(p), sure ? 170 : 105));
                wchar_t b[8];
                const int n = wsprintfW(b, L"%d", p);
                text(tileDC, fHint, hintPx, keyFace(r), b, n, sure ? RGB(255, 255, 255) : C_TEXT);
            }
        }
    }
    hintTiles = hintsOn;
    SelectObject(tileDC, GetStockObject(SYSTEM_FONT));
    GdiFlush();
    needFull = true;
    animClear();
    animReset = true;
}

typedef HRESULT(WINAPI* PDwmSetAttr)(HWND, DWORD, LPCVOID, DWORD);
typedef int(WINAPI* PSetAppMode)(int);
typedef void(WINAPI* PFlushMenus)();
typedef BOOL(WINAPI* PAllowDarkWnd)(HWND, BOOL);
typedef HRESULT(WINAPI* PSetWinTheme)(HWND, LPCWSTR, LPCWSTR);
typedef LONG(WINAPI* PRtlGetVersion)(OSVERSIONINFOW*);
static PDwmSetAttr pDwmSet;
static PSetAppMode pSetAppMode;
static PFlushMenus pFlushMenus;
static PAllowDarkWnd pAllowDarkWnd;
static PSetWinTheme pSetWinTheme;
static DWORD winBuild;

static void initChrome() {
    OSVERSIONINFOW vi = {};
    vi.dwOSVersionInfoSize = sizeof vi;
    if (PRtlGetVersion f = (PRtlGetVersion)(void*)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion")) f(&vi);
    winBuild = vi.dwMajorVersion >= 10 ? vi.dwBuildNumber : 0;
    if (HMODULE d = LoadLibraryW(L"dwmapi.dll")) pDwmSet = (PDwmSetAttr)(void*)GetProcAddress(d, "DwmSetWindowAttribute");
    if (HMODULE u = LoadLibraryW(L"uxtheme.dll")) {
        pSetWinTheme = (PSetWinTheme)(void*)GetProcAddress(u, "SetWindowTheme");
        if (winBuild >= 17763) {
            pSetAppMode = (PSetAppMode)(void*)GetProcAddress(u, MAKEINTRESOURCEA(135));
            pFlushMenus = (PFlushMenus)(void*)GetProcAddress(u, MAKEINTRESOURCEA(136));
            pAllowDarkWnd = (PAllowDarkWnd)(void*)GetProcAddress(u, MAKEINTRESOURCEA(133));
        }
    }
}
static bool darkTheme() { return lum(C_BG) < 128; }
static void applyAppMode() {
    if (!pSetAppMode) return;
    const bool dk = darkTheme();
    pSetAppMode(winBuild >= 18362 ? (dk ? 2 : 3) : (dk ? 1 : 0));
    if (pFlushMenus) pFlushMenus();
}
static void styleWindow(HWND w) {
    if (!w || !pDwmSet) return;
    const BOOL dk = darkTheme();
    if (pDwmSet(w, 20, &dk, sizeof dk) != S_OK) pDwmSet(w, 19, &dk, sizeof dk);
    const COLORREF cap = C_BG, txt = C_TEXT, brd = C_BTN;
    pDwmSet(w, 35, &cap, sizeof cap);
    pDwmSet(w, 36, &txt, sizeof txt);
    pDwmSet(w, 34, &brd, sizeof brd);
}
static void darkControl(HWND c) {
    if (pAllowDarkWnd) pAllowDarkWnd(c, darkTheme());
    if (pSetWinTheme) pSetWinTheme(c, darkTheme() ? L"DarkMode_Explorer" : L"Explorer", NULL);
}

static void ensureBuffer() {
    if (memDC && bufW == cw && bufH == ch) return;
    if (memDC) { SelectObject(memDC, memOld); DeleteObject(memBmp); DeleteDC(memDC); }
    memDC = CreateCompatibleDC(NULL);
    memBmp = makeDib(memDC, cw, ch, &bufPx);
    memOld = SelectObject(memDC, memBmp);
    bufW = cw; bufH = ch;
    cv = { bufPx, bufW, bufH };
    SetBkMode(memDC, TRANSPARENT);
    SetTextAlign(memDC, TA_CENTER | TA_BASELINE);
    needFull = true;
}

static RECT dirtyList[32], dirtyBox;
static int dirtyN;
static bool dirtyMany;
static void markDirty(const RECT& r) {
    UnionRect(&dirtyBox, &dirtyBox, &r);
    if (dirtyN < 32) dirtyList[dirtyN++] = r;
    else dirtyMany = true;
}
