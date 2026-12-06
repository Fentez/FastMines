#pragma once

static RECT rcSideClose, rcPrev, rcPlay, rcNext, rcVolM, rcVolP, rcVolBar, rcFolder, rcList, rcNow, rcShuf, rcRep, rcPlPrev, rcPlNext, rcPlName, rcAdd;
static int sideRowH, sideRows, sidePad;
enum { SH_NONE = -1, SH_CLOSE = 0, SH_PREV, SH_PLAY, SH_NEXT, SH_VMINUS, SH_VPLUS, SH_VBAR, SH_FOLDER, SH_SHUF, SH_REP, SH_PLPREV, SH_PLNEXT, SH_PLNAME, SH_ADD, SH_ROW0 = 100 };
static const wchar_t* BAR_LABELS_[2][4] = {
    {L"Підказки ймовірностей (H)", L"Музик бокс (M)", L"Магазин (B)", L"Статистика (T)"},
    {L"Mine probabilities (H)", L"Music box (M)", L"Shop (B)", L"Stats (T)"},
};
#define BAR_LABELS (BAR_LABELS_[langEn])
static wchar_t toastMsg[128];
static int toastIcon;
static bool toastOn;

static void sideGeometry() {
    sidePad = SF(10);
    const int L = rcSide.left + sidePad, R = rcSide.right - sidePad, t = sidePad;
    rcSideClose = { R - SF(24), t + SF(2), R, t + SF(26) };
    rcNow = { L, t + SF(34), R, t + SF(86) };
    const int btn = SF(34), sp = SF(10), tot = 3 * btn + 2 * sp, x0 = (L + R) / 2 - tot / 2, y2 = rcNow.bottom + SF(8), sb = SF(28);
    rcPrev = { x0, y2, x0 + btn, y2 + btn };
    rcPlay = { x0 + btn + sp, y2, x0 + 2 * btn + sp, y2 + btn };
    rcNext = { x0 + 2 * (btn + sp), y2, x0 + 3 * btn + 2 * sp, y2 + btn };
    rcShuf = { L, y2 + (btn - sb) / 2, L + sb, y2 + (btn + sb) / 2 };
    rcRep = { R - sb, rcShuf.top, R, rcShuf.bottom };
    const int y3 = y2 + btn + SF(10);
    rcVolM = { L, y3, L + SF(26), y3 + SF(26) };
    rcVolP = { R - SF(26), y3, R, y3 + SF(26) };
    rcVolBar = { rcVolM.right + SF(6), y3 + SF(9), rcVolP.left - SF(6), y3 + SF(17) };
    const int y4 = y3 + SF(26) + SF(12), ph2 = SF(28);
    rcPlPrev = { L, y4, L + ph2, y4 + ph2 };
    rcPlNext = { R - ph2, y4, R, y4 + ph2 };
    rcPlName = { rcPlPrev.right + SF(4), y4, rcPlNext.left - SF(4), y4 + ph2 };
    rcFolder = { R - SF(34), ch - sidePad - SF(30), R, ch - sidePad };
    rcAdd = { L, rcFolder.top, rcFolder.left - SF(6), rcFolder.bottom };
    sideRowH = SF(26);
    const int top = y4 + ph2 + SF(8), bottom = rcFolder.top - SF(8);
    sideRows = imax(1, (bottom - top) / sideRowH);
    rcList = { L, top, R, top + sideRows * sideRowH };
}

static void placeLayout() {
    sideW = musicOpen ? SF(236) : 0;
    gameW = cw - sideW;
    const int gridW = W * cs - gap, gridH = H * cs - gap;
    const int hw = imax(gridW, hdrMin), hl = (gameW - hw) / 2;
    const int top = (ch - (4 * margin + hh + bb + gridH)) / 2 + margin;
    gx = (gameW - gridW) / 2;
    gy = top + hh + margin;
    rcCounter = { hl, top, hl + boxW, top + hh };
    rcTimer = { hl + hw - boxW, top, hl + hw, top + hh };
    const int sp = imax(4, hh / 7), bx = (gameW - (hh + 2 * sp + 2 * fb)) / 2, fy = top + (hh - fb) / 2;
    rcMenu = { bx, fy, bx + fb, fy + fb };
    rcButton = { bx + fb + sp, top, bx + fb + sp + hh, top + hh };
    rcFull = { rcButton.right + sp, fy, rcButton.right + sp + fb, fy + fb };
    const int by = gy + gridH + margin, bsp = imax(3, bb / 8);
    rcBar = { hl, by, hl + hw, by + bb };
    for (int k = 0; k < 4; ++k) {
        const int x = hl + hw - (4 - k) * bb - (3 - k) * bsp;
        rcBarBtn[k] = { x, by, x + bb, by + bb };
    }
    rcInfo = { hl, by, rcBarBtn[0].left - bsp, by + bb };
    rcSide = { gameW, 0, cw, ch };
    if (musicOpen) sideGeometry();
}

static void headerMetrics(int f) {
    uiF = f;
    margin = S(10) * f / 100; hh = S(44) * f / 100; boxW = S(92) * f / 100; radius = S(10) * f / 100;
    hdrPx = S(21) * f / 100; symPx = S(24) * f / 100; bb = S(30) * f / 100; smallPx = imax(9, S(13) * f / 100);
    fb = hh * 3 / 4;
    const int hdr = 2 * boxW + hh + 2 * imax(4, hh / 7) + 2 * fb + 2 * S(8) * f / 100;
    const int bar = 4 * bb + 3 * imax(3, bb / 8) + S(150) * f / 100;
    hdrMin = imax(hdr, bar);
}

