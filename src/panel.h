#pragma once
#include <commdlg.h>

static void applyTheme();
static void refreshAll();
static void setMode(int m);
static void toggleMusicPanel();
static void openPanel(int kind);
static bool inputDialog(HWND owner, const wchar_t* title, const wchar_t* prompt, wchar_t* buf, int cap);
static void scheduleSave();
static void refresh();
static void setLang(bool en);

enum { PK_SHOP, PK_STATS, PK_HELP, PK_EDITOR, PK_SETTINGS };
enum { HT_SLIDER = 400, HT_FIST, HT_DISCORD, HT_PICK0 = 410, HT_PLAY0 = 420, HT_CLR0 = 430, HT_GOSHOP0 = 440, HT_LANG0 = 450 };
enum { HT_TAB0 = 0, HT_CARD0 = 100, HT_ROLE0 = 200, HT_CLOSE = 300, HT_SAVE, HT_RESET, HT_BPREV, HT_BNEXT, HT_SV, HT_HUE, HT_HEX };
static HWND panelWnd;
static int panelKind, shopTab, statsTab = 0, shopSel = -1, panelHover = -1;
static wchar_t panelMsg[160];
static COLORREF panelMsgCol;
static int pw, ph, panelPct = 100, panelDpi = 96;
static HFONT pfTitle, pfText, pfBold, pfBig;
static int PS(int v) { return MulDiv(v, panelDpi * panelPct, 96 * 100); }
struct Hit { RECT r; int id; };
static Hit hits[64];
static int nHits;
static bool previewing;

static void panelMessage(COLORREF c, const wchar_t* fmt, const wchar_t* a = L"", int n = 0) {
    wsprintfW(panelMsg, fmt, a, n);
    panelMsgCol = c;
}
static void addHit(const RECT& r, int id) { if (nHits < 64) hits[nHits++] = { r, id }; }

static void previewStop() {
    if (!previewing) return;
    previewing = false;
    if (panelWnd) KillTimer(panelWnd, 2);
    if (panicOn) return;
    if (musPlaying && trackPlayable(musTrack)) {
        musStart(musTrack, false);
        if (musPaused) audioPost(AC_PAUSE);
    } else audioPost(AC_STOP);
}
static void previewSong(int idx) {
    if (panicOn) return;
    previewing = true;
    audioPost(AC_BUILTIN, (WPARAM)idx);
    SetTimer(panelWnd, 2, 10000, NULL);
}

enum { NROLES = 9 };
static const wchar_t* ROLE_NAMES_[2][NROLES] = {
    {L"Фон", L"Закриті клітинки", L"Відкриті клітинки", L"Акцент", L"Текст", L"Прапорець", L"Вибух", L"Лічильник мін", L"Таймер"},
    {L"Background", L"Closed cells", L"Open cells", L"Accent", L"Text", L"Flag", L"Explosion", L"Mine counter", L"Timer"},
};
#define ROLE_NAMES (ROLE_NAMES_[langEn])
static COLORREF* roleRef(Theme& t, int k) {
    switch (k) {
    case 0: return &t.bg;
    case 1: return &t.hidden;
    case 2: return &t.open;
    case 3: return &t.accent;
    case 4: return &t.text;
    case 5: return &t.flag;
    case 6: return &t.boom;
    case 7: return &t.counter;
    default: return &t.timer;
    }
}
static void deriveTheme(Theme& t, const Theme& base) {
    const bool dark = lum(t.bg) < 128;
    t.panel = blend(t.bg, dark ? RGB(0, 0, 0) : RGB(255, 255, 255), dark ? 100 : 170);
    t.hover = blend(t.hidden, RGB(255, 255, 255), 40);
    t.btn = dark ? t.hidden : blend(t.hidden, t.bg, 100);
    t.mine = t.text;
    t.pole = blend(t.text, t.bg, 24);
    t.sub = blend(t.text, t.bg, 110);
    const bool lightOpen = lum(t.open) > 140;
    const Theme& numSrc = lightOpen == (lum(base.open) > 140) ? base : THEMES[lightOpen ? 1 : 0];
    for (int k = 0; k < 9; ++k) t.num[k] = numSrc.num[k];
}
static int hexDigit(wchar_t c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
static bool parseHex(const wchar_t* s, COLORREF* out) {
    while (*s == ' ' || *s == '#') ++s;
    int v[6];
    for (int k = 0; k < 6; ++k) if ((v[k] = hexDigit(s[k])) < 0) return false;
    *out = RGB(v[0] * 16 + v[1], v[2] * 16 + v[3], v[4] * 16 + v[5]);
    return true;
}
static void hexOf(COLORREF c, wchar_t* out) { wsprintfW(out, L"%02X%02X%02X", GetRValue(c), GetGValue(c), GetBValue(c)); }

static void loadCustomTheme() {
    int b = (int)kvInt(profKv, L"ct.base", 0);
    if (b < 0 || b >= CUSTOM_THEME) b = 0;
    Theme t = THEMES[b];
    const wchar_t* s = kvStr(profKv, L"ct.c", L"");
    if (wlen(s) == NROLES * 6) {
        for (int k = 0; k < NROLES; ++k) parseHex(s + k * 6, roleRef(t, k));
        deriveTheme(t, THEMES[b]);
    }
    THEMES[CUSTOM_THEME] = t;
}
static void saveCustomTheme(Theme& t, int base) {
    wchar_t b[NROLES * 6 + 1];
    for (int k = 0; k < NROLES; ++k) hexOf(*roleRef(t, k), b + k * 6);
    kvSetStr(profKv, L"ct.c", b);
    kvSetInt(profKv, L"ct.base", base);
    saveProfPending = true;
}

static void toHsv(COLORREF c, float* h, float* s, float* v) {
    const float r = GetRValue(c) / 255.f, g = GetGValue(c) / 255.f, b = GetBValue(c) / 255.f;
    const float mx = fmaxv(r, fmaxv(g, b)), mn = fminv(r, fminv(g, b)), d = mx - mn;
    *v = mx;
    *s = mx > 0 ? d / mx : 0;
    float hh = 0;
    if (d > 0) {
        if (mx == r) hh = (g - b) / d + (g < b ? 6 : 0);
        else if (mx == g) hh = (b - r) / d + 2;
        else hh = (r - g) / d + 4;
    }
    *h = hh / 6;
}
static COLORREF fromHsv(float h, float s, float v) {
    h = fclampv(h, 0, 1) * 6;
    int i = (int)h;
    if (i > 5) i = 5;
    const float f = h - i, p = v * (1 - s), q = v * (1 - s * f), t = v * (1 - s * (1 - f));
    float r, g, b;
    switch (i) {
    case 0: r = v; g = t; b = p; break;
    case 1: r = q; g = v; b = p; break;
    case 2: r = p; g = v; b = t; break;
    case 3: r = p; g = q; b = v; break;
    case 4: r = t; g = p; b = v; break;
    default: r = v; g = p; b = q;
    }
    return RGB((int)(r * 255 + 0.5f), (int)(g * 255 + 0.5f), (int)(b * 255 + 0.5f));
}

static Theme edT;
static int edBase, edSel, edDrag;
static float edH, edS, edV;
static RECT edSv, edHue;

static void edLoadSel() { toHsv(*roleRef(edT, edSel), &edH, &edS, &edV); }
static void edInit() {
    loadCustomTheme();
    edBase = iclamp((int)kvInt(profKv, L"ct.base", 0), 0, CUSTOM_THEME - 1);
    edT = THEMES[CUSTOM_THEME];
    edSel = 0;
    edDrag = 0;
    edLoadSel();
}
static void edPick(int x, int y) {
    if (edDrag == 1) {
        edS = fclampv((x - edSv.left) / (float)imax(1, edSv.right - edSv.left - 1), 0, 1);
        edV = 1 - fclampv((y - edSv.top) / (float)imax(1, edSv.bottom - edSv.top - 1), 0, 1);
    } else if (edDrag == 2) edH = fclampv((y - edHue.top) / (float)imax(1, edHue.bottom - edHue.top - 1), 0, 0.9999f);
    *roleRef(edT, edSel) = fromHsv(edH, edS, edV);
}

static COLORREF cardBg() { return darkTheme() ? blend(C_BG, C_BTN, 80) : C_PANEL; }
static COLORREF wellBg() { return darkTheme() ? C_PANEL : C_BG; }

static void miniBoard(HDC dc, const RECT& r, const Theme& t) {
    rrect(r, (float)PS(8), t.bg);
    const int n = 5;
    const float gp = fmaxv(1.f, PS(2) * 1.f), s = fminv((r.right - r.left - PS(16)) / (float)n, (float)(r.bottom - r.top - PS(14)));
    const float x0 = (r.left + r.right - n * s) * 0.5f, y0 = (r.top + r.bottom - s) * 0.5f;
    for (int k = 0; k < n; ++k) {
        const RECT c = { (int)(x0 + k * s), (int)y0, (int)(x0 + (k + 1) * s - gp), (int)(y0 + s - gp) };
        const float sz = (float)(c.right - c.left), cx = (c.left + c.right) * 0.5f, cy = (c.top + c.bottom) * 0.5f;
        if (k == 0) { keyTile(c, t.hidden); icFlag(c.left - sz * 0.06f, c.top - sz * 0.07f, sz * 1.1f, t.flag, t.pole); continue; }
        rrect(c, fmaxv(1.f, sz * 0.12f), k == 4 ? t.boom : t.open);
        if (k == 4) { icMine(cx, cy, sz, t.mine, true); continue; }
        const wchar_t d = (wchar_t)(L'0' + k);
        SetTextAlign(dc, TA_CENTER | TA_BASELINE);
        SelectObject(dc, pfBold);
        SetTextColor(dc, t.num[k]);
        ExtTextOutW(dc, (int)cx, (int)cy + PS(5), 0, NULL, &d, 1, NULL);
    }
}

static int coinAmount(HDC dc, HFONT f, int x, int cy, const wchar_t* pre, int64_t amount, COLORREF c) {
    SelectObject(dc, f);
    TEXTMETRICW tm;
    GetTextMetricsW(dc, &tm);
    const int base = cy + (tm.tmAscent - tm.tmInternalLeading) / 2;
    if (pre && pre[0]) { textAt(dc, f, x, base, pre, c, TA_LEFT | TA_BASELINE); x += textW(dc, f, pre) + PS(4); }
    const float r = (tm.tmAscent - tm.tmInternalLeading) * 0.62f;
    icCoin(x + r, (float)cy, r);
    x += (int)(2 * r) + PS(4);
    wchar_t b[32];
    wsprintfW(b, L"%I64d", amount);
    textAt(dc, f, x, base, b, c, TA_LEFT | TA_BASELINE);
    return x + textW(dc, f, b);
}

static void tabs(HDC dc, int x, int y, int w, int n, int active, const wchar_t* const* names) {
    const int tabH = PS(34), p = PS(3);
    const RECT box = { x, y, x + w, y + tabH };
    rrect(box, tabH * 0.5f, wellBg());
    const int tw = (w - 2 * p) / n;
    for (int k = 0; k < n; ++k) {
        const RECT r = { x + p + k * tw, y + p, x + p + (k + 1) * tw, y + tabH - p };
        if (k == active) rrect(r, (r.bottom - r.top) * 0.5f, C_ACCENT);
        else if (panelHover == HT_TAB0 + k) rrect(r, (r.bottom - r.top) * 0.5f, C_HOVER);
        textBox(dc, pfBold, r, names[k], k == active ? C_BG : C_TEXT, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        addHit(r, HT_TAB0 + k);
    }
}

static void drawShop(HDC dc) {
    const int pad = PS(16);
    tabs(dc, pad, pad + PS(48), pw - 2 * pad, NCATS, shopTab, CAT_NAMES);
    const int cardsTop = pad + PS(96);
    const int cols = 4, gp = PS(12), cwid = (pw - 2 * pad - (cols - 1) * gp) / cols, chgt = PS(126);
    int k = 0;
    const int lvl = playerLevel();
    const int64_t money = coins();
    for (int i = 0; i < NITEMS; ++i) {
        const Item& it = ITEMS[i];
        if (it.cat != shopTab) continue;
        const int cx = pad + (k % cols) * (cwid + gp), cy = cardsTop + (k / cols) * (chgt + gp);
        ++k;
        const RECT r = { cx, cy, cx + cwid, cy + chgt };
        const bool own = owns(it.cat, it.idx);
        const bool eq = own && (it.cat == CAT_EXTRA ? it.idx == X_ULTRA && mode == ULTRAKILL : equipped(it.cat) == it.idx);
        const bool custom = it.cat == CAT_THEME && it.idx == CUSTOM_THEME;
        const bool sel = shopSel == i, hv = panelHover == HT_CARD0 + i;
        const float rad = (float)PS(14);
        if (hv) shadowF(r, rad, (float)PS(10), 90);
        rrect(r, rad, hv ? blend(cardBg(), C_HOVER, 70) : cardBg());
        if (eq || sel) rrectLine(r, rad, (float)PS(2), eq ? C_ACCENT : C_RECORD);
        else rrectLine(r, rad, 1.f, blend(cardBg(), C_TEXT, 22));
        const RECT pv = { r.left + PS(10), r.top + PS(10), r.right - PS(10), r.top + PS(62) };
        const float pcx = (pv.left + pv.right) * 0.5f, pcy = (pv.top + pv.bottom) * 0.5f;
        if (it.cat == CAT_THEME) miniBoard(dc, pv, THEMES[it.idx]);
        else {
            rrect(pv, (float)PS(10), wellBg());
            static const COLORREF SKULL[8] = { RGB(255, 196, 64), RGB(255, 138, 92), RGB(120, 226, 140), RGB(140, 200, 255),
                                               RGB(255, 128, 200), RGB(230, 190, 110), RGB(255, 70, 90), RGB(150, 230, 255) };
            if (it.cat == CAT_DEATH) icSkull(pcx, pcy, (float)PS(40), SKULL[it.idx % 8], wellBg());
            else if (it.cat == CAT_MUSIC) icNote(pcx, pcy, (float)PS(36), C_ACCENT);
            else if (it.cat == CAT_FX) icSwords(pcx, pcy, (float)PS(40), FX_COLORS[it.idx % NFX]);
            else if (it.idx == X_ULTRA) {
                rrect(pv, (float)PS(10), blend(wellBg(), RGB(200, 20, 30), 90));
                bigMine(pcx - PS(24) * 1.f, pcy, (float)PS(13), 0.5f, 0.8f, true);
                icSwords(pcx + PS(22) * 1.f, pcy, (float)PS(38), RGB(255, 70, 70));
            } else if (it.idx == X_MUSIC) {
                icNote(pcx - PS(8) * 1.f, pcy, (float)PS(34), C_ACCENT);
                lineF(pcx + PS(16) * 1.f, pcy - PS(9) * 1.f, pcx + PS(16) * 1.f, pcy + PS(9) * 1.f, (float)PS(3), C_TEXT);
                lineF(pcx + PS(7) * 1.f, pcy, pcx + PS(25) * 1.f, pcy, (float)PS(3), C_TEXT);
            } else if (it.idx == X_SOUNDS) {
                icNote(pcx - PS(12) * 1.f, pcy, (float)PS(32), C_ACCENT);
                arcF(pcx + PS(4) * 1.f, pcy, (float)PS(9), (float)PS(2), -0.8f, 1.6f, C_TEXT);
                arcF(pcx + PS(4) * 1.f, pcy, (float)PS(16), (float)PS(2), -0.8f, 1.6f, C_TEXT);
            } else if (it.idx == X_GIFS) {
                const RECT fr = { (int)pcx - PS(30), (int)pcy - PS(19), (int)pcx + PS(30), (int)pcy + PS(19) };
                rrect(fr, (float)PS(7), blend(wellBg(), C_ACCENT, 50));
                rrectLine(fr, (float)PS(7), (float)PS(2), C_ACCENT);
                textBox(dc, pfBold, fr, L"GIF", C_ACCENT, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            } else icPalette(pcx, pcy, (float)PS(44), wellBg());
        }
        if (eq) {
            circleF(pv.right - PS(4) * 1.f, pv.top + PS(4) * 1.f, (float)PS(10), C_ACCENT);
            icCheck(pv.right - PS(4) * 1.f, pv.top + PS(4) * 1.f, (float)PS(14), C_BG);
        }
        RECT nr = { r.left + PS(12), pv.bottom + PS(7), r.right - PS(12), pv.bottom + PS(27) };
        textBox(dc, pfBold, nr, iname(it), C_TEXT, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
        const int sy = (nr.bottom + r.bottom - PS(4)) / 2;
        RECT sr = { nr.left, nr.bottom, nr.right, r.bottom - PS(4) };
        const wchar_t* EXTRA_OWN[NEXTRA] = { T(L"Твоє · клік — грати (F8)", L"Yours · click — play (F8)"), T(L"Твоє · клік — плеєр", L"Yours · click — player"), T(L"Твоє · клік — відкрити", L"Yours · click — open"),
                                                     T(L"Твоє · клік — налаштувати", L"Yours · click — set up"), T(L"Твоє · клік — налаштувати", L"Yours · click — set up") };
        if (eq) textBox(dc, pfText, sr, it.cat == CAT_MUSIC ? T(L"Твоє · клік — грати", L"Yours · click — play") : it.cat == CAT_EXTRA ? T(L"Увімкнено · F8", L"On · F8") : custom ? T(L"Вдягнено · клік — редагувати", L"Equipped · click — edit") : T(L"Вдягнено", L"Equipped"), C_ACCENT, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
        else if (own) textBox(dc, pfText, sr, it.cat == CAT_MUSIC ? T(L"Твоє · клік — грати", L"Yours · click — play") : it.cat == CAT_EXTRA ? EXTRA_OWN[it.idx] : T(L"Твоє · клік — вдягнути", L"Yours · click — equip"), C_TEXT, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
        else if (custom) {
            icLock(nr.left + PS(7) * 1.f, (float)sy, (float)PS(14), C_SUB);
            RECT tr = { nr.left + PS(18), sr.top, sr.right, sr.bottom };
            textBox(dc, pfText, tr, T(L"Потрібен «Редактор тем»", L"Needs “Theme editor”"), C_SUB, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
        } else if (it.grant) {
            icLock(nr.left + PS(7) * 1.f, (float)sy, (float)PS(14), C_SUB);
            wchar_t st[64];
            wsprintfW(st, T(L"Подарунок на рівні %d", L"Gift at level %d"), it.lvl);
            RECT tr = { nr.left + PS(18), sr.top, sr.right, sr.bottom };
            textBox(dc, pfText, tr, st, C_SUB, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
        } else if (lvl < it.lvl) {
            icLock(nr.left + PS(7) * 1.f, (float)sy, (float)PS(14), C_SUB);
            wchar_t st[32];
            wsprintfW(st, T(L"Рівень %d  ·", L"Level %d  ·"), it.lvl);
            coinAmount(dc, pfText, nr.left + PS(18), sy, st, it.price, C_SUB);
        } else if (sel) coinAmount(dc, pfBold, nr.left, sy, T(L"Ще клік — купити:", L"Click again — buy:"), it.price, C_RECORD);
        else coinAmount(dc, pfBold, nr.left, sy, NULL, it.price, money >= it.price ? C_ACCENT : C_BOOM);
        addHit(r, HT_CARD0 + i);
    }
}

static void statRow(HDC dc, int y, int rowH, const int* colX, int ncol, const wchar_t* const* vals, COLORREF c, HFONT f) {
    for (int k = 0; k < ncol; ++k) {
        RECT r = { colX[k], y, colX[k + 1] - PS(6), y + rowH };
        textBox(dc, f, r, vals[k], k == 0 ? C_TEXT : c, (k == 0 ? DT_LEFT : DT_RIGHT) | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }
}

static void drawStats(HDC dc) {
    const int pad = PS(16);
    tabs(dc, pad, pad + PS(48), pw - 2 * pad, NMODES, statsTab, MODE_NAMES);
    if (statsTab == ENDLESS) {
        const wchar_t* LBL[5] = { T(L"Розв'язано секторів", L"Sectors solved"), T(L"Заблоковано (міна)", L"Locked (mine)"), T(L"Розблоковано", L"Unlocked"), T(L"Вдалих парирувань", L"Successful parries"), T(L"Парирувань у запасі", L"Parries in stock") };
        static const wchar_t* KEY[5] = { L"inf.s", L"inf.l", L"inf.u", L"inf.p", L"inf.par" };
        const int rowH = PS(32);
        int y = pad + PS(100);
        const RECT tbl = { pad, y, pw - pad, y + 5 * rowH };
        rrect(tbl, (float)PS(12), cardBg());
        for (int k = 0; k < 5; ++k) {
            if (k) { const RECT ln = { pad + PS(12), y, pw - pad - PS(12), y + imax(1, PS(1)) }; fill(dc, ln, blend(cardBg(), C_TEXT, 18)); }
            RECT l = { pad + PS(14), y, pw / 2, y + rowH }, r = { pw / 2, y, pw - pad - PS(14), y + rowH };
            wchar_t v[32];
            wsprintfW(v, L"%I64d", kvInt(profKv, KEY[k], k == 4 ? 1 : 0));
            textBox(dc, pfText, l, LBL[k], C_TEXT, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            textBox(dc, pfBold, r, v, C_ACCENT, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
            y += rowH;
        }
        RECT nr = { pad, y + PS(12), pw - pad, ph - pad };
        textBox(dc, pfText, nr, T(L"Кожен розв'язаний сектор 8×8 одразу дає 6 монет і 14 XP, парирування — ще 6 XP. Світ зберігається у save\\<профіль>.world; почати новий — «Новий світ…» у меню гри.", L"Each solved 8×8 sector gives 6 coins and 14 XP right away, a parry gives 6 XP more. The world is saved to save\\<profile>.world; to start over use “New world…” in the game menu."), C_SUB, DT_LEFT | DT_WORDBREAK);
        return;
    }
    const wchar_t* HEAD[10] = { L"", T(L"Ігор", L"Games"), T(L"Перемог", L"Wins"), L"%", T(L"Серія", L"Streak"), T(L"Макс.", L"Best"), T(L"Рекорд", L"Record"), T(L"Сер. час", L"Avg time"), T(L"3BV/с", L"3BV/s"), T(L"Кліків", L"Clicks") };
    int colX[11];
    colX[0] = pad + PS(12);
    colX[1] = pad + PS(150);
    const int rest = (pw - pad - PS(6) - colX[1]) / 9;
    for (int k = 2; k <= 10; ++k) colX[k] = colX[1] + (k - 1) * rest;
    const int rowH = PS(32);
    int y = pad + PS(96);
    const RECT tbl = { pad, y + rowH, pw - pad, y + 5 * rowH };
    rrect(tbl, (float)PS(12), cardBg());
    statRow(dc, y, rowH, colX, 10, HEAD, C_SUB, pfText);
    y += rowH;
    for (int c = 0; c < 4; ++c) {
        const bool cur = c == levelCategory(diff) && statsTab == mode;
        if (c) { const RECT ln = { pad + PS(12), y, pw - pad - PS(12), y + imax(1, PS(1)) }; fill(dc, ln, blend(cardBg(), C_TEXT, 18)); }
        if (cur) rrectF((float)pad + PS(4), (float)y + PS(8), (float)PS(3), (float)(rowH - PS(16)), PS(3) * 0.5f, C_ACCENT);
        wchar_t v[10][40];
        const wchar_t* pv[10];
        for (int k = 0; k < 10; ++k) pv[k] = v[k];
        if (c < 3) wcpy(v[0], T(LEVELS[c].name, LEVELS[c].en));
        else wsprintfW(v[0], T(L"Свій %d×%d/%d", L"Custom %d×%d/%d"), customW, customH, customM);
        const int64_t g = statGet(statsTab, c, L"g"), w = statGet(statsTab, c, L"w");
        wsprintfW(v[1], L"%I64d", g);
        wsprintfW(v[2], L"%I64d", w);
        if (g) wsprintfW(v[3], L"%I64d%%", w * 100 / g); else wcpy(v[3], L"—");
        wsprintfW(v[4], L"%I64d", statGet(statsTab, c, L"cs"));
        wsprintfW(v[5], L"%I64d", statGet(statsTab, c, L"bs"));
        wchar_t key[48];
        bestKeyFor(key, statsTab, c, customW, customH, customM);
        const int64_t best = kvInt(profKv, key, 0);
        if (best) { fmtFixed(v[6], best, 3); wcat(v[6], T(L" с", L" s")); } else wcpy(v[6], L"—");
        if (w) { fmtFixed(v[7], statGet(statsTab, c, L"wt") / w / 100, 1); wcat(v[7], T(L" с", L" s")); } else wcpy(v[7], L"—");
        const int64_t bv = statGet(statsTab, c, L"bv");
        if (bv) fmtFixed(v[8], bv, 2); else wcpy(v[8], L"—");
        if (g) fmtFixed(v[9], statGet(statsTab, c, L"cl") * 10 / g, 1); else wcpy(v[9], L"—");
        statRow(dc, y, rowH, colX, 10, pv, C_TEXT, cur ? pfBold : pfText);
        y += rowH;
    }
    y += PS(12);
    wchar_t note[400];
    wsprintfW(note, T(L"Зароблено за весь час: %I64d монет. Рекорд «Свій» — для поточного розміру поля. Ігри з підказками не дають рекордів. "
                    L"Усе зберігається у папці save поруч із грою — щоб скинути прогрес, просто видали її.",
                    L"Earned all time: %I64d coins. The “Custom” record is for the current board size. Games with hints give no records. "
                    L"Everything is saved in the save folder next to the game — to reset progress, just delete it."),
              kvInt(profKv, L"earned", 0));
    RECT nr = { pad, y, pw - pad, ph - pad };
    textBox(dc, pfText, nr, note, C_SUB, DT_LEFT | DT_WORDBREAK);
}

struct HelpRow { const wchar_t* keys; const wchar_t* text; };
static const HelpRow HELP[] = {
    { L"#Гра", nullptr },
    { L"ЛКМ", L"Відкрити клітинку" },
    { L"ПКМ", L"Поставити або зняти прапорець" },
    { L"Пробіл", L"Прапорець або сусіди під курсором" },
    { L"СКМ|ЛКМ+ПКМ", L"По цифрі — відкрити всіх сусідів" },
    { L"F2|R", L"Нова гра" },
    { L"1|2|3|4", L"Легко, середньо, складно, свій розмір" },
    { L"#Інтерфейс", nullptr },
    { L"H", L"Ймовірність міни на кожній клітинці (нагороди ×0,3)" },
    { L"M|Ctrl+M", L"Музик бокс · пауза музики" },
    { L"ПКМ по треку", L"Плейлисти: додати, прибрати, порядок" },
    { L"B|T|P", L"Магазин · статистика · профілі" },
    { L"S", L"Гучність звуків" },
    { L"O", L"Налаштування: мова, плавність, кулак, Discord, свої звуки й гіфки" },
    { L"Ctrl+колесо|Ctrl+0", L"Масштаб · скинути до 100%" },
    { L"F11|Esc", L"На весь екран · вийти з нього" },
    { L"Alt|ПКМ по шапці", L"Меню гри" },
    { L"@", nullptr },
    { L"#Режими", nullptr },
    { L"F5", L"Класика" },
    { L"F6", L"Парирування (з рівня 2): натрапив на міну — вона летить на тебе. Коли кільце засвітиться, бий ПКМ, Пробілом або F: міна полетить назад і підірве 8 клітинок навколо (+XP)" },
    { L"F7", L"Втеча (з рівня 4): після половини поля вмикається сирена й відлік — встигни дочистити поле" },
    { L"F8", L"Ultrakill mode (магазин, «Особливе»): парирування безлімітні, перезаряджаються за 1 с, а міни летять швидше" },
    { L"F9", L"Нескінченний: поле без краю з секторів 8×8. Розв'язав сектор — одразу монети й XP. Міна блокує лише свій сектор: розв'яжи сусідній або розблокуй за 25 монет" },
    { L"Колесо|Q|E", L"Нескінченний: зум (далеко — спрощений вигляд)" },
    { L"WASD|стрілки", L"Нескінченний: рух камери (або тягни СКМ), F2 — додому, клік по ⚔ — купити парирування (40)" },
};
static const HelpRow HELP_EN[] = {
    { L"#Game", nullptr },
    { L"LMB", L"Open a cell" },
    { L"RMB", L"Place or remove a flag" },
    { L"Space", L"Flag or neighbors under the cursor" },
    { L"MMB|LMB+RMB", L"On a number — open all neighbors" },
    { L"F2|R", L"New game" },
    { L"1|2|3|4", L"Easy, medium, hard, custom size" },
    { L"#Interface", nullptr },
    { L"H", L"Mine probability on every cell (rewards ×0.3)" },
    { L"M|Ctrl+M", L"Music box · pause music" },
    { L"RMB on a track", L"Playlists: add, remove, reorder" },
    { L"B|T|P", L"Shop · stats · profiles" },
    { L"S", L"Sound volume" },
    { L"O", L"Settings: language, smoothness, fist, Discord, own sounds and GIFs" },
    { L"Ctrl+wheel|Ctrl+0", L"Zoom · reset to 100%" },
    { L"F11|Esc", L"Fullscreen · leave it" },
    { L"Alt|RMB on header", L"Game menu" },
    { L"@", nullptr },
    { L"#Modes", nullptr },
    { L"F5", L"Classic" },
    { L"F6", L"Parry (from level 2): step on a mine and it flies at you. When the ring lights up, hit RMB, Space or F: the mine flies back and blows up the 8 cells around it (+XP)" },
    { L"F7", L"Escape (from level 4): after half the board a siren starts a countdown — clear the board in time" },
    { L"F8", L"Ultrakill mode (shop, “Special”): unlimited parries that recharge in 1 s, and mines fly faster" },
    { L"F9", L"Endless: a boundless board of 8×8 sectors. Solve a sector — coins and XP right away. A mine locks only its own sector: solve a neighbor or unlock it for 25 coins" },
    { L"Wheel|Q|E", L"Endless: zoom (far away — simplified view)" },
    { L"WASD|arrows", L"Endless: move the camera (or drag with MMB), F2 — home, click ⚔ — buy a parry (40)" },
};
static const wchar_t* HELP_FOOT =
    L"Кожна гра дає монети й досвід: більше мін — більша нагорода. Рівні відкривають режими, теми, звуки й музику. "
    L"Свої треки (магазин, «Особливе») додаються кнопкою «Додати трек» у музик боксі (mp3, ogg, wav, flac, m4a, mid); там же плейлисти, перемішування й повтор. "
    L"Збереження лежать у папці save поруч із грою.";
static const wchar_t* HELP_FOOT_EN =
    L"Every game gives coins and XP: more mines — bigger reward. Levels unlock modes, themes, sounds and music. "
    L"Own tracks (shop, “Special”) are added with the “Add track” button in the music box (mp3, ogg, wav, flac, m4a, mid); playlists, shuffle and repeat live there too. "
    L"Saves are in the save folder next to the game.";

static int keycap(HDC dc, int x, int y, const wchar_t* t, int n, bool draw) {
    SelectObject(dc, pfBold);
    SIZE z = {};
    GetTextExtentPoint32W(dc, t, n, &z);
    const int w = z.cx + PS(16), h = PS(26);
    if (draw) {
        const RECT r = { x, y, x + w, y + h }, f = { x, y, x + w, y + h - PS(3) };
        rrect(r, (float)PS(7), blend(C_BTN, RGB(0, 0, 0), 90));
        rrectV(f, (float)PS(7), blend(C_BTN, RGB(255, 255, 255), 24), C_BTN);
        SetTextAlign(dc, TA_CENTER | TA_BASELINE);
        SetTextColor(dc, C_TEXT);
        ExtTextOutW(dc, x + w / 2, y + (h - PS(3)) / 2 + PS(13) * 36 / 100, 0, NULL, t, (UINT)n, NULL);
    }
    return w;
}

static int drawHelp(HDC dc, bool draw) {
    const int pad = PS(20), gapC = PS(32), colW = (pw - 2 * pad - gapC) / 2, kw = PS(176), top = pad + PS(46);
    int col = 0, y = top, maxY = top;
    for (const HelpRow& r : langEn ? HELP_EN : HELP) {
        if (r.keys[0] == L'@') { maxY = imax(maxY, y); col = 1; y = top; continue; }
        const int x0 = pad + col * (colW + gapC), tx = x0 + kw, right = x0 + colW;
        if (r.keys[0] == L'#') {
            if (y > top) y += PS(10);
            if (draw) textAt(dc, pfBold, x0, y, r.keys + 1, C_ACCENT);
            y += PS(26);
            continue;
        }
        int x = x0;
        const wchar_t* k = r.keys;
        while (*k) {
            int n = 0;
            while (k[n] && k[n] != L'|') ++n;
            x += keycap(dc, x, y, k, n, draw) + PS(5);
            k += n;
            if (*k) ++k;
        }
        RECT tr = { tx, y + PS(3), right, y + PS(400) };
        SelectObject(dc, pfText);
        DrawTextW(dc, r.text, -1, &tr, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
        if (draw) {
            RECT dr = { tx, y + PS(3), right, tr.bottom };
            textBox(dc, pfText, dr, r.text, C_TEXT, DT_LEFT | DT_WORDBREAK);
        }
        y = imax(y + PS(26), (int)tr.bottom) + PS(8);
    }
    y = imax(maxY, y) + PS(14);
    RECT fr = { pad, y, pw - pad, y + PS(400) };
    SelectObject(dc, pfText);
    DrawTextW(dc, T(HELP_FOOT, HELP_FOOT_EN), -1, &fr, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
    if (draw) {
        const RECT box = { pad - PS(10), y - PS(10), pw - pad + PS(10), fr.bottom + PS(10) };
        rrect(box, (float)PS(10), cardBg());
        RECT dr = { pad, y, pw - pad, fr.bottom };
        textBox(dc, pfText, dr, T(HELP_FOOT, HELP_FOOT_EN), C_SUB, DT_LEFT | DT_WORDBREAK);
    }
    return fr.bottom + PS(10) + pad;
}

static void edButton(HDC dc, const RECT& r, const wchar_t* t, bool primary, int id) {
    const bool hv = panelHover == id;
    const COLORREF bg = primary ? (hv ? blend(C_ACCENT, RGB(255, 255, 255), 40) : C_ACCENT) : (hv ? C_HOVER : C_BTN);
    rrect(r, (r.bottom - r.top) * 0.5f, bg);
    textBox(dc, pfBold, r, t, primary ? C_BG : C_TEXT, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    addHit(r, id);
}

static void miniGrid(HDC dc, const RECT& r, const Theme& t) {
    static const char* G[3] = { "HFH11.", "HH23X1", "121F21" };
    const int cols = 6, rows = 3;
    const float s = fminv((r.right - r.left) / (float)cols, (r.bottom - r.top) / (float)rows), gp = fmaxv(1.f, s * 0.07f);
    const float x0 = (r.left + r.right - cols * s) * 0.5f, y0 = (r.top + r.bottom - rows * s) * 0.5f;
    SelectObject(dc, pfBold);
    SetTextAlign(dc, TA_CENTER | TA_BASELINE);
    for (int y = 0; y < rows; ++y)
        for (int x = 0; x < cols; ++x) {
            const RECT c = { (int)(x0 + x * s), (int)(y0 + y * s), (int)(x0 + (x + 1) * s - gp), (int)(y0 + (y + 1) * s - gp) };
            const float sz = (float)(c.right - c.left), cx = (c.left + c.right) * 0.5f, cy = (c.top + c.bottom) * 0.5f;
            const char k = G[y][x];
            if (k == 'H' || k == 'F') {
                keyTile(c, t.hidden);
                if (k == 'F') icFlag(c.left - sz * 0.06f, c.top - sz * 0.07f, sz * 1.1f, t.flag, t.pole);
                continue;
            }
            rrect(c, fmaxv(1.f, sz * 0.12f), k == 'X' ? t.boom : t.open);
            if (k == 'X') { icMine(cx, cy, sz, t.mine, true); continue; }
            if (k == '.') continue;
            const wchar_t d = (wchar_t)k;
            SetTextColor(dc, t.num[k - '0']);
            ExtTextOutW(dc, (int)cx, (int)cy + PS(5), 0, NULL, &d, 1, NULL);
        }
}

static void drawEditor(HDC dc) {
    const int pad = PS(16), top = pad + PS(52), rowH = PS(36), lx = pad, lw = PS(214);
    for (int k = 0; k < NROLES; ++k) {
        const RECT r = { lx, top + k * rowH, lx + lw, top + (k + 1) * rowH - PS(4) };
        const bool sel = k == edSel, hv = panelHover == HT_ROLE0 + k;
        if (sel || hv) rrect(r, (float)PS(9), sel ? cardBg() : blend(C_BG, C_HOVER, 120));
        if (sel) rrectLine(r, (float)PS(9), (float)PS(2), C_ACCENT);
        const float cy = (r.top + r.bottom) * 0.5f, cx = r.left + PS(18) * 1.f;
        circleF(cx, cy, (float)PS(10), blend(C_BG, C_TEXT, 70));
        circleF(cx, cy, (float)PS(9), *roleRef(edT, k));
        RECT tr = { r.left + PS(36), r.top, r.right - PS(8), r.bottom };
        textBox(dc, sel ? pfBold : pfText, tr, ROLE_NAMES[k], C_TEXT, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        addHit(r, HT_ROLE0 + k);
    }
    const int px0 = lx + lw + PS(18), sv = PS(214);
    edSv = { px0, top, px0 + sv, top + sv };
    edHue = { edSv.right + PS(12), top, edSv.right + PS(36), top + sv };
    GdiFlush();
    for (int y = imax(0, (int)edSv.top); y < imin(cv.h, (int)edSv.bottom); ++y) {
        const float v = 1 - (y - edSv.top) / (float)(sv - 1);
        uint32_t* row = cv.px + (size_t)y * cv.w;
        for (int x = edSv.left; x < imin(cv.w, (int)edSv.right); ++x) row[x] = px32(fromHsv(edH, (x - edSv.left) / (float)(sv - 1), v));
        const uint32_t hc = px32(fromHsv((y - edHue.top) / (float)(sv - 1) * 0.9999f, 1, 1));
        for (int x = edHue.left; x < imin(cv.w, (int)edHue.right); ++x) row[x] = hc;
    }
    rrectLine(edSv, 2.f, 1.f, blend(C_BG, C_TEXT, 60));
    rrectLine(edHue, 2.f, 1.f, blend(C_BG, C_TEXT, 60));
    const float mx = edSv.left + edS * (sv - 1), my = edSv.top + (1 - edV) * (sv - 1);
    ringF(mx, my, (float)PS(7), (float)PS(4), RGB(0, 0, 0), 120);
    ringF(mx, my, (float)PS(7), (float)PS(2), RGB(255, 255, 255));
    const int hy = edHue.top + (int)(edH * (sv - 1));
    const RECT hm = { edHue.left - PS(3), hy - PS(4), edHue.right + PS(3), hy + PS(4) };
    rrectLine(hm, (float)PS(4), (float)PS(3), RGB(0, 0, 0), 120);
    rrectLine(hm, (float)PS(4), (float)PS(2), RGB(255, 255, 255));
    addHit(edSv, HT_SV);
    addHit(edHue, HT_HUE);

    wchar_t hx[16] = L"#";
    hexOf(*roleRef(edT, edSel), hx + 1);
    const RECT hr = { edSv.left, edSv.bottom + PS(12), edHue.right, edSv.bottom + PS(44) };
    rrect(hr, (float)PS(9), panelHover == HT_HEX ? C_HOVER : cardBg());
    circleF(hr.left + PS(16) * 1.f, (hr.top + hr.bottom) * 0.5f, (float)PS(8), *roleRef(edT, edSel));
    RECT ht = { hr.left + PS(32), hr.top, hr.right - PS(10), hr.bottom };
    textBox(dc, pfBold, ht, hx, C_TEXT, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    textBox(dc, pfText, ht, T(L"ввести код", L"enter code"), C_SUB, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    addHit(hr, HT_HEX);

    Theme t = edT;
    deriveTheme(t, THEMES[edBase]);
    const int vx = edHue.right + PS(20);
    const RECT pvw = { vx, top, pw - pad, hr.bottom };
    rrect(pvw, (float)PS(12), t.bg);
    rrectLine(pvw, (float)PS(12), 1.f, blend(C_BG, C_TEXT, 40));
    const int m = PS(12), hb = PS(30);
    const RECT c1 = { pvw.left + m, pvw.top + m, pvw.left + m + PS(62), pvw.top + m + hb };
    const RECT c2 = { pvw.right - m - PS(62), c1.top, pvw.right - m, c1.bottom };
    rrect(c1, (float)PS(7), t.panel);
    rrect(c2, (float)PS(7), t.panel);
    textBox(dc, pfBold, c1, L"010", t.counter, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    textBox(dc, pfBold, c2, L"042", t.timer, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    const RECT bt = { (pvw.left + pvw.right) / 2 - hb / 2, c1.top, (pvw.left + pvw.right) / 2 + hb / 2, c1.bottom };
    keyTile(bt, t.btn);
    icMine((bt.left + bt.right) * 0.5f, (bt.top + bt.bottom) * 0.5f - PS(1), (float)(hb - PS(4)), t.mine, false);
    const RECT bd = { pvw.left + m, c1.bottom + PS(10), pvw.right - m, c1.bottom + PS(10) + PS(124) };
    miniGrid(dc, bd, t);
    const RECT ab = { pvw.left + m, bd.bottom + PS(12), pvw.left + m + PS(92), bd.bottom + PS(12) + PS(28) };
    rrect(ab, (float)PS(14), t.accent);
    textBox(dc, pfBold, ab, T(L"Кнопка", L"Button"), t.bg, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    RECT tt = { ab.right + PS(12), ab.top - PS(3), pvw.right - m, ab.top + PS(15) };
    textBox(dc, pfBold, tt, T(L"Текст", L"Text"), t.text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    RECT st = { ab.right + PS(12), ab.top + PS(14), pvw.right - m, ab.bottom + PS(3) };
    textBox(dc, pfText, st, T(L"підпис", L"caption"), t.sub, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    if (panelMsg[0]) {
        RECT mr = { vx, pvw.bottom + PS(10), pw - pad, top + NROLES * rowH };
        textBox(dc, pfBold, mr, panelMsg, panelMsgCol, DT_LEFT | DT_WORDBREAK);
    }

    const int by = top + NROLES * rowH + PS(12), bh = PS(34);
    const float bcy = by + bh * 0.5f;
    textAt(dc, pfText, lx, (int)bcy + PS(5), T(L"Основа:", L"Base:"), C_SUB, TA_LEFT | TA_BASELINE);
    const int ox = lx + textW(dc, pfText, T(L"Основа:", L"Base:")) + PS(10);
    const RECT bp = { ox, by, ox + bh, by + bh }, bn = { ox + bh + PS(150), by, ox + 2 * bh + PS(150), by + bh };
    edButton(dc, bp, L"‹", false, HT_BPREV);
    edButton(dc, bn, L"›", false, HT_BNEXT);
    const RECT bnm = { bp.right, by, bn.left, by + bh };
    const Item* bi = findItem(CAT_THEME, edBase);
    textBox(dc, pfBold, bnm, bi ? iname(*bi) : L"?", C_TEXT, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    const RECT sb = { pw - pad - PS(200), by, pw - pad, by + bh }, rb = { sb.left - PS(12) - PS(112), by, sb.left - PS(12), by + bh };
    edButton(dc, rb, T(L"Скинути", L"Reset"), false, HT_RESET);
    edButton(dc, sb, T(L"Зберегти й вдягнути", L"Save and equip"), true, HT_SAVE);
}

static void editorClick(HWND h, int id, int x, int y) {
    if (id >= HT_ROLE0 && id < HT_ROLE0 + NROLES) { edSel = id - HT_ROLE0; edLoadSel(); return; }
    switch (id) {
    case HT_SV: case HT_HUE:
        edDrag = id == HT_SV ? 1 : 2;
        SetCapture(h);
        edPick(x, y);
        panelMsg[0] = 0;
        break;
    case HT_HEX: {
        wchar_t b[16];
        hexOf(*roleRef(edT, edSel), b);
        if (inputDialog(h, T(L"Колір", L"Color"), T(L"HEX-код кольору (наприклад FFAA00):", L"Color HEX code (for example FFAA00):"), b, 10)) {
            COLORREF c;
            if (parseHex(b, &c)) { *roleRef(edT, edSel) = c; edLoadSel(); panelMsg[0] = 0; }
            else panelMessage(C_BOOM, T(L"«%s» — не схоже на HEX-код", L"“%s” doesn't look like a HEX code"), b);
        }
        break;
    }
    case HT_BPREV: case HT_BNEXT: {
        edBase = (edBase + (id == HT_BNEXT ? 1 : CUSTOM_THEME - 1)) % CUSTOM_THEME;
        edT = THEMES[edBase];
        edLoadSel();
        const Item* bi = findItem(CAT_THEME, edBase);
        panelMessage(C_SUB, T(L"Кольори взято з теми «%s»", L"Colors taken from the “%s” theme"), bi ? iname(*bi) : L"?");
        break;
    }
    case HT_RESET:
        edT = THEMES[edBase];
        edLoadSel();
        panelMessage(C_SUB, T(L"Скинуто до основи", L"Reset to base"));
        break;
    case HT_SAVE:
        saveCustomTheme(edT, edBase);
        setEquipped(CAT_THEME, CUSTOM_THEME);
        applyTheme();
        refreshAll();
        sound(SFX_COIN);
        panelMessage(C_WIN, T(L"Збережено й вдягнено «%s»", L"Saved and equipped “%s”"), T(L"Своя тема", L"Custom theme"));
        break;
    }
}

static RECT stSlider;
static bool stDrag;
static const wchar_t* MEDIA_LABEL_[2][NMEDIA] = {
    {L"Парирування", L"Смерть", L"Після парирування", L"Після смерті"},
    {L"Parry", L"Death", L"After parry", L"After death"},
};
#define MEDIA_LABEL (MEDIA_LABEL_[langEn])

static void setSmooth(int v) {
    smoothPct = iclamp(v, 0, 100);
    kvSetInt(appKv, L"smooth", smoothPct);
    saveAppPending = true;
}
static void stPick(int x) {
    const int w = imax(1, stSlider.right - stSlider.left);
    setSmooth(((x - stSlider.left) * 100 + w / 2) / w);
}

static void stSwitch(const RECT& r, bool on, bool hv) {
    const int h = r.bottom - r.top;
    rrect(r, h * 0.5f, on ? (hv ? blend(C_ACCENT, RGB(255, 255, 255), 40) : C_ACCENT) : (hv ? C_HOVER : C_BTN));
    const float kx = on ? r.right - h * 0.5f : r.left + h * 0.5f;
    circleF(kx, (r.top + r.bottom) * 0.5f, h * 0.36f, on ? C_BG : C_TEXT);
}

static int mediaSection(HDC dc, int y, int extra, int k0, const wchar_t* title) {
    const int pad = PS(20), rh = PS(42);
    textAt(dc, pfBold, pad, y, title, C_ACCENT);
    y += PS(26);
    if (!owns(CAT_EXTRA, extra)) {
        const Item* it = findItem(CAT_EXTRA, extra);
        const RECT r = { pad, y, pw - pad, y + rh };
        rrect(r, (float)PS(10), cardBg());
        icLock(r.left + PS(18) * 1.f, (r.top + r.bottom) * 0.5f, (float)PS(16), C_SUB);
        wchar_t t[128];
        wsprintfW(t, T(L"«%s» — у магазині, вкладка «Особливе» (з рівня %d)", L"“%s” is in the shop, “Special” tab (from level %d)"), it ? iname(*it) : L"?", it ? it->lvl : 1);
        RECT tr = { r.left + PS(36), r.top, r.right - PS(150), r.bottom };
        textBox(dc, pfText, tr, t, C_SUB, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        const RECT b = { r.right - PS(140), r.top + PS(6), r.right - PS(8), r.bottom - PS(6) };
        wchar_t bt[32];
        wsprintfW(bt, T(L"До магазину · %d", L"To shop · %d"), it ? it->price : 0);
        edButton(dc, b, bt, true, HT_GOSHOP0 + (extra == X_GIFS));
        return y + rh + PS(14);
    }
    for (int j = 0; j < 2; ++j) {
        const int k = k0 + j;
        const RECT r = { pad, y, pw - pad, y + rh };
        rrect(r, (float)PS(10), cardBg());
        RECT lr = { r.left + PS(14), r.top, r.left + PS(180), r.bottom };
        textBox(dc, pfBold, lr, MEDIA_LABEL[k], C_TEXT, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        wchar_t p[MAX_PATH + 80];
        const bool have = mediaPath(k, p);
        const int bh = rh - PS(12), by = r.top + PS(6);
        int bx = r.right - PS(8);
        if (have) {
            const RECT cb = { bx - bh, by, bx, by + bh };
            edButton(dc, cb, L"✕", false, HT_CLR0 + k);
            bx = cb.left - PS(6);
            const RECT pb = { bx - bh, by, bx, by + bh };
            edButton(dc, pb, L"▶", false, HT_PLAY0 + k);
            bx = pb.left - PS(6);
        }
        const RECT sb = { bx - PS(100), by, bx, by + bh };
        edButton(dc, sb, have ? T(L"Замінити…", L"Replace…") : T(L"Вибрати…", L"Choose…"), !have, HT_PICK0 + k);
        RECT nr = { lr.right + PS(6), r.top, sb.left - PS(10), r.bottom };
        const wchar_t* nm = kvStr(profKv, MEDIA_NAMES[k], L"");
        textBox(dc, pfText, nr, have ? (nm[0] ? nm : T(L"свій файл", L"your file")) : k < 2 ? T(L"вбудований звук", L"built-in sound") : T(L"немає", L"none"), have ? C_TEXT : C_SUB,
                DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        y += rh + PS(6);
    }
    return y + PS(10);
}

static void drawSettings(HDC dc) {
    const int pad = PS(20);
    int y = pad + PS(52);
    const RECT lr = { pad, y, pw - pad, y + PS(42) };
    rrect(lr, (float)PS(10), cardBg());
    const int bw = PS(112), R = lr.right - PS(14);
    RECT lt = { lr.left + PS(14), lr.top, R - 2 * bw - PS(16), lr.bottom };
    textBox(dc, pfBold, lt, L"Мова · Language", C_TEXT, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    for (int k = 0; k < 2; ++k) {
        const int right = k ? R : R - bw - PS(6);
        const RECT b = { right - bw, lr.top + PS(7), right, lr.bottom - PS(7) };
        edButton(dc, b, k ? L"English" : L"Українська", langEn == (k == 1), HT_LANG0 + k);
    }
    y += PS(62);
    textAt(dc, pfBold, pad, y, T(L"Плавність", L"Smoothness"), C_ACCENT);
    wchar_t v[32];
    if (smoothPct) wsprintfW(v, L"%d%%", smoothPct); else wcpy(v, T(L"вимкнено", L"off"));
    RECT vr = { pw - pad - PS(120), y - PS(2), pw - pad, y + PS(20) };
    textBox(dc, pfBold, vr, v, C_TEXT, DT_RIGHT | DT_SINGLELINE);
    y += PS(30);
    stSlider = { pad + PS(10), y, pw - pad - PS(10), y + PS(22) };
    const float ty = (stSlider.top + stSlider.bottom) * 0.5f, tw = (float)(stSlider.right - stSlider.left), th2 = (float)PS(6);
    rrectF((float)stSlider.left, ty - th2 * 0.5f, tw, th2, th2 * 0.5f, C_BTN);
    const float kx = stSlider.left + tw * smoothPct / 100.f;
    rrectF((float)stSlider.left, ty - th2 * 0.5f, fmaxv(th2, kx - stSlider.left), th2, th2 * 0.5f, C_ACCENT);
    for (int k = 0; k <= 4; ++k) circleF(stSlider.left + tw * k / 4.f, ty, (float)PS(2), k * 25 <= smoothPct ? C_BG : C_SUB);
    const bool hv = panelHover == HT_SLIDER || stDrag;
    circleF(kx, ty, (float)PS(hv ? 11 : 10), C_ACCENT);
    circleF(kx, ty, (float)PS(5), C_BG);
    RECT hr = stSlider;
    InflateRect(&hr, PS(10), PS(6));
    addHit(hr, HT_SLIDER);
    y += PS(30);
    RECT dr = { pad, y, pw - pad, y + PS(40) };
    textBox(dc, pfText, dr, T(L"Клітинки відкриваються хвилею від кліку, прапорці з'являються м'яко. 0 — миттєво; для швидкої гри добре 20–40%. Логіка гри від цього не чекає — кліки працюють одразу.", L"Cells open in a wave from the click, flags appear softly. 0 — instant; for fast play, try 20–40%. Game logic never waits for it — clicks work immediately."), C_SUB, DT_LEFT | DT_WORDBREAK);
    y += PS(50);
    const RECT fr = { pad, y, pw - pad, y + PS(42) };
    rrect(fr, (float)PS(10), panelHover == HT_FIST ? blend(cardBg(), C_HOVER, 80) : cardBg());
    RECT ft = { fr.left + PS(14), fr.top, fr.right - PS(70), fr.bottom };
    textBox(dc, pfBold, ft, T(L"Механічний кулак і удар при парируванні", L"Mechanical fist and punch on parry"), C_TEXT, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    const RECT sw = { fr.right - PS(58), fr.top + PS(11), fr.right - PS(14), fr.bottom - PS(11) };
    stSwitch(sw, fistOn, panelHover == HT_FIST);
    addHit(fr, HT_FIST);
    y += PS(52);
    const RECT dr2 = { pad, y, pw - pad, y + PS(42) };
    rrect(dr2, (float)PS(10), panelHover == HT_DISCORD ? blend(cardBg(), C_HOVER, 80) : cardBg());
    RECT dt = { dr2.left + PS(14), dr2.top, dr2.right - PS(70), dr2.bottom };
    textBox(dc, pfBold, dt, T(L"Показувати гру в Discord", L"Show the game in Discord"), C_TEXT, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    const LONG ds = dcStatus;
    const wchar_t* dst = !discordOn ? L"" : ds == DC_LIVE ? T(L"підключено", L"connected") : ds == DC_NODISCORD ? T(L"Discord не запущено", L"Discord isn't running")
                       : ds == DC_NOID ? T(L"потрібен Application ID", L"needs an Application ID") : ds == DC_BADID ? T(L"невірний Application ID", L"invalid Application ID") : L"";
    textBox(dc, pfText, dt, dst, ds == DC_LIVE ? C_WIN : C_SUB, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    const RECT sw2 = { dr2.right - PS(58), dr2.top + PS(11), dr2.right - PS(14), dr2.bottom - PS(11) };
    stSwitch(sw2, discordOn, panelHover == HT_DISCORD);
    addHit(dr2, HT_DISCORD);
    y += PS(58);
    y = mediaSection(dc, y, X_SOUNDS, 0, T(L"Свої звуки", L"Own sounds"));
    y = mediaSection(dc, y, X_GIFS, 2, T(L"Свої гіфки", L"Own GIFs"));
    RECT nr = { pad, y, pw - pad, ph - pad };
    textBox(dc, pfText, nr, panelMsg[0] ? panelMsg : T(L"Звуки: mp3, ogg, wav, flac, m4a, wma (до 12 с). Гіфки: gif, а також png, jpg, webp. Файл копіюється в save\\media, тож оригінал можна видалити.", L"Sounds: mp3, ogg, wav, flac, m4a, wma (up to 12 s). GIFs: gif, also png, jpg, webp. The file is copied to save\\media, so you can delete the original."),
            panelMsg[0] ? panelMsgCol : C_SUB, DT_LEFT | DT_WORDBREAK);
}

static bool pickFile(HWND owner, const wchar_t* filter, const wchar_t* title, wchar_t* out, int cap) {
    typedef BOOL(WINAPI * OpenFn)(LPOPENFILENAMEW);
    static OpenFn open;
    if (!open) {
        HMODULE m = LoadLibraryW(L"comdlg32.dll");
        if (m) open = (OpenFn)(void*)GetProcAddress(m, "GetOpenFileNameW");
        if (!open) return false;
    }
    out[0] = 0;
    OPENFILENAMEW o = {};
    o.lStructSize = sizeof o;
    o.hwndOwner = owner;
    o.lpstrFilter = filter;
    o.lpstrFile = out;
    o.nMaxFile = (DWORD)cap;
    o.lpstrTitle = title;
    o.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
    return open(&o) != 0;
}

static void mediaPreview(int k) {
    if (k < 2) { if (customSnd[k] && sfxLevel) audioPost(AC_PLAYSND, (WPARAM)k, (LPARAM)SFX_COIN); }
    else { gifStart(k - 2); refresh(); }
}

static void mediaPick(HWND owner, int k) {
    wchar_t path[MAX_PATH * 2];
    const wchar_t* filter = k < 2 ? T(L"Звуки (mp3, ogg, wav, flac, m4a, wma)\0*.mp3;*.ogg;*.oga;*.wav;*.flac;*.m4a;*.aac;*.wma\0Усі файли\0*.*\0", L"Sounds (mp3, ogg, wav, flac, m4a, wma)\0*.mp3;*.ogg;*.oga;*.wav;*.flac;*.m4a;*.aac;*.wma\0All files\0*.*\0")
                                  : T(L"Гіфки й картинки (gif, png, jpg, webp)\0*.gif;*.png;*.jpg;*.jpeg;*.webp;*.bmp\0Усі файли\0*.*\0", L"GIFs and images (gif, png, jpg, webp)\0*.gif;*.png;*.jpg;*.jpeg;*.webp;*.bmp\0All files\0*.*\0");
    if (!pickFile(owner, filter, k < 2 ? T(L"Свій звук", L"Your sound") : T(L"Своя гіфка", L"Your GIF"), path, MAX_PATH * 2)) return;
    const wchar_t* name = path + wlen(path);
    while (name > path && name[-1] != '\\' && name[-1] != '/') --name;
    const wchar_t* ext = name + wlen(name);
    while (ext > name && *ext != '.') --ext;
    if (*ext != '.' || wlen(ext) > 6) ext = L"";
    bool ok;
    if (k < 2) ok = adProbe(path);
    else {
        Gif t = {};
        ok = gifLoad(t, path);
        gifFree(t);
    }
    if (!ok) { panelMessage(C_BOOM, T(L"Не вдалося прочитати «%s» — спробуй інший формат", L"Couldn't read “%s” — try another format"), name); return; }
    wchar_t dir[MAX_PATH + 16], dst[MAX_PATH + 80], fn[48], old[MAX_PATH + 80];
    mediaDir(dir);
    CreateDirectoryW(dir, NULL);
    wsprintfW(fn, L"%s-%08X%s", MEDIA_KEYS[k] + 2, (UINT)GetTickCount(), ext);
    wcpy(dst, dir);
    wcat(dst, fn);
    if (!CopyFileW(path, dst, FALSE)) { panelMessage(C_BOOM, T(L"Не вдалося скопіювати «%s» у save\\media", L"Couldn't copy “%s” to save\\media"), name); return; }
    if (mediaPath(k, old) && lstrcmpiW(old, dst)) DeleteFileW(old);
    kvSetStr(profKv, MEDIA_KEYS[k], fn);
    kvSetStr(profKv, MEDIA_NAMES[k], name);
    saveProfPending = true;
    scheduleSave();
    mediaApplySlot(k);
    wsprintfW(panelMsg, T(L"Готово: «%s» → %s", L"Done: “%s” → %s"), name, MEDIA_LABEL[k]);
    panelMsgCol = C_WIN;
    mediaPreview(k);
}
static void mediaClear(int k) {
    wchar_t old[MAX_PATH + 80];
    if (mediaPath(k, old)) DeleteFileW(old);
    kvSetStr(profKv, MEDIA_KEYS[k], L"");
    kvSetStr(profKv, MEDIA_NAMES[k], L"");
    saveProfPending = true;
    scheduleSave();
    mediaApplySlot(k);
    wsprintfW(panelMsg, k < 2 ? T(L"«%s»: знову вбудований звук", L"“%s”: built-in sound again") : T(L"«%s»: гіфку прибрано", L"“%s”: GIF removed"), MEDIA_LABEL[k]);
    panelMsgCol = C_SUB;
}

static void settingsClick(HWND h, int id, int x) {
    if (id == HT_SLIDER) { stDrag = true; SetCapture(h); stPick(x); return; }
    if (id == HT_LANG0 || id == HT_LANG0 + 1) { setLang(id == HT_LANG0 + 1); return; }
    if (id == HT_DISCORD) {
        discordSet(!discordOn);
        kvSetInt(appKv, L"discord", discordOn);
        saveAppPending = true;
        scheduleSave();
        return;
    }
    if (id == HT_FIST) {
        fistOn = !fistOn;
        kvSetInt(appKv, L"fist", fistOn);
        saveAppPending = true;
        scheduleSave();
        if (fistOn) sound(SFX_PUNCH);
        return;
    }
    if (id >= HT_PICK0 && id < HT_PICK0 + NMEDIA) mediaPick(h, id - HT_PICK0);
    else if (id >= HT_PLAY0 && id < HT_PLAY0 + NMEDIA) mediaPreview(id - HT_PLAY0);
    else if (id >= HT_CLR0 && id < HT_CLR0 + NMEDIA) mediaClear(id - HT_CLR0);
    else if (id == HT_GOSHOP0 || id == HT_GOSHOP0 + 1) { shopTab = CAT_EXTRA; openPanel(PK_SHOP); }
}

static void drawPanel(HDC dc) {
    nHits = 0;
    const RECT all = { 0, 0, pw, ph };
    fill(dc, all, C_BG);
    SetBkMode(dc, TRANSPARENT);
    const int pad = panelKind == PK_HELP ? PS(20) : PS(16);
    textAt(dc, pfTitle, pad, pad - PS(2), panelKind == PK_SHOP ? T(L"Магазин", L"Shop") : panelKind == PK_HELP ? T(L"Керування", L"Controls") : panelKind == PK_EDITOR ? T(L"Редактор теми", L"Theme editor") : panelKind == PK_SETTINGS ? T(L"Налаштування", L"Settings") : profName, C_TEXT);
    if (panelKind == PK_SHOP || panelKind == PK_STATS) {
        int into = 0, need = 1;
        const int lvl = levelOf(xpTotal(), &into, &need);
        const int cy = pad + PS(16);
        wchar_t b[32];
        wsprintfW(b, L"%I64d", coins());
        const int cw2 = textW(dc, pfBold, b) + PS(26);
        coinAmount(dc, pfBold, pw - pad - cw2, cy, NULL, coins(), C_TEXT);
        wchar_t lv[64];
        if (panelKind == PK_STATS) wsprintfW(lv, T(L"Рівень %d  ·  %d / %d XP", L"Level %d  ·  %d / %d XP"), lvl, into, need);
        else wsprintfW(lv, T(L"Рівень %d", L"Level %d"), lvl);
        const int lw = textW(dc, pfBold, lv) + PS(20);
        const RECT pill = { pw - pad - cw2 - PS(12) - lw, cy - PS(13), pw - pad - cw2 - PS(12), cy + PS(13) };
        rrect(pill, PS(13) * 1.f, blend(C_BG, C_ACCENT, 50));
        textBox(dc, pfBold, pill, lv, C_ACCENT, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    if (panelKind == PK_SHOP) drawShop(dc);
    else if (panelKind == PK_STATS) drawStats(dc);
    else if (panelKind == PK_EDITOR) drawEditor(dc);
    else if (panelKind == PK_SETTINGS) drawSettings(dc);
    else drawHelp(dc, true);
    if (panelKind == PK_SHOP && panelMsg[0]) {
        RECT mr = { pad, ph - pad - PS(22), pw - pad, ph - pad };
        textBox(dc, pfBold, mr, panelMsg, panelMsgCol, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
    }
}


static void extraUse(int idx) {
    if (idx == X_ULTRA) {
        setMode(ULTRAKILL);
        panelMessage(C_ACCENT, T(L"Режим: %s · перемкнути назад — F5–F7", L"Mode: %s · switch back — F5–F7"), L"Ultrakill");
    } else if (idx == X_MUSIC) {
        if (!musicOpen) toggleMusicPanel();
        panelMessage(C_ACCENT, T(L"Музик бокс відкрито: «Додати трек» — внизу", L"Music box opened: “Add track” is at the bottom"));
    } else if (idx == X_EDITOR) openPanel(PK_EDITOR);
    else openPanel(PK_SETTINGS);
}

static void shopClick(int i) {
    const Item& it = ITEMS[i];
    if (it.cat == CAT_DEATH) sound(SFX_DEATH0 + it.idx);
    if (it.cat == CAT_FX) sound(SFX_PARRY0 + it.idx);
    const bool own = owns(it.cat, it.idx);
    const bool custom = it.cat == CAT_THEME && it.idx == CUSTOM_THEME;
    if (custom && !own) {
        shopTab = CAT_EXTRA;
        shopSel = -1;
        panelMessage(C_SUB, T(L"Свою тему відкриває «%s» — він тут", L"Your theme is unlocked by “%s” — it's here"), T(L"Редактор тем", L"Theme editor"));
        refreshAll();
        return;
    }
    if (it.cat == CAT_MUSIC && !own) previewSong(it.idx);
    if (own) {
        shopSel = -1;
        if (it.cat == CAT_MUSIC) { previewStop(); musStart(it.idx); panelMessage(C_ACCENT, T(L"Грає: %s", L"Playing: %s"), iname(it)); }
        else if (it.cat == CAT_EXTRA) { extraUse(it.idx); refreshAll(); return; }
        else if (custom && equipped(CAT_THEME) == CUSTOM_THEME) { openPanel(PK_EDITOR); return; }
        else {
            setEquipped(it.cat, it.idx);
            saveProfPending = true;
            if (it.cat == CAT_THEME) applyTheme();
            if (it.cat == CAT_FX) fxKind = it.idx;
            panelMessage(C_ACCENT, custom ? T(L"Вдягнено: %s · ще клік — редагувати", L"Equipped: %s · click again — edit") : T(L"Вдягнено: %s", L"Equipped: %s"), iname(it));
        }
    } else if (it.grant) panelMessage(C_SUB, T(L"«%s» відкриється безкоштовно на рівні %d", L"“%s” unlocks for free at level %d"), iname(it), it.lvl);
    else if (playerLevel() < it.lvl) panelMessage(C_SUB, T(L"«%s»: потрібен рівень %d", L"“%s”: needs level %d"), iname(it), it.lvl);
    else if (coins() < it.price) panelMessage(C_BOOM, T(L"На «%s» не вистачає ◎ %d", L"“%s”: you need ◎ %d more"), iname(it), (int)(it.price - coins()));
    else if (shopSel != i) { shopSel = i; panelMessage(C_RECORD, T(L"Натисни ще раз, щоб купити «%s» за ◎ %d", L"Click again to buy “%s” for ◎ %d"), iname(it), it.price); }
    else if (buyItem(it.cat, it.idx)) {
        shopSel = -1;
        sound(SFX_COIN);
        if (it.cat != CAT_MUSIC && it.cat != CAT_EXTRA) setEquipped(it.cat, it.idx);
        saveProfPending = true;
        if (it.cat == CAT_THEME) applyTheme();
        if (it.cat == CAT_FX) fxKind = it.idx;
        if (it.cat == CAT_MUSIC) { previewStop(); musStart(it.idx); }
        const wchar_t* EXTRA_HINT[NEXTRA] = { T(L"Куплено: %s! Тисни F8 або клікни картку", L"Bought: %s! Press F8 or click the card"), T(L"Куплено: %s! «Додати трек» у музик боксі", L"Bought: %s! “Add track” is in the music box"),
                                                      T(L"Куплено: %s! Клікни картку, щоб відкрити", L"Bought: %s! Click the card to open it"), T(L"Куплено: %s! Клікни картку або O — «Налаштування»", L"Bought: %s! Click the card or press O — “Settings”"),
                                                      T(L"Куплено: %s! Клікни картку або O — «Налаштування»", L"Bought: %s! Click the card or press O — “Settings”") };
        panelMessage(C_WIN, it.cat == CAT_EXTRA ? EXTRA_HINT[it.idx] : T(L"Куплено: %s!", L"Bought: %s!"), iname(it));
    }
    refreshAll();
}

static LRESULT CALLBACK PanelProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        HDC md = CreateCompatibleDC(dc);
        uint32_t* px = NULL;
        HBITMAP bm = makeDib(md, pw, ph, &px);
        HGDIOBJ old = SelectObject(md, bm);
        const Canvas keep = cv;
        cv = { px, pw, ph };
        drawPanel(md);
        GdiFlush();
        cv = keep;
        BitBlt(dc, 0, 0, pw, ph, md, 0, 0, SRCCOPY);
        SelectObject(md, old);
        DeleteObject(bm);
        DeleteDC(md);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_ERASEBKGND: return 1;
    case WM_MOUSEMOVE: {
        const POINT p = { (short)LOWORD(lp), (short)HIWORD(lp) };
        if (edDrag) { edPick(p.x, p.y); InvalidateRect(h, NULL, FALSE); return 0; }
        if (stDrag) { stPick(p.x); InvalidateRect(h, NULL, FALSE); return 0; }
        int id = -1;
        for (int k = 0; k < nHits; ++k) if (PtInRect(&hits[k].r, p)) id = hits[k].id;
        if (id != panelHover) { panelHover = id; InvalidateRect(h, NULL, FALSE); }
        TRACKMOUSEEVENT t = { sizeof t, TME_LEAVE, h, 0 };
        TrackMouseEvent(&t);
        return 0;
    }
    case WM_MOUSELEAVE:
        if (panelHover != -1) { panelHover = -1; InvalidateRect(h, NULL, FALSE); }
        return 0;
    case WM_LBUTTONUP:
    case WM_CAPTURECHANGED:
        if (edDrag) { edDrag = 0; if (msg == WM_LBUTTONUP) ReleaseCapture(); InvalidateRect(h, NULL, FALSE); }
        if (stDrag) { stDrag = false; if (msg == WM_LBUTTONUP) ReleaseCapture(); scheduleSave(); InvalidateRect(h, NULL, FALSE); }
        return 0;
    case WM_LBUTTONDOWN: {
        const POINT p = { (short)LOWORD(lp), (short)HIWORD(lp) };
        for (int k = nHits - 1; k >= 0; --k) {
            if (!PtInRect(&hits[k].r, p)) continue;
            const int id = hits[k].id;
            if (panelKind == PK_EDITOR) editorClick(h, id, p.x, p.y);
            else if (panelKind == PK_SETTINGS) { settingsClick(h, id, p.x); if (!panelWnd) return 0; }
            else if (id >= HT_CARD0 && id < HT_CARD0 + NITEMS) shopClick(id - HT_CARD0);
            else if (id < HT_CARD0) {
                if (panelKind == PK_SHOP) { shopTab = id; shopSel = -1; panelMsg[0] = 0; } else statsTab = id;
            }
            break;
        }
        InvalidateRect(h, NULL, FALSE);
        return 0;
    }
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE || (wp == VK_F1 && panelKind == PK_HELP)) { DestroyWindow(h); return 0; }
        if ((wp == VK_LEFT || wp == VK_RIGHT) && (panelKind == PK_SHOP || panelKind == PK_STATS)) {
            const int n = panelKind == PK_SHOP ? (int)NCATS : (int)NMODES, d = wp == VK_LEFT ? n - 1 : 1;
            if (panelKind == PK_SHOP) { shopTab = (shopTab + d) % n; shopSel = -1; panelMsg[0] = 0; } else statsTab = (statsTab + d) % n;
            InvalidateRect(h, NULL, FALSE);
            return 0;
        }
        break;
    case WM_TIMER:
        if (wp == 2) previewStop();
        return 0;
    case WM_DESTROY:
        previewStop();
        panelWnd = NULL;
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

static const wchar_t* panelTitle(int kind) { return kind == PK_SHOP ? T(L"Магазин", L"Shop") : kind == PK_STATS ? T(L"Статистика", L"Stats") : kind == PK_EDITOR ? T(L"Редактор теми", L"Theme editor") : kind == PK_SETTINGS ? T(L"Налаштування", L"Settings") : T(L"Керування", L"Controls"); }

static void panelSize(int kind) {
    pw = kind == PK_SHOP || kind == PK_EDITOR ? PS(780) : kind == PK_STATS ? PS(740) : kind == PK_SETTINGS ? PS(640) : PS(900);
    ph = kind == PK_SHOP ? PS(600) : kind == PK_EDITOR ? PS(464) : kind == PK_SETTINGS ? PS(660) : PS(360);
    if (kind == PK_HELP) {
        HDC dc = CreateCompatibleDC(NULL);
        ph = drawHelp(dc, false);
        DeleteDC(dc);
    }
}

static void panelFit(int kind, const RECT& work, int* w, int* hgt) {
    panelDpi = (int)dpi;
    panelPct = scalePct;
    for (;;) {
        del(pfTitle); del(pfText); del(pfBold); del(pfBig);
        pfTitle = mkFont(PS(26), FW_BOLD, L"Segoe UI");
        pfText = mkFont(PS(14), FW_NORMAL, L"Segoe UI");
        pfBold = mkFont(PS(14), FW_BOLD, L"Segoe UI");
        pfBig = mkFont(PS(30), FW_NORMAL, L"Segoe UI Symbol");
        panelSize(kind);
        RECT r = { 0, 0, pw, ph };
        if (pAdjustForDpi) pAdjustForDpi(&r, WS_CAPTION | WS_SYSMENU, FALSE, 0, dpi);
        else AdjustWindowRectEx(&r, WS_CAPTION | WS_SYSMENU, FALSE, 0);
        *w = r.right - r.left;
        *hgt = r.bottom - r.top;
        const int aw = work.right - work.left - (*w - pw), ah = work.bottom - work.top - (*hgt - ph);
        if ((pw <= aw && ph <= ah) || panelPct <= 50) return;
        panelPct = imax(50, imin(panelPct - 1, imin(MulDiv(panelPct, aw, pw), MulDiv(panelPct, ah, ph))));
    }
}

static void openPanel(int kind) {
    if (panelWnd && panelKind == kind) { DestroyWindow(panelWnd); return; }
    panelKind = kind;
    panelMsg[0] = 0;
    shopSel = -1;
    panelHover = -1;
    if (kind == PK_STATS) statsTab = mode;
    if (kind == PK_EDITOR) edInit();
    RECT at;
    GetWindowRect(panelWnd ? panelWnd : hwnd, &at);
    MONITORINFO mi = {};
    mi.cbSize = sizeof mi;
    GetMonitorInfoW(MonitorFromRect(&at, MONITOR_DEFAULTTONEAREST), &mi);
    int w, hgt;
    panelFit(kind, mi.rcWork, &w, &hgt);
    int x = panelWnd ? at.left : (at.left + at.right - w) / 2, y = panelWnd ? at.top : (at.top + at.bottom - hgt) / 2;
    x = imax((int)mi.rcWork.left, imin(x, (int)mi.rcWork.right - w));
    y = imax((int)mi.rcWork.top, imin(y, (int)mi.rcWork.bottom - hgt));
    if (panelWnd) {
        SetWindowPos(panelWnd, NULL, x, y, w, hgt, SWP_NOZORDER);
        SetWindowTextW(panelWnd, panelTitle(kind));
        InvalidateRect(panelWnd, NULL, FALSE);
        SetForegroundWindow(panelWnd);
        return;
    }
    static bool reg;
    if (!reg) {
        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof wc;
        wc.lpfnWndProc = PanelProc;
        wc.hInstance = hInst;
        wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
        wc.lpszClassName = L"FastMinesPanel";
        RegisterClassExW(&wc);
        reg = true;
    }
    panelWnd = CreateWindowExW(0, L"FastMinesPanel", panelTitle(kind), WS_CAPTION | WS_SYSMENU | WS_POPUP, x, y, w, hgt, hwnd, NULL, hInst, NULL);
    styleWindow(panelWnd);
    SendMessageW(panelWnd, WM_SETICON, ICON_SMALL, (LPARAM)GetClassLongPtrW(hwnd, GCLP_HICONSM));
    SendMessageW(panelWnd, WM_SETICON, ICON_BIG, (LPARAM)GetClassLongPtrW(hwnd, GCLP_HICON));
    ShowWindow(panelWnd, SW_SHOW);
}