template <class T> static void del(T& h) { if (h) { DeleteObject(h); h = NULL; } }
static HFONT mkFont(int px, int weight, const wchar_t* face) {
    return CreateFontW(-px, 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
}
static void adjustRect(RECT* r) {
    if (pAdjustForDpi) pAdjustForDpi(r, STYLE, FALSE, 0, dpi);
    else AdjustWindowRectEx(r, STYLE, FALSE, 0);
}

static void buildMetrics(const RECT* where) {
    gap = imax(1, S(1));
    headerMetrics(100);
    int side = musicOpen ? S(236) : 0;
    MONITORINFO mi = {};
    mi.cbSize = sizeof mi;
    GetMonitorInfoW(where ? MonitorFromRect(where, MONITOR_DEFAULTTONEAREST) : MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &mi);
    const int minCs = imax(10, D(10));
    auto fitCs = [&](int aw, int ah) { return imin((aw - side - 2 * margin + gap) / W, (ah - 4 * margin - hh - bb + gap) / H); };
    if (fullscreen) {
        cw = mi.rcMonitor.right - mi.rcMonitor.left;
        ch = mi.rcMonitor.bottom - mi.rcMonitor.top;
        cs = fitCs(cw, ch);
        headerMetrics(imax(100, imin(200, cs * 100 / imax(1, S(24)))));
        if (musicOpen) side = SF(236);
        cs = imax(minCs, fitCs(cw, ch));
    } else {
        RECT nc = { 0, 0, 0, 0 };
        adjustRect(&nc);
        const int availW = (mi.rcWork.right - mi.rcWork.left) - (nc.right - nc.left);
        const int availH = (mi.rcWork.bottom - mi.rcWork.top) - (nc.bottom - nc.top) - D(20);
        const int want = imax(S(24), imin(S(34), (hdrMin + gap + W - 1) / W));
        cs = imin(want, fitCs(availW, availH));
        cs = imax(cs, imin(S(24), minCs));
        cw = imax(2 * margin + W * cs - gap, 2 * margin + hdrMin) + side;
        ch = 4 * margin + hh + bb + H * cs - gap;
        if (musicOpen) ch = imax(ch, S(480));
    }
    placeLayout();
    numPx = imax(8, cs * 17 / 24);
    hintPx = imax(7, cs * 36 / 100);
    if (memDC) {
        SelectObject(memDC, GetStockObject(SYSTEM_FONT));
        SelectObject(memDC, GetStockObject(DC_PEN));
    }
    del(fNum); del(fHdr); del(fHdrS); del(fSmall); del(fSmallB); del(fHint); del(fTitle); del(fBarSym); del(fBig);
    fNum = mkFont(numPx, FW_BOLD, L"Segoe UI");
    fHdr = mkFont(hdrPx, FW_BOLD, L"Consolas");
    fHdrS = mkFont(hdrPx * 4 / 5, FW_BOLD, L"Consolas");
    fSmall = mkFont(smallPx, FW_NORMAL, L"Segoe UI");
    fSmallB = mkFont(smallPx, FW_BOLD, L"Segoe UI");
    fHint = mkFont(hintPx, FW_BOLD, L"Segoe UI");
    fTitle = mkFont(smallPx * 17 / 10, FW_BOLD, L"Segoe UI");
    fBarSym = mkFont(bb * 52 / 100, FW_BOLD, L"Segoe UI");
    fBig = mkFont(imax(smallPx * 2, imin(gameW, ch) / 16), FW_BLACK, L"Segoe UI");
    buildTiles();
}

static wchar_t shownCounter[16], shownTimer[32];
static COLORREF shownTimerCol;
static int shownHdr = -1;
struct BarSig { int lvl, xpPix, coins, parry, hints, music, hoverBtn, mode, approx, toast, cool; };
static BarSig shownBar;

static void hdrBox(const RECT& r, bool timer, const wchar_t* s, COLORREF c) {
    fill(memDC, r, C_BG);
    rrect(r, (float)radius, C_PANEL);
    const int h = r.bottom - r.top;
    const float icx = r.left + h * 0.40f, icy = (r.top + r.bottom) * 0.5f, is = h * 0.50f;
    const COLORREF ic = blend(C_PANEL, c, 150);
    if (timer && (state == PARRY || mode == ENDLESS)) icSwords(icx, icy, is * 1.15f, state == PARRY ? c : ic);
    else if (timer) icClock(icx, icy, is, ic);
    else if (mode == ENDLESS) icCheck(icx, icy, is * 1.1f, ic);
    else icMine(icx, icy, is, ic, false);
    const RECT tr = { r.left + h * 64 / 100, r.top, r.right - h / 7, r.bottom };
    const int n = wlen(s);
    const bool small = textW(memDC, fHdr, s) > tr.right - tr.left;
    text(memDC, small ? fHdrS : fHdr, small ? hdrPx * 4 / 5 : hdrPx, tr, s, n, c);
    markDirty(r);
}

static void drawHdrButtons(int btn) {
    const RECT all = { rcMenu.left, rcButton.top, rcFull.right, rcButton.bottom };
    fill(memDC, all, C_BG);
    const float r3 = radius * 0.8f;
    rrect(rcMenu, r3, hoverHdr == 0 ? C_HOVER : C_BTN);
    icMenu((rcMenu.left + rcMenu.right) * 0.5f, (rcMenu.top + rcMenu.bottom) * 0.5f, (float)fb, C_TEXT);
    rrect(rcFull, r3, hoverHdr == 2 ? C_HOVER : C_BTN);
    icFull((rcFull.left + rcFull.right) * 0.5f, (rcFull.top + rcFull.bottom) * 0.5f, (float)fb, fullscreen, C_TEXT);
    const COLORREF bg = btn == 2 ? C_WIN : btn == 1 ? C_BOOM : C_BTN;
    rrect(rcButton, (float)radius, hoverHdr == 1 ? blend(bg, RGB(255, 255, 255), 30) : bg);
    const float cx = (rcButton.left + rcButton.right) * 0.5f, cy = (rcButton.top + rcButton.bottom) * 0.5f;
    if (btn == 2) starF(cx, cy + hh * 0.02f, hh * 0.30f, RGB(255, 255, 255));
    else if (btn == 1) icX(cx, cy, hh * 0.15f, hh * 0.085f, RGB(255, 255, 255));
    else if (mode == ENDLESS) icHome(cx, cy + hh * 0.04f, (float)hh, C_TEXT);
    else icRestart(cx, cy, (float)hh, C_TEXT);
    markDirty(all);
}

static void fmtTimer(wchar_t* b, COLORREF* col) {
    if (mode == ENDLESS && state != PARRY) {
        wsprintfW(b, L"%d", infParries);
        *col = infParries ? C_TIMER : C_SUB;
        return;
    }
    if (state == PARRY) {
        if (parryHit) { wcpy(b, T(L"ЄСТЬ!", L"NICE!")); *col = C_WIN; return; }
        const int64_t left = parryImpact() - nowMs();
        wcpy(b, T(L"БИЙ!", L"HIT!"));
        *col = left > parryWin ? C_SUB : (tick() / 70) & 1 ? C_ACCENT : C_BOOM;
        return;
    }
    if (mode == RUSH && escape && state == PLAYING) {
        int64_t left = escLeft();
        if (left < 0) left = 0;
        wsprintfW(b, L"%d.%d", (int)(left / 1000), (int)(left % 1000 / 100));
        *col = left < 5000 ? ((tick() / 250) & 1 ? C_BOOM : C_TEXT) : left < 15000 ? C_BOOM : C_ACCENT;
        return;
    }
    const int64_t ms = elapsedMs();
    const int s = (int)(ms / 1000), f = (int)(ms % 1000);
    if (state == WON || state == LOST) {
        if (s < 100) wsprintfW(b, L"%d.%03d", s, f);
        else if (s < 1000) wsprintfW(b, L"%d.%02d", s, f / 10);
        else wsprintfW(b, L"%d", s);
    } else if (s < 1000) wsprintfW(b, L"%d.%d", s, f / 100);
    else wsprintfW(b, L"%d", s);
    *col = state == WON && sum.record ? C_RECORD : C_TIMER;
}

static BarSig barSig() {
    int into = 0, need = 1;
    BarSig s;
    s.lvl = levelOf(xpTotal(), &into, &need);
    s.xpPix = (int)((int64_t)into * 1000 / imax(1, need));
    s.coins = (int)coins();
    s.parry = mode == PARRYMODE ? parryLeft : mode == ENDLESS ? infParries : -1;
    s.cool = 0;
    if (mode == ULTRAKILL && (state == PLAYING || state == PARRY)) {
        const int64_t left = parryReadyAt - nowMs();
        if (left > 0) s.cool = 1 + (int)(left * 19 / ULTRA_REGEN);
    }
    s.hints = hintsOn;
    s.music = musicOpen;
    s.hoverBtn = hoverBtn;
    s.mode = mode;
    s.approx = hintsOn && (probApprox || probGeo);
    s.toast = toastOn;
    return s;
}

static void drawBar(const BarSig& s) {
    const RECT all = { rcBar.left, rcBar.top, rcBar.right, rcBar.bottom + 1 };
    fill(memDC, all, C_BG);
    for (int k = 0; k < 4; ++k) {
        const bool on = (k == 0 && s.hints) || (k == 1 && s.music);
        rrect(rcBarBtn[k], radius * 0.75f, on ? C_ACCENT : k == s.hoverBtn ? C_HOVER : C_BTN);
        const COLORREF fg = on ? C_BG : C_TEXT;
        const float cx = (rcBarBtn[k].left + rcBarBtn[k].right) * 0.5f, cy = (rcBarBtn[k].top + rcBarBtn[k].bottom) * 0.5f;
        switch (k) {
        case 0: { const wchar_t* ic = s.approx ? L"≈" : L"%"; text(memDC, fBarSym, bb * 52 / 100, rcBarBtn[k], ic, 1, fg); break; }
        case 1: icNote(cx, cy, bb * 0.9f, fg); break;
        case 2: icBag(cx, cy + bb * 0.03f, bb * 0.9f, fg); break;
        default: icChart(cx, cy, bb * 0.9f, fg); break;
        }
    }
    const int h = rcInfo.bottom - rcInfo.top;
    const float cy = rcInfo.top + h * 0.5f;
    if (s.hoverBtn >= 0) {
        RECT lr = { rcInfo.left + SF(2), rcInfo.top, rcInfo.right, rcInfo.bottom };
        textBox(memDC, fSmall, lr, BAR_LABELS[s.hoverBtn], C_SUB, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS);
    } else {
        const float bx = rcInfo.left + h * 0.5f, rr = h * 0.43f, rt = fmaxv(1.5f, h * 0.075f);
        ringF(bx, cy, rr, rt, C_BTN);
        arcF(bx, cy, rr, rt, -PI_F / 2, TAU_F * s.xpPix / 1000.f, C_ACCENT);
        circleF(bx, cy, h * 0.30f, C_ACCENT);
        wchar_t b[32];
        wsprintfW(b, L"%d", s.lvl);
        const RECT lr = { (int)(bx - h * 0.5f), rcInfo.top, (int)(bx + h * 0.5f) + 1, rcInfo.bottom };
        text(memDC, fSmallB, smallPx, lr, b, wlen(b), C_BG);
        int x = rcInfo.left + h + SF(6);
        const float cr = smallPx * 0.50f;
        icCoin(x + cr, cy, cr);
        x += (int)(2 * cr) + SF(5);
        wsprintfW(b, L"%d", s.coins);
        textAt(memDC, fSmallB, x, (int)cy + smallPx * 36 / 100, b, C_TEXT, TA_LEFT | TA_BASELINE);
        x += textW(memDC, fSmallB, b) + SF(12);
        if (s.parry >= 0 || s.mode == ULTRAKILL) {
            const bool ultra = s.mode == ULTRAKILL, ready = ultra ? !s.cool : s.parry > 0;
            const COLORREF pc = ready ? (ultra ? C_BOOM : C_ACCENT) : C_SUB;
            const float icx = x + h * 0.3f;
            icSwords(icx, cy, h * 0.62f, pc);
            if (ultra && s.cool) arcF(icx, cy, h * 0.44f, fmaxv(1.5f, h * 0.07f), -PI_F / 2, TAU_F * (20 - s.cool) / 20.f, C_ACCENT);
            if (ultra) wcpy(b, L"∞"); else wsprintfW(b, L"%d", s.parry);
            textAt(memDC, fSmallB, x + (int)(h * 0.62f) + SF(3), (int)cy + smallPx * 36 / 100, b, pc, TA_LEFT | TA_BASELINE);
        } else if (s.mode == RUSH) icClock(x + h * 0.3f, cy, h * 0.62f, C_ACCENT);
    }
    SetTextAlign(memDC, TA_CENTER | TA_BASELINE);
    markDirty(all);
}

static void drawSide() {
    if (!musicOpen) return;
    fill(memDC, rcSide, C_PANEL);
    const RECT edge = { rcSide.left, 0, rcSide.left + imax(1, SF(1)), ch };
    fill(memDC, edge, blend(C_PANEL, C_BTN, 170));
    const int L = rcSide.left + sidePad;
    const float hy = (rcSideClose.top + rcSideClose.bottom) * 0.5f;
    icNote(L + SF(8), hy, (float)SF(20), C_ACCENT);
    RECT tr0 = { L + SF(22), rcSideClose.top, rcSideClose.left, rcSideClose.bottom };
    textBox(memDC, fSmallB, tr0, T(L"Музик бокс", L"Music box"), C_TEXT, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
    const float ccx = (rcSideClose.left + rcSideClose.right) * 0.5f;
    if (hoverSide == SH_CLOSE) circleF(ccx, hy, SF(12) * 1.f, C_HOVER);
    icX(ccx, hy, SF(9) * 0.5f, fmaxv(1.3f, SF(2) * 0.85f), hoverSide == SH_CLOSE ? C_TEXT : C_SUB);
    rrect(rcNow, (float)radius, C_BG);
    const bool playing = musPlaying && !musPaused;
    wchar_t nm[100];
    trackName(musTrack, nm);
    RECT tr = { rcNow.left + SF(10), rcNow.top + SF(7), rcNow.right - SF(30), rcNow.top + SF(7) + smallPx * 3 / 2 };
    textBox(memDC, fSmallB, tr, nm, C_TEXT, DT_SINGLELINE | DT_END_ELLIPSIS | DT_LEFT);
    wchar_t st[96];
    if (panicOn) wcpy(st, T(L"Паніка! Тікай з поля", L"Panic! Get off the board"));
    else if (!musPlaying) wcpy(st, T(L"Зупинено", L"Stopped"));
    else if (musPaused) wcpy(st, T(L"Пауза", L"Paused"));
    else wsprintfW(st, T(L"Грає · %s", L"Playing · %s"), playPl >= 0 && playPl < nPls ? pls[playPl].name : T(L"усі треки", L"all tracks"));
    RECT sr = { tr.left, tr.bottom + SF(3), rcNow.right - SF(10), rcNow.bottom - SF(4) };
    textBox(memDC, fSmall, sr, st, panicOn ? C_BOOM : playing ? C_ACCENT : C_SUB, DT_SINGLELINE | DT_LEFT | DT_END_ELLIPSIS);
    if (playing) {
        static const float hs[3] = { 0.55f, 1.f, 0.75f };
        const float bw = SF(4) * 1.f, base = rcNow.top + SF(23) * 1.f, x0 = rcNow.right - SF(24) * 1.f;
        for (int k = 0; k < 3; ++k) rrectF(x0 + k * (bw + SF(2)), base - SF(14) * hs[k], bw, SF(14) * hs[k], bw * 0.4f, panicOn ? C_BOOM : C_ACCENT);
    }
    const RECT* bt[3] = { &rcPrev, &rcPlay, &rcNext };
    for (int k = 0; k < 3; ++k) {
        const float cx = (bt[k]->left + bt[k]->right) * 0.5f, cy = (bt[k]->top + bt[k]->bottom) * 0.5f, s = (float)(bt[k]->right - bt[k]->left);
        const bool hv = hoverSide == SH_PREV + k;
        if (k == 1) {
            circleF(cx, cy, s * 0.56f, hv ? blend(C_ACCENT, RGB(255, 255, 255), 50) : C_ACCENT);
            if (playing) icPause(cx, cy, s * 0.9f, C_BG); else icPlay(cx + s * 0.04f, cy, s * 0.9f, C_BG);
        } else {
            circleF(cx, cy, s * 0.5f, hv ? C_HOVER : C_BTN);
            icSkip(cx, cy, s * 0.72f, k == 0 ? -1 : 1, C_TEXT);
        }
    }
    {
        const float s = (float)(rcShuf.right - rcShuf.left), cy = (rcShuf.top + rcShuf.bottom) * 0.5f;
        const float sx = (rcShuf.left + rcShuf.right) * 0.5f, rx = (rcRep.left + rcRep.right) * 0.5f;
        if (hoverSide == SH_SHUF) circleF(sx, cy, s * 0.5f, C_HOVER);
        if (hoverSide == SH_REP) circleF(rx, cy, s * 0.5f, C_HOVER);
        icShuffle(sx, cy, s * 0.82f, musShuffle ? C_ACCENT : C_SUB);
        icRepeat(rx, cy, s * 0.82f, musRepeat ? C_ACCENT : C_SUB, musRepeat == 2);
        if (musShuffle) circleF(sx, cy + s * 0.46f, fmaxv(1.2f, s * 0.06f), C_ACCENT);
        if (musRepeat) circleF(rx, cy + s * 0.46f, fmaxv(1.2f, s * 0.06f), C_ACCENT);
    }
    const RECT* vb[2] = { &rcVolM, &rcVolP };
    for (int k = 0; k < 2; ++k) {
        rrect(*vb[k], radius * 0.7f, hoverSide == SH_VMINUS + k ? C_HOVER : C_BTN);
        const float cx = (vb[k]->left + vb[k]->right) * 0.5f, cy = (vb[k]->top + vb[k]->bottom) * 0.5f, a = SF(5) * 1.f, w = fmaxv(1.3f, SF(2) * 0.8f);
        lineF(cx - a, cy, cx + a, cy, w, C_TEXT);
        if (k) lineF(cx, cy - a, cx, cy + a, w, C_TEXT);
    }
    const float segW = (rcVolBar.right - rcVolBar.left) / 10.f, segH = (float)(rcVolBar.bottom - rcVolBar.top);
    for (int k = 0; k < 10; ++k)
        rrectF(rcVolBar.left + k * segW, (float)rcVolBar.top, segW - fmaxv(1.f, SF(2) * 1.f), segH, segH * 0.35f, k < musVol ? C_ACCENT : C_BTN);
    {
        const RECT* ar[2] = { &rcPlPrev, &rcPlNext };
        for (int k = 0; k < 2; ++k) {
            const float cx = (ar[k]->left + ar[k]->right) * 0.5f, cy = (ar[k]->top + ar[k]->bottom) * 0.5f, a = SF(4) * 1.f;
            rrect(*ar[k], radius * 0.7f, hoverSide == SH_PLPREV + k ? C_HOVER : C_BG);
            const float d = k ? 1.f : -1.f, w = fmaxv(1.3f, SF(2) * 0.85f);
            lineF(cx - d * a * 0.5f, cy - a, cx + d * a * 0.5f, cy, w, C_TEXT);
            lineF(cx + d * a * 0.5f, cy, cx - d * a * 0.5f, cy + a, w, C_TEXT);
        }
        rrect(rcPlName, radius * 0.7f, hoverSide == SH_PLNAME ? C_HOVER : C_BG);
        wchar_t pn[64];
        wsprintfW(pn, L"%s  ·  %d", viewPl >= 0 && viewPl < nPls ? pls[viewPl].name : T(L"Усі треки", L"All tracks"), listCount(viewPl));
        RECT pr = { rcPlName.left + SF(8), rcPlName.top, rcPlName.right - SF(20), rcPlName.bottom };
        textBox(memDC, fSmallB, pr, pn, C_TEXT, DT_SINGLELINE | DT_VCENTER | DT_CENTER | DT_END_ELLIPSIS);
        const float mx = rcPlName.right - SF(11) * 1.f, my = (rcPlName.top + rcPlName.bottom) * 0.5f, a = SF(3) * 1.f;
        lineF(mx - a, my - a * 0.5f, mx, my + a * 0.5f, fmaxv(1.2f, SF(2) * 0.8f), C_SUB);
        lineF(mx, my + a * 0.5f, mx + a, my - a * 0.5f, fmaxv(1.2f, SF(2) * 0.8f), C_SUB);
    }
    const int cnt = listCount(viewPl);
    if (sideScroll > imax(0, cnt - sideRows)) sideScroll = imax(0, cnt - sideRows);
    int drawn = 0;
    for (int r = 0; r < sideRows; ++r) {
        const int k = sideScroll + r;
        if (k >= cnt) break;
        const int t = listTrack(viewPl, k);
        ++drawn;
        const RECT row = { rcList.left, rcList.top + r * sideRowH, rcList.right, rcList.top + (r + 1) * sideRowH - imax(1, SF(2)) };
        const bool cur = t == musTrack && musPlaying && !panicOn;
        if (cur || hoverSide == SH_ROW0 + k) rrect(row, radius * 0.7f, cur ? C_BTN : C_BG);
        if (cur) rrectF((float)row.left + SF(4), (float)row.top + SF(6), (float)SF(3), (float)(row.bottom - row.top - SF(12)), SF(3) * 0.5f, C_ACCENT);
        const bool ok = trackPlayable(t);
        trackName(t, nm);
        wchar_t tag[32] = L"";
        int price = 0;
        if (!ok) {
            const Item* it = t < 100 ? findItem(CAT_MUSIC, t) : findItem(CAT_EXTRA, X_MUSIC);
            if (it && it->grant) wsprintfW(tag, T(L"рів. %d", L"lv. %d"), it->lvl);
            else if (it) { wsprintfW(tag, L"%d", it->price); price = 1; }
        } else if (t < 100) wcpy(tag, T(L"вбуд.", L"built-in"));
        const int tw = tag[0] ? textW(memDC, fSmall, tag) + SF(6) + (price ? smallPx : 0) : 0;
        RECT nr = { row.left + SF(12), row.top, row.right - SF(6) - tw - (ok ? 0 : SF(16)), row.bottom };
        textBox(memDC, fSmall, nr, nm, ok ? C_TEXT : C_SUB, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_LEFT);
        if (tag[0]) {
            RECT gr = { row.right - SF(6) - tw, row.top, row.right - SF(6), row.bottom };
            textBox(memDC, fSmall, gr, tag, ok ? C_SUB : C_ACCENT, DT_SINGLELINE | DT_VCENTER | DT_RIGHT);
            if (price) icCoin(gr.left + smallPx * 0.45f, (row.top + row.bottom) * 0.5f, smallPx * 0.42f);
        }
        if (!ok) icLock(row.right - SF(6) - tw - SF(10) * 1.f, (row.top + row.bottom) * 0.5f, (float)SF(14), C_SUB);
    }
    const wchar_t* hint = nullptr;
    if (viewPl >= 0 && !cnt) hint = T(L"Плейлист порожній. ПКМ по треку в «Усі треки» → «Додати до плейлиста».", L"Playlist is empty. Right-click a track in “All tracks” → “Add to playlist”.");
    else if (viewPl < 0 && !nMusFiles)
        hint = ownTracks() ? T(L"«Додати трек» — свої mp3, ogg, wav, flac, mid. ПКМ по треку — плейлисти.", L"“Add track” — your mp3, ogg, wav, flac, mid. Right-click a track — playlists.")
                           : T(L"Свої треки — в магазині («Особливе»). ПКМ по треку — плейлисти.", L"Own tracks are in the shop (“Special”). Right-click a track — playlists.");
    if (hint) {
        RECT hr = { rcList.left + SF(4), rcList.top + drawn * sideRowH + SF(8), rcList.right - SF(4), rcList.bottom };
        RECT cr = hr;
        SelectObject(memDC, fSmall);
        DrawTextW(memDC, hint, -1, &cr, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
        if (cr.bottom <= hr.bottom) textBox(memDC, fSmall, hr, hint, C_SUB, DT_WORDBREAK | DT_LEFT);
    }
    rrect(rcAdd, (float)radius, hoverSide == SH_ADD ? C_HOVER : C_BTN);
    const wchar_t* addT = T(L"Додати трек", L"Add track");
    const int aw = textW(memDC, fSmall, addT) + SF(22);
    const int ax = (rcAdd.left + rcAdd.right - aw) / 2;
    const float acy = (rcAdd.top + rcAdd.bottom) * 0.5f, pa = SF(5) * 1.f, pw2 = fmaxv(1.3f, SF(2) * 0.85f);
    const COLORREF ac = ownTracks() ? C_TEXT : C_SUB;
    lineF(ax + SF(7) - pa, acy, ax + SF(7) + pa, acy, pw2, ac);
    lineF(ax + SF(7) * 1.f, acy - pa, ax + SF(7) * 1.f, acy + pa, pw2, ac);
    textAt(memDC, fSmall, ax + SF(20), (rcAdd.top + rcAdd.bottom) / 2 + smallPx * 36 / 100, addT, ac, TA_LEFT | TA_BASELINE);
    rrect(rcFolder, (float)radius, hoverSide == SH_FOLDER ? C_HOVER : C_BTN);
    icFolder((rcFolder.left + rcFolder.right) * 0.5f, (rcFolder.top + rcFolder.bottom) * 0.5f, (float)SF(18), C_TEXT);
    SetTextAlign(memDC, TA_CENTER | TA_BASELINE);
    markDirty(rcSide);
}

static int sideHit(int x, int y) {
    if (!musicOpen || x < rcSide.left) return SH_NONE;
    const POINT p = { x, y };
    if (PtInRect(&rcSideClose, p)) return SH_CLOSE;
    if (PtInRect(&rcPrev, p)) return SH_PREV;
    if (PtInRect(&rcPlay, p)) return SH_PLAY;
    if (PtInRect(&rcNext, p)) return SH_NEXT;
    if (PtInRect(&rcShuf, p)) return SH_SHUF;
    if (PtInRect(&rcRep, p)) return SH_REP;
    if (PtInRect(&rcVolM, p)) return SH_VMINUS;
    if (PtInRect(&rcVolP, p)) return SH_VPLUS;
    RECT vb = rcVolBar;
    InflateRect(&vb, 0, SF(6));
    if (PtInRect(&vb, p)) return SH_VBAR;
    if (PtInRect(&rcPlPrev, p)) return SH_PLPREV;
    if (PtInRect(&rcPlNext, p)) return SH_PLNEXT;
    if (PtInRect(&rcPlName, p)) return SH_PLNAME;
    if (PtInRect(&rcAdd, p)) return SH_ADD;
    if (PtInRect(&rcFolder, p)) return SH_FOLDER;
    if (PtInRect(&rcList, p)) {
        const int k = sideScroll + (y - rcList.top) / sideRowH;
        if (k < listCount(viewPl)) return SH_ROW0 + k;
    }
    return SH_NONE;
}

static void drawSummary() {
    const Summary& s = sum;
    const int gridW = W * cs - gap, gridH = H * cs - gap;
    GdiFlush();
    for (int y = imax(0, gy); y < imin(bufH, gy + gridH); ++y) {
        uint32_t* row = bufPx + (size_t)y * bufW;
        for (int x = imax(0, gx); x < imin(bufW, gx + gridW); ++x) row[x] = (row[x] >> 1) & 0x7F7F7Fu;
    }
    struct Line { wchar_t t[300]; HFONT f; COLORREF c; int kind; bool opt; };
    static Line ln[14];
    int n = 0;
    bool opt = false;
    auto add = [&](HFONT f, COLORREF c, int kind) -> wchar_t* { Line& l = ln[n++]; l.f = f; l.c = c; l.kind = kind; l.opt = opt; l.t[0] = 0; return l.t; };
    const COLORREF ac = s.won ? C_WIN : C_BOOM;
    wcpy(add(fTitle, ac, 0),
         s.won ? T(L"Перемога!", L"Victory!") : s.reason == LR_PARRY ? T(L"Не встиг парирувати!", L"Missed the parry!") : s.reason == LR_TIME ? T(L"Час вийшов!", L"Time's up!") : T(L"Бабах!", L"Boom!"));
    wchar_t t1[32], t2[32];
    fmtFixed(t1, s.ms, 3);
    wsprintfW(add(fSmallB, s.record ? C_RECORD : C_TEXT, 0), T(L"Час: %s с%s", L"Time: %s s%s"), t1, s.record ? T(L"   ★ новий рекорд!", L"   ★ new record!") : L"");
    if (s.won) {
        fmtFixed(t2, s.ms > 0 ? (int64_t)s.bv * 100000 / s.ms : 0, 2);
        wsprintfW(add(fSmall, C_TEXT, 0), T(L"3BV: %d   ·   3BV/с: %s", L"3BV: %d   ·   3BV/s: %s"), s.bv, t2);
    } else wsprintfW(add(fSmall, C_TEXT, 0), T(L"3BV: %d з %d", L"3BV: %d of %d"), s.bvDone, s.bv);
    opt = true;
    wsprintfW(add(fSmall, C_TEXT, 0), T(L"Кліків: %d   ·   ефективність %d%%", L"Clicks: %d   ·   efficiency %d%%"), s.clicks, s.clicks ? s.bvDone * 100 / s.clicks : 0);
    opt = false;
    if (s.parries) wsprintfW(add(fSmall, C_ACCENT, 0), T(L"Парирувань: %d   ·   +%d XP", L"Parries: %d   ·   +%d XP"), s.parries, s.parryXp);
    if (s.escBonus) wsprintfW(add(fSmallB, C_ACCENT, 3), T(L"+%d   ·   +%d XP   ·   втеча +%d", L"+%d   ·   +%d XP   ·   escape +%d"), s.coins, s.xp, s.escBonus);
    else wsprintfW(add(fSmallB, C_ACCENT, 3), L"+%d   ·   +%d XP", s.coins, s.xp);
    int into = 0, need = 1;
    const int lvl = levelOf(xpTotal(), &into, &need);
    wsprintfW(add(fSmall, C_TEXT, 1), T(L"Рівень %d   ·   %d / %d XP", L"Level %d   ·   %d / %d XP"), lvl, into, need);
    if (s.levelUp) {
        wsprintfW(add(fSmallB, C_ACCENT, 0), T(L"Новий рівень %d!", L"New level %d!"), s.lvlAfter);
        if (s.unlock[0]) wsprintfW(add(fSmall, C_TEXT, 0), T(L"Відкрито: %s", L"Unlocked: %s"), s.unlock);
    }
    opt = true;
    wsprintfW(add(fSmall, C_SUB, 0), T(L"Ігор %I64d · перемог %I64d (%I64d%%) · серія %I64d (макс. %I64d)", L"Games %I64d · wins %I64d (%I64d%%) · streak %I64d (best %I64d)"), s.games, s.wins,
              s.games ? s.wins * 100 / s.games : 0, s.streak, s.bestStreak);
    opt = false;
    if (s.assisted) wcpy(add(fSmall, C_SUB, 0), T(L"З підказками: нагороди ×0.3, без рекордів", L"With hints: rewards ×0.3, no records"));
    opt = true;
    wcpy(add(fSmall, C_SUB, 4), T(L"Клік — сховати   ·   F2 — нова гра", L"Click — hide   ·   F2 — new game"));

    const int pad = SF(16), br = SF(20), bw = imin(gameW - 2 * SF(10), SF(360)), iw = bw - 2 * pad;
    const float coinR = smallPx * 0.48f;
    int hts[14], total = 0;
    for (int i = 0; i < n; ++i) {
        RECT r = { 0, 0, iw, 0 };
        SelectObject(memDC, ln[i].f);
        DrawTextW(memDC, ln[i].t, -1, &r, DT_CALCRECT | DT_CENTER | DT_NOPREFIX | DT_WORDBREAK);
        hts[i] = (r.bottom - r.top) + SF(4) + (ln[i].kind == 1 ? SF(12) : 0) + (ln[i].kind == 4 ? SF(6) : 0) + (i == 0 ? SF(2) : 0);
        total += hts[i];
    }
    const int head = br + SF(8);
    for (int i = n - 1; i >= 0 && head + total + pad + br + SF(8) > ch; --i) {
        if (!ln[i].opt) continue;
        total -= hts[i];
        for (int j = i; j + 1 < n; ++j) { ln[j] = ln[j + 1]; hts[j] = hts[j + 1]; }
        --n;
    }
    const int bh = head + total + pad;
    int bx = (gameW - bw) / 2, by = gy + gridH / 2 - bh / 2;
    by = imax(br + SF(4), imin(ch - bh - SF(4), by));
    const RECT box = { bx, by, bx + bw, by + bh };
    const float rad = radius * 1.6f, cx = bx + bw * 0.5f;
    shadowF(box, rad, (float)SF(18), 170);
    rrect(box, rad, C_PANEL);
    rrectLine(box, rad, fmaxv(1.f, SF(1) * 1.2f), blend(C_PANEL, ac, 150));
    circleF(cx, (float)by, br + SF(5) * 1.f, C_PANEL);
    circleF(cx, (float)by, (float)br, ac);
    const COLORREF wc = RGB(255, 255, 255);
    if (s.won) starF(cx, by + br * 0.04f, br * 0.66f, wc);
    else if (s.reason == LR_TIME) icClock(cx, (float)by, br * 1.25f, wc);
    else if (s.reason == LR_PARRY) icSwords(cx, (float)by, br * 1.2f, wc);
    else icMine(cx, (float)by, br * 1.35f, wc, false);
    int y = by + head;
    for (int i = 0; i < n; ++i) {
        RECT r = { bx + pad, y, bx + pad + iw, y + hts[i] };
        if (ln[i].kind == 4) r.top += SF(6);
        if (ln[i].kind == 3) {
            SelectObject(memDC, ln[i].f);
            const int tw = textW(memDC, ln[i].f, ln[i].t) + (int)(coinR * 2) + SF(6);
            const int x0 = bx + bw / 2 - tw / 2;
            icCoin(x0 + coinR, y + (hts[i] - SF(4)) * 0.5f, coinR);
            textAt(memDC, ln[i].f, x0 + (int)(coinR * 2) + SF(6), y, ln[i].t, ln[i].c);
        } else textBox(memDC, ln[i].f, r, ln[i].t, ln[i].c, DT_CENTER | DT_WORDBREAK);
        if (ln[i].kind == 1) {
            const float w = iw * 0.7f, x0 = bx + pad + (iw - w) * 0.5f, yb = (float)(y + hts[i] - SF(11)), bh2 = (float)imax(4, SF(6));
            rrectF(x0, yb, w, bh2, bh2 * 0.5f, C_BTN);
            rrectF(x0, yb, fmaxv(bh2, w * into / imax(1, need)), bh2, bh2 * 0.5f, C_ACCENT);
        }
        y += hts[i];
    }
    SetTextAlign(memDC, TA_CENTER | TA_BASELINE);
}

static wchar_t shownToast[128];
static RECT toastBox, toastText;
static float toastIc;
static int toastSplit() {
    int k = 0;
    while (toastMsg[k] && toastMsg[k] != L'\n') ++k;
    return k;
}
static void placeToast() {
    const int gridW = W * cs - gap, gridH = H * cs - gap, padX = SF(14), padY = SF(9);
    toastIc = smallPx * 1.7f;
    const int extra = 2 * padX + (int)toastIc + SF(10), k = toastSplit();
    const bool two = toastMsg[k] != 0;
    SIZE a = {}, b = {};
    SelectObject(memDC, fSmallB);
    GetTextExtentPoint32W(memDC, toastMsg, k, &a);
    if (two) { SelectObject(memDC, fSmall); GetTextExtentPoint32W(memDC, toastMsg + k + 1, wlen(toastMsg + k + 1), &b); }
    const int lh = smallPx * 4 / 3, tw = imin(imax(a.cx, b.cx), imax(SF(60), gridW - SF(30) - extra)), th2 = two ? lh * 2 : lh;
    const int w = tw + extra, h = imax(th2, (int)toastIc) + 2 * padY;
    const int x = gx + (gridW - w) / 2, y = imax(gy + SF(14), gy + gridH - h - SF(14));
    toastBox = { x, y, x + w, y + h };
    const int tx = x + padX + (int)toastIc + SF(10), ty = y + (h - th2) / 2;
    toastText = { tx, ty, tx + tw, ty + th2 };
}
static RECT toastOuter() {
    const int b = SF(12);
    const RECT o = { toastBox.left - b, toastBox.top - b, toastBox.right + b, toastBox.bottom + b };
    const RECT g = { gx, gy, gx + W * cs - gap, gy + H * cs - gap };
    RECT r;
    IntersectRect(&r, &o, &g);
    return r;
}
static void drawToast() {
    const RECT& r = toastBox;
    const float rr = fminv((r.bottom - r.top) * 0.5f, (float)SF(16));
    shadowF(r, rr, (float)SF(12), darkTheme() ? 170 : 90);
    rrect(r, rr, C_BG);
    rrectLine(r, rr, fmaxv(1.f, (float)SF(1)), C_ACCENT, 170);
    const float tix = r.left + SF(14) + toastIc * 0.5f, tiy = (r.top + r.bottom) * 0.5f;
    switch (toastIcon) {
    case 1: icNote(tix, tiy, toastIc * 1.25f, C_ACCENT); break;
    case 2: icCoin(tix, tiy, toastIc * 0.55f); break;
    case 3: icSwords(tix, tiy, toastIc * 1.2f, C_ACCENT); break;
    case 4: icCheck(tix, tiy, toastIc * 1.1f, C_ACCENT); break;
    case 5: icHome(tix, tiy, toastIc * 1.15f, C_ACCENT); break;
    default: icLock(tix, tiy - toastIc * 0.12f, toastIc * 1.25f, C_ACCENT);
    }
    const int k = toastSplit(), lh = smallPx * 4 / 3;
    const UINT old = SetTextAlign(memDC, TA_LEFT | TA_TOP);
    SetTextColor(memDC, C_TEXT);
    SelectObject(memDC, fSmallB);
    RECT l1 = { toastText.left, toastText.top, toastText.right, toastText.top + lh };
    DrawTextW(memDC, toastMsg, k, &l1, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS | DT_NOPREFIX);
    if (toastMsg[k]) {
        SetTextColor(memDC, C_SUB);
        SelectObject(memDC, fSmall);
        RECT l2 = { toastText.left, toastText.top + lh, toastText.right, toastText.bottom };
        DrawTextW(memDC, toastMsg + k + 1, -1, &l2, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS | DT_NOPREFIX);
    }
    SetTextAlign(memDC, old);
}

enum { ANIM_ID = 4 };
static bool animTimerOn, ivDirty;
static bool ivBusy();
static void ivDraw();
static RECT ivRect();

static void blitTile(int t, int x, int y) {
    const size_t rowBytes = (size_t)cs * 4, tileStride = (size_t)NTILES * cs;
    const uint32_t* s = tilePx + (size_t)t * cs;
    uint32_t* d = bufPx + (size_t)y * bufW + x;
    for (int r = 0; r < cs; ++r, s += tileStride, d += bufW) __builtin_memcpy(d, s, rowBytes);
}
static bool animDone(int i, int64_t now) { return !animOn[i] || now - animT0[i] >= animDur[i]; }
static void drawCell(int i, int64_t now) {
    const int x = gx + (i % W) * cs, y = gy + (i / W) * cs, t = shown[i];
    if (!animOn[i]) { blitTile(t, x, y); return; }
    const int64_t el = now - animT0[i];
    if (el <= 0) { blitTile(animFrom[i], x, y); return; }
    if (el >= animDur[i]) { blitTile(t, x, y); return; }
    const float p = (float)el / animDur[i], e = p * p * (3 - 2 * p);
    const size_t tileStride = (size_t)NTILES * cs;
    const uint32_t* from = tilePx + (size_t)animFrom[i] * cs;
    if (animKind[i] == AK_FADE) {
        const uint32_t* to = tilePx + (size_t)t * cs;
        const uint32_t a = (uint32_t)(e * 256);
        for (int r = 0; r < cs; ++r) {
            uint32_t* d = bufPx + (size_t)(y + r) * bufW + x;
            const uint32_t *fa = from + r * tileStride, *ta = to + r * tileStride;
            for (int c = 0; c < cs; ++c) d[c] = mix32(fa[c], ta[c], a);
        }
        return;
    }
    blitTile(t, x, y);
    const int sz = cs - gap;
    if (sz > 512) return;
    const uint32_t a = (uint32_t)((1 - e) * 256), bg = px32(C_BG);
    if (!a) return;
    const float c = sz * 0.5f, inv = 1.f / (1 - 0.6f * e);
    static int16_t map[512];
    for (int k = 0; k < sz; ++k) {
        const float v = (k + 0.5f - c) * inv + c;
        map[k] = (int16_t)(v >= 0 && v < sz ? (int)v : -1);
    }
    for (int r = 0; r < sz; ++r) {
        if (map[r] < 0) continue;
        uint32_t* d = bufPx + (size_t)(y + r) * bufW + x;
        const uint32_t* sr = from + (size_t)map[r] * tileStride;
        for (int k = 0; k < sz; ++k) {
            if (map[k] < 0) continue;
            const uint32_t q = sr[map[k]];
            if (q != bg) d[k] = mix32(d[k], q, a);
        }
    }
}
static void drawGifLayer() {
    const float cy = fclampv(gy + (H * cs - gap) * 0.5f, ch * 0.3f, ch * 0.7f);
    clipX1 = gameW;
    drawGifs(gameW * 0.5f, cy, (float)gameW, (float)ch);
    clipX1 = 1 << 30;
}
static void animTick() {
    const bool busy = animN > 0 || gifBusy() || (mode == ENDLESS && ivBusy());
    if (busy && !animTimerOn) { SetTimer(hwnd, ANIM_ID, 15, NULL); animTimerOn = true; }
    else if (!busy && animTimerOn) { KillTimer(hwnd, ANIM_ID); animTimerOn = false; }
}

static void sync() {
    if (!tileDC) return;
    ensureBuffer();
    cv = { bufPx, bufW, bufH };
    bool full = needFull;
    wchar_t cb[16], tb[32];
    const int left = M - flags;
    if (mode == ENDLESS) wsprintfW(cb, L"%d", iSolved);
    else wsprintfW(cb, left < 0 ? L"-%02d" : L"%03d", left < 0 ? -left : left);
    COLORREF tc;
    fmtTimer(tb, &tc);
    const int btn = state == WON ? 2 : state == LOST ? 1 : 0;
    const BarSig bs = barSig();
    const bool chC = wcmp(cb, shownCounter) != 0, chT = wcmp(tb, shownTimer) != 0 || tc != shownTimerCol;
    const int hs = btn | ((hoverHdr + 1) << 4) | ((int)fullscreen << 8);
    const bool chB = hs != shownHdr, chBar = __builtin_memcmp(&bs, &shownBar, sizeof bs) != 0;
    if (overlayOn && (chC || chT || chB || chBar)) full = true;
    static bool fxWas;
    const bool gifOn = gifBusy();
    if (overlayOn && animN) full = true;
    const bool anim = fxActive() || gifOn, animOnly = (anim || fxWas) && !full && !overlayOn;
    if (anim || fxWas) full = true;
    fxWas = anim;
    if (bs.toast != shownBar.toast || (toastOn && wcmp(toastMsg, shownToast) != 0)) {
        full = true;
        wcpy(shownToast, toastOn ? toastMsg : L"");
    }
    if (toastOn && full) placeToast();
    const RECT tOut = toastOn ? toastOuter() : RECT{ 0, 0, 0, 0 };
    bool touched = false;
    const RECT gameRc = { 0, 0, gameW, ch };
    if (full) { const RECT all = { 0, 0, cw, ch }; fill(memDC, animOnly ? gameRc : all, C_BG); }
    if (full || chC) { wcpy(shownCounter, cb); hdrBox(rcCounter, false, cb, C_COUNTER); }
    if (full || chT) { wcpy(shownTimer, tb); shownTimerCol = tc; hdrBox(rcTimer, true, tb, tc); }
    if (full || chB) { shownHdr = hs; drawHdrButtons(btn); }
    if (full || chBar) { shownBar = bs; drawBar(bs); }
    const bool sideNow = (full && !animOnly) || sideDirty;
    if (sideNow) { drawSide(); sideDirty = false; }
    GdiFlush();
    const int64_t an = animNow();
    bool ivDrew = false;
    if (full || !overlayOn) {
        if (mode == ENDLESS) {
            if (full || ivDirty) {
                ivDraw();
                ivDrew = true;
                if (!full) { const RECT vr = ivRect(); markDirty(vr); touched = toastOn; }
                ivDirty = false;
            }
        } else {
            for (int i = 0; i < N; ++i) {
                const int t = tileFor(i);
                const bool chg = t != shown[i];
                if (!full && !chg) continue;
                if (chg) { animStart(i, shown[i], t, an); shown[i] = (uint8_t)t; }
                if (animOn[i] && !full) continue;
                drawCell(i, an);
                if (!full) {
                    const int x = gx + (i % W) * cs, y = gy + (i / W) * cs;
                    const RECT r = { x, y, x + cs, y + cs };
                    markDirty(r);
                    RECT q;
                    if (toastOn && IntersectRect(&q, &r, &tOut)) touched = true;
                }
            }
            for (int k = 0; k < animN;) {
                const int i = animList[k];
                if (!full) {
                    drawCell(i, an);
                    const int x = gx + (i % W) * cs, y = gy + (i / W) * cs;
                    const RECT r = { x, y, x + cs, y + cs };
                    markDirty(r);
                    RECT q;
                    if (toastOn && IntersectRect(&q, &r, &tOut)) touched = true;
                }
                if (animDone(i, an)) { animOn[i] = 0; animList[k] = animList[--animN]; }
                else ++k;
            }
            animReset = false;
        }
        if (anim) drawParryFx();
        if (gifOn && !overlayOn) drawGifLayer();
        if (toastOn && !overlayOn && (full || touched)) {
            if (!full) {
                if (mode == ENDLESS) { if (!ivDrew) ivDraw(); }
                else {
                    fill(memDC, tOut, C_BG);
                    GdiFlush();
                    for (int i = 0; i < N; ++i) {
                        const int x = gx + (i % W) * cs, y = gy + (i / W) * cs;
                        const RECT r = { x, y, x + cs, y + cs };
                        RECT q;
                        if (IntersectRect(&q, &r, &tOut)) drawCell(i, an);
                    }
                }
                markDirty(tOut);
            }
            drawToast();
        }
    }
    if (full && overlayOn) { drawSummary(); if (gifOn) drawGifLayer(); if (toastOn) drawToast(); }
    if (full) InvalidateRect(hwnd, animOnly && !sideNow ? &gameRc : NULL, FALSE);
    else if (dirtyMany) InvalidateRect(hwnd, &dirtyBox, FALSE);
    else for (int k = 0; k < dirtyN; ++k) InvalidateRect(hwnd, &dirtyList[k], FALSE);
    needFull = false;
    dirtyN = 0;
    dirtyMany = false;
    SetRectEmpty(&dirtyBox);
    dcTick();
    animTick();
}

static void refresh() {
    sync();
    UpdateWindow(hwnd);
}

static void fitWindow(const RECT* suggested) {
    RECT r = { 0, 0, cw, ch };
    adjustRect(&r);
    const int w = r.right - r.left;
    int h = r.bottom - r.top;
    RECT wr;
    GetWindowRect(hwnd, &wr);
    const int x = suggested ? suggested->left : wr.left, y = suggested ? suggested->top : wr.top;
    SetWindowPos(hwnd, NULL, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
    RECT c;
    GetClientRect(hwnd, &c);
    if (c.bottom != ch) {
        h += ch - c.bottom;
        SetWindowPos(hwnd, NULL, 0, 0, w, h, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOMOVE);
        GetClientRect(hwnd, &c);
    }
    if (c.right > cw || c.bottom > ch) {
        cw = imax(cw, (int)c.right);
        ch = imax(ch, (int)c.bottom);
        placeLayout();
    }
    MONITORINFO mi = {};
    mi.cbSize = sizeof mi;
    GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &mi);
    GetWindowRect(hwnd, &wr);
    int nx = wr.left, ny = wr.top;
    if (wr.right > mi.rcWork.right) nx -= wr.right - mi.rcWork.right;
    if (wr.bottom > mi.rcWork.bottom) ny -= wr.bottom - mi.rcWork.bottom;
    nx = imax(nx, (int)mi.rcWork.left);
    ny = imax(ny, (int)mi.rcWork.top);
    if (nx != wr.left || ny != wr.top) SetWindowPos(hwnd, NULL, nx, ny, 0, 0, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOSIZE);
}

static void applyLayout(const RECT* where) {
    buildMetrics(where);
    if (!fullscreen) { fitWindow(where); return; }
    MONITORINFO mi = {};
    mi.cbSize = sizeof mi;
    GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &mi);
    SetWindowPos(hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, cw, ch, SWP_NOACTIVATE);
}

static int cellAt(int x, int y) {
    if (!cs || x < gx || y < gy) return -1;
    const int cx = (x - gx) / cs, cy = (y - gy) / cs;
    if (cx >= W || cy >= H) return -1;
    return cy * W + cx;
}
static int hdrHit(int x, int y) {
    const POINT p = { x, y };
    if (PtInRect(&rcMenu, p)) return 0;
    if (PtInRect(&rcButton, p)) return 1;
    if (PtInRect(&rcFull, p)) return 2;
    return -1;
}
static int barHit(int x, int y) {
    const POINT p = { x, y };
    for (int k = 0; k < 4; ++k) if (PtInRect(&rcBarBtn[k], p)) return k;
    return -1;
}
