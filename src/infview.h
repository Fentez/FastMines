#pragma once

static void toast(const wchar_t* t, int icon);
static void handleEvents();
static void scheduleSave();
static void updateMenus();
static void playDeathSound();

enum { IVW = 34, IVH = 22, IAH = 16384, IT_HID = 0, IT_HOV, IT_FLAG, IT_FLAGH, IT_BOOM, IT_PARRY, IT_OPEN0, NIT = IT_OPEN0 + 9 };
static double ivCX = 0.5, ivCY = 0.5, ivAncW[2];
static float ivZoom = 28, ivZoomT = 28;
static int ivAncP[2];
static bool ivAnchored;
static bool ivHover;
static int32_t ivHoverX, ivHoverY;
static int64_t ivLastStep;
static bool ivPanning, ivPanMoved;
static int ivPanX, ivPanY;
static double ivPanCX, ivPanCY;
static int32_t ivPendSX, ivPendSY;
static int64_t ivPendAt = -1, ivBuyAt = -1;
struct IFlash { int32_t sx, sy; int64_t t0; int kind; };
static IFlash ivFl[24];
static int ivFlN;
static int32_t iahX[IAH], iahY[IAH];
static int64_t iahT[IAH];
static uint8_t iahU[IAH];
static int iahN;
static int64_t ivAnUntil;
static HDC ivTileDC;
static HBITMAP ivTileBmp;
static HGDIOBJ ivTileOld;
static uint32_t* ivTilePx;
static int ivTileZ, ivTileGap = 1;
static uint32_t ivTileTheme;

static RECT ivRect() { return { gx, gy, gx + W * cs - gap, gy + H * cs - gap }; }
static int ivZ() { return imax(3, (int)(ivZoom + 0.5f)); }
static float ivZMax() { return (float)imax(40, S(64)); }

static void iaClear() { __builtin_memset(iahU, 0, sizeof iahU); iahN = 0; }
static void iaPut(int32_t x, int32_t y, int64_t t) {
    if (iahN * 2 > IAH) return;
    for (uint32_t h = iHash(x, y) & (IAH - 1);; h = (h + 1) & (IAH - 1)) {
        if (!iahU[h]) { iahU[h] = 1; iahX[h] = x; iahY[h] = y; iahT[h] = t; ++iahN; return; }
        if (iahX[h] == x && iahY[h] == y) { iahT[h] = t; return; }
    }
}
static bool iaGet(int32_t x, int32_t y, int64_t* t) {
    if (!iahN) return false;
    for (uint32_t h = iHash(x, y) & (IAH - 1); iahU[h]; h = (h + 1) & (IAH - 1))
        if (iahX[h] == x && iahY[h] == y) { *t = iahT[h]; return true; }
    return false;
}

static void ivFrame(int* z, int32_t* cx0, int32_t* cy0, int* px0, int* py0) {
    const RECT vr = ivRect();
    const int zz = ivZ(), vw = vr.right - vr.left, vh = vr.bottom - vr.top;
    const double wx0 = ivCX - vw * 0.5 / zz, wy0 = ivCY - vh * 0.5 / zz;
    int32_t ix = (int32_t)wx0, iy = (int32_t)wy0;
    if ((double)ix > wx0) --ix;
    if ((double)iy > wy0) --iy;
    *z = zz;
    *cx0 = ix;
    *cy0 = iy;
    const double ox = (ix - wx0) * zz, oy = (iy - wy0) * zz;
    *px0 = vr.left + (int)(ox < 0 ? ox - 0.5 : ox + 0.5);
    *py0 = vr.top + (int)(oy < 0 ? oy - 0.5 : oy + 0.5);
}
static bool ivCellAt(int px, int py, int32_t* x, int32_t* y) {
    const RECT vr = ivRect();
    const POINT p = { px, py };
    if (!PtInRect(&vr, p)) return false;
    int z, px0, py0;
    int32_t cx0, cy0;
    ivFrame(&z, &cx0, &cy0, &px0, &py0);
    *x = cx0 + (px - px0) / z;
    *y = cy0 + (py - py0) / z;
    return true;
}
static void ivCellScreen(int32_t x, int32_t y, float* cx, float* cy, float* sz) {
    int z, px0, py0;
    int32_t cx0, cy0;
    ivFrame(&z, &cx0, &cy0, &px0, &py0);
    const int g = z >= 10 ? ivTileGap : 0;
    *cx = px0 + (float)((double)(x - cx0) * z) + (z - g) * 0.5f;
    *cy = py0 + (float)((double)(y - cy0) * z) + (z - g) * 0.5f;
    *sz = (float)z;
}

static void ivBuildTiles(int z) {
    const uint32_t sig = (uint32_t)C_BG ^ ((uint32_t)C_HIDDEN << 3) ^ ((uint32_t)C_OPEN << 7) ^ ((uint32_t)C_ACCENT << 11) ^ (uint32_t)C_NUM[1];
    if (ivTileDC && ivTileZ == z && ivTileTheme == sig) return;
    if (ivTileDC) { SelectObject(ivTileDC, ivTileOld); DeleteObject(ivTileBmp); DeleteDC(ivTileDC); }
    ivTileDC = CreateCompatibleDC(NULL);
    ivTileBmp = makeDib(ivTileDC, NIT * z, z, &ivTilePx);
    ivTileOld = SelectObject(ivTileDC, ivTileBmp);
    ivTileZ = z;
    ivTileTheme = sig;
    ivTileGap = imax(1, z / 22);
    const Canvas keep = cv;
    cv = { ivTilePx, NIT * z, z };
    SetBkMode(ivTileDC, TRANSPARENT);
    SetTextAlign(ivTileDC, TA_CENTER | TA_BASELINE);
    const RECT all = { 0, 0, NIT * z, z };
    fill(ivTileDC, all, C_BG);
    const int s = z - ivTileGap, npx = imax(7, z * 17 / 24);
    HFONT f = mkFont(npx, FW_BOLD, L"Segoe UI");
    for (int t = 0; t < NIT; ++t) {
        const RECT r = { t * z, 0, t * z + s, s };
        const float x = (float)r.left, cx = r.left + s * 0.5f, cy = s * 0.5f;
        switch (t) {
        case IT_HID: keyTile(r, C_HIDDEN); break;
        case IT_HOV: keyTile(r, C_HOVER); break;
        case IT_FLAG: case IT_FLAGH:
            keyTile(r, t == IT_FLAG ? C_HIDDEN : C_HOVER);
            icFlag(x - s * 0.06f, -s * 0.07f, s * 1.1f, C_FLAG, C_POLE);
            break;
        case IT_BOOM: flatTile(r, C_BOOM); icMine(cx, cy, (float)s, C_MINE, true); break;
        case IT_PARRY:
            flatTile(r, blend(C_OPEN, C_ACCENT, 60));
            circleF(cx, cy, s * 0.30f, blend(C_OPEN, RGB(0, 0, 0), 120));
            ringF(cx, cy, s * 0.30f, fmaxv(1.2f, s * 0.06f), C_ACCENT, 200);
            break;
        default: {
            flatTile(r, C_OPEN);
            const int n = t - IT_OPEN0;
            if (n) { const wchar_t d = (wchar_t)(L'0' + n); text(ivTileDC, f, npx, r, &d, 1, C_NUM[n]); }
        }
        }
    }
    SelectObject(ivTileDC, GetStockObject(SYSTEM_FONT));
    DeleteObject(f);
    GdiFlush();
    cv = keep;
}

static void ivFillRect(const RECT& vr, int x0, int y0, int w, int h, uint32_t c) {
    const int ax = imax(x0, (int)vr.left), ay = imax(y0, (int)vr.top), bx = imin(x0 + w, (int)vr.right), by = imin(y0 + h, (int)vr.bottom);
    for (int y = ay; y < by; ++y) {
        uint32_t* d = bufPx + (size_t)y * bufW;
        for (int x = ax; x < bx; ++x) d[x] = c;
    }
}
static void ivShade(const RECT& vr, int x0, int y0, int w, int h, uint32_t c, uint32_t a) {
    const int ax = imax(x0, (int)vr.left), ay = imax(y0, (int)vr.top), bx = imin(x0 + w, (int)vr.right), by = imin(y0 + h, (int)vr.bottom);
    for (int y = ay; y < by; ++y) {
        uint32_t* d = bufPx + (size_t)y * bufW;
        for (int x = ax; x < bx; ++x) d[x] = mix32(d[x], c, a);
    }
}
static void ivBlit(const RECT& vr, int t, int x0, int y0, int z) {
    const int ax = imax(x0, (int)vr.left), ay = imax(y0, (int)vr.top), bx = imin(x0 + z, (int)vr.right), by = imin(y0 + z, (int)vr.bottom);
    if (ax >= bx || ay >= by) return;
    const size_t stride = (size_t)NIT * z;
    const uint32_t* s = ivTilePx + (size_t)t * z + (size_t)(ay - y0) * stride + (ax - x0);
    uint32_t* d = bufPx + (size_t)ay * bufW + ax;
    const size_t n = (size_t)(bx - ax) * 4;
    for (int y = ay; y < by; ++y, s += stride, d += bufW) __builtin_memcpy(d, s, n);
}
static void ivCover(const RECT& vr, int t, int x0, int y0, int z, float e) {
    const int sz = z - ivTileGap;
    if (sz > 512 || sz <= 0) return;
    const uint32_t a = (uint32_t)((1 - e) * 256), bg = px32(C_BG);
    if (!a) return;
    const float c = sz * 0.5f, inv = 1.f / (1 - 0.6f * e);
    static int16_t map[512];
    for (int k = 0; k < sz; ++k) {
        const float v = (k + 0.5f - c) * inv + c;
        map[k] = (int16_t)(v >= 0 && v < sz ? (int)v : -1);
    }
    const size_t stride = (size_t)NIT * z;
    for (int r = 0; r < sz; ++r) {
        const int y = y0 + r;
        if (map[r] < 0 || y < vr.top || y >= vr.bottom) continue;
        uint32_t* d = bufPx + (size_t)y * bufW;
        const uint32_t* sr = ivTilePx + (size_t)t * z + (size_t)map[r] * stride;
        for (int k = 0; k < sz; ++k) {
            const int x = x0 + k;
            if (map[k] < 0 || x < vr.left || x >= vr.right) continue;
            const uint32_t q = sr[map[k]];
            if (q != bg) d[x] = mix32(d[x], q, a);
        }
    }
}

static void ivDraw() {
    if (!bufPx) return;
    GdiFlush();
    const RECT vr = ivRect();
    int z, px0, py0;
    int32_t cx0, cy0;
    ivFrame(&z, &cx0, &cy0, &px0, &py0);
    const bool tiles = z >= 10;
    if (tiles) ivBuildTiles(z);
    const int g = tiles ? ivTileGap : z >= 6 ? 1 : 0;
    const uint32_t cBg = px32(C_BG), cHid = px32(C_HIDDEN), cHov = px32(C_HOVER), cOpen = px32(C_OPEN), cBoom = px32(C_BOOM);
    const uint32_t cFlag = px32(blend(C_HIDDEN, C_FLAG, 170)), cAcc = px32(C_ACCENT);
    uint32_t cNum[9], cNumT[9];
    for (int k = 0; k < 9; ++k) { cNum[k] = px32(C_NUM[k]); cNumT[k] = px32(blend(C_OPEN, C_NUM[k], k ? 110 : 0)); }
    if (!tiles) ivFillRect(vr, vr.left, vr.top, vr.right - vr.left, vr.bottom - vr.top, cBg);
    const int ncx = (vr.right - px0) / z + 1, ncy = (vr.bottom - py0) / z + 1;
    const int32_t sx0 = cx0 >> 3, sy0 = cy0 >> 3, sx1 = (cx0 + ncx - 1) >> 3, sy1 = (cy0 + ncy - 1) >> 3;
    const int64_t now = animNow();
    const bool anims = now < ivAnUntil;
    if (!anims && iahN) iaClear();
    const int dur = smoothDur();
    uint8_t nums[64];
    for (int32_t sy = sy0; sy <= sy1; ++sy)
        for (int32_t sx = sx0; sx <= sx1; ++sx) {
            const ISector* s = iFind(sx, sy);
            const bool locked = s && s->state == IS_LOCKED;
            uint64_t own = 0;
            const uint64_t open = s ? s->open : 0, flag = s ? s->flag : 0;
            if (open) iSectorNums(sx, sy, nums, &own);
            const int32_t bx = sx * 8, by = sy * 8;
            for (int ly = 0; ly < 8; ++ly) {
                const int32_t y = by + ly;
                if (y < cy0 || y >= cy0 + ncy) continue;
                const int py = py0 + (int)(y - cy0) * z;
                for (int lx = 0; lx < 8; ++lx) {
                    const int32_t x = bx + lx;
                    if (x < cx0 || x >= cx0 + ncx) continue;
                    const int px = px0 + (int)(x - cx0) * z, b = ly * 8 + lx;
                    const bool hv = ivHover && x == ivHoverX && y == ivHoverY && !locked;
                    int t;
                    if ((open >> b) & 1) t = ((own >> b) & 1) ? IT_BOOM : IT_OPEN0 + nums[b];
                    else if ((flag >> b) & 1) t = hv ? IT_FLAGH : IT_FLAG;
                    else if (state == PARRY && x == iFxX && y == iFxY) t = IT_PARRY;
                    else t = hv ? IT_HOV : IT_HID;
                    int64_t t0 = 0;
                    float e = 1;
                    if (anims && t >= IT_OPEN0 && iaGet(x, y, &t0)) {
                        const int64_t el = now - t0;
                        e = el <= 0 ? 0.f : el >= dur ? 1.f : (float)el / dur;
                        e = e * e * (3 - 2 * e);
                    }
                    if (tiles) {
                        if (e <= 0) ivBlit(vr, IT_HID, px, py, z);
                        else {
                            ivBlit(vr, t, px, py, z);
                            if (e < 1) ivCover(vr, IT_HID, px, py, z, e);
                        }
                        continue;
                    }
                    uint32_t c;
                    if (t == IT_HID) c = cHid;
                    else if (t == IT_HOV) c = cHov;
                    else if (t == IT_FLAG || t == IT_FLAGH) c = cFlag;
                    else if (t == IT_BOOM) c = cBoom;
                    else if (t == IT_PARRY) c = cAcc;
                    else c = z >= 5 ? cOpen : cNumT[t - IT_OPEN0];
                    if (e < 1) c = mix32(cHid, c, (uint32_t)(e * 256));
                    ivFillRect(vr, px, py, z - g, z - g, c);
                    if (z >= 5 && t > IT_OPEN0 && e > 0.5f) {
                        const int d = imax(2, z * 2 / 5), o = (z - g - d) / 2;
                        ivFillRect(vr, px + o, py + o, d, d, cNum[t - IT_OPEN0]);
                    }
                }
            }
            const int spx = px0 + (int)(bx - cx0) * z, spy = py0 + (int)(by - cy0) * z, ss = 8 * z;
            if (s && s->state == IS_SOLVED) ivShade(vr, spx, spy, ss - g, ss - g, cAcc, 16);
            if (locked) {
                ivShade(vr, spx, spy, ss - g, ss - g, 0xFF000000u, 120);
                const bool hvS = ivHover && (ivHoverX >> 3) == sx && (ivHoverY >> 3) == sy;
                const bool pend = ivPendAt >= 0 && ivPendSX == sx && ivPendSY == sy && now - ivPendAt < 3000;
                if ((hvS || pend) && ss >= 16) {
                    const RECT o = { spx, spy, spx + ss - g, spy + ss - g };
                    clipX1 = vr.right;
                    rrectLine(o, (float)imax(2, z / 3), fmaxv(1.5f, z * 0.12f), pend ? C_RECORD : C_ACCENT);
                    clipX1 = 1 << 30;
                }
                if (ss >= 28) {
                    const float big = ss >= 90 ? 1.f : 0.f, ls = fminv(ss * 0.42f, (float)SF(54));
                    const float lcx = spx + ss * 0.5f, lcy = spy + ss * 0.5f - big * ls * 0.2f;
                    if (lcx > vr.left && lcx < vr.right && lcy > vr.top && lcy < vr.bottom) {
                        clipX1 = vr.right;
                        circleF(lcx, lcy, ls * 0.5f, blend(C_BG, RGB(0, 0, 0), 60), 200);
                        icLock(lcx, lcy - ls * 0.06f, ls * 0.8f, pend ? C_RECORD : C_TEXT);
                        if (big > 0) {
                            wchar_t b[24];
                            wsprintfW(b, pend ? T(L"Ще клік: %d", L"Click again: %d") : L"%d", (int)IUNLOCK);
                            const int tw = textW(memDC, fSmallB, b), cr = smallPx / 2;
                            const int tx = (int)lcx - (tw + 2 * cr + SF(4)) / 2, ty = (int)(lcy + ls * 0.62f + smallPx * 0.4f);
                            icCoin(tx + cr + 0.f, ty - smallPx * 0.35f, cr * 1.f);
                            textAt(memDC, fSmallB, tx + 2 * cr + SF(4), ty, b, pend ? C_RECORD : C_TEXT, TA_LEFT | TA_BASELINE);
                        }
                        clipX1 = 1 << 30;
                    }
                }
            }
        }
    if (z >= 6) {
        const uint32_t cl = px32(blend(C_BG, C_ACCENT, darkTheme() ? 90 : 120));
        const int lw = z >= 16 ? 2 : 1;
        for (int32_t sx = sx0; sx <= sx1 + 1; ++sx) {
            const int x = px0 + (int)(sx * 8 - cx0) * z - lw;
            if (x + lw > vr.left && x < vr.right) ivFillRect(vr, x, vr.top, lw, vr.bottom - vr.top, cl);
        }
        for (int32_t sy = sy0; sy <= sy1 + 1; ++sy) {
            const int y = py0 + (int)(sy * 8 - cy0) * z - lw;
            if (y + lw > vr.top && y < vr.bottom) ivFillRect(vr, vr.left, y, vr.right - vr.left, lw, cl);
        }
    }
    int keep = 0;
    for (int k = 0; k < ivFlN; ++k) {
        const IFlash f = ivFl[k];
        const int64_t el = now - f.t0;
        const int len = f.kind == 0 ? 1300 : 600;
        if (el >= len || el < 0) continue;
        ivFl[keep++] = f;
        const int spx = px0 + (int)(f.sx * 8 - cx0) * z, spy = py0 + (int)(f.sy * 8 - cy0) * z, ss = 8 * z;
        const float k1 = fminv(1.f, (float)el / (f.kind == 0 ? 500.f : 600.f));
        const COLORREF fc = f.kind == 1 ? C_BOOM : C_ACCENT;
        if (k1 < 1) ivShade(vr, spx, spy, ss - g, ss - g, px32(fc), (uint32_t)(150 * (1 - k1)));
        if (f.kind == 0) {
            const float u = (float)el / len, lcx = spx + ss * 0.5f, lcy = spy + ss * 0.5f - u * fmaxv((float)SF(40), ss * 0.35f);
            if (lcx > vr.left + SF(40) && lcx < vr.right - SF(40) && lcy > vr.top + SF(14) && lcy < vr.bottom) {
                wchar_t b[48];
                wsprintfW(b, L"+%d   +%d XP", (int)ICOINS, (int)IXP);
                const COLORREF tc = blend(C_ACCENT, C_BG, (int)(220 * u * u));
                const int tw = textW(memDC, fSmallB, b), cr = smallPx / 2;
                const int tx = (int)lcx - tw / 2 + cr, ty = (int)lcy;
                textAt(memDC, fSmallB, tx + 1, ty + 1, b, RGB(0, 0, 0), TA_LEFT | TA_BASELINE);
                textAt(memDC, fSmallB, tx, ty, b, tc, TA_LEFT | TA_BASELINE);
                if (u < 0.75f) icCoin(tx - cr - SF(3) + 0.f, ty - smallPx * 0.35f, cr * 1.f);
            }
        }
    }
    ivFlN = keep;
    if (!iStarted) {
        float cx, cy, sz;
        ivCellScreen(0, 0, &cx, &cy, &sz);
        if (cx > vr.left && cx < vr.right && cy > vr.top && cy < vr.bottom) {
            clipX1 = vr.right;
            ringF(cx, cy, fmaxv(sz * 0.7f, (float)SF(10)), fmaxv(1.5f, sz * 0.08f), C_ACCENT, 150);
            clipX1 = 1 << 30;
        }
    }
    SetTextAlign(memDC, TA_CENTER | TA_BASELINE);
}

static bool ivKeysHeld() {
    if (GetForegroundWindow() != hwnd || GetKeyState(VK_CONTROL) < 0 || GetKeyState(VK_MENU) < 0) return false;
    static const int K[10] = { 'W', 'A', 'S', 'D', VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, 'Q', 'E' };
    for (int k : K) if (GetKeyState(k) < 0) return true;
    return false;
}
static bool ivBusy() {
    const int64_t now = animNow();
    return ivKeysHeld() || fabsv(ivZoom - ivZoomT) > 0.02f || ivFlN > 0 || now < ivAnUntil || (ivPendAt >= 0 && now - ivPendAt < 3100);
}

static void ivAnchor(int px, int py) {
    const RECT vr = ivRect();
    const int z = ivZ();
    const float vcx = (vr.left + vr.right) * 0.5f, vcy = (vr.top + vr.bottom) * 0.5f;
    ivAncP[0] = px;
    ivAncP[1] = py;
    ivAncW[0] = ivCX + (px - vcx) / z;
    ivAncW[1] = ivCY + (py - vcy) / z;
    ivAnchored = true;
}
static void ivZoomBy(float f, int px, int py) {
    ivZoomT = fclampv(ivZoomT * f, 3.f, ivZMax());
    ivAnchor(px, py);
}

static void ivRehover() {
    POINT c;
    GetCursorPos(&c);
    ScreenToClient(hwnd, &c);
    int32_t x, y;
    ivHover = ivCellAt(c.x, c.y, &x, &y);
    if (ivHover) { ivHoverX = x; ivHoverY = y; }
}

static void ivStep() {
    const int64_t now = animNow();
    float dt = ivLastStep ? (float)(now - ivLastStep) / 1000.f : 0.016f;
    if (dt > 0.1f || dt <= 0) dt = 0.016f;
    ivLastStep = now;
    bool moved = false;
    if (ivKeysHeld()) {
        const float dx = (float)((GetKeyState('D') < 0 || GetKeyState(VK_RIGHT) < 0) - (GetKeyState('A') < 0 || GetKeyState(VK_LEFT) < 0));
        const float dy = (float)((GetKeyState('S') < 0 || GetKeyState(VK_DOWN) < 0) - (GetKeyState('W') < 0 || GetKeyState(VK_UP) < 0));
        if (dx != 0 || dy != 0) {
            const float sp = (float)S(760) * dt / ivZ(), l = flen(dx, dy);
            ivCX += dx / l * sp;
            ivCY += dy / l * sp;
            ivAnchored = false;
            moved = true;
        }
        const int zq = (GetKeyState('E') < 0) - (GetKeyState('Q') < 0);
        if (zq) {
            const RECT vr = ivRect();
            ivZoomBy(fexpv(zq * 2.4f * dt), (vr.left + vr.right) / 2, (vr.top + vr.bottom) / 2);
        }
    }
    if (fabsv(ivZoom - ivZoomT) > 0.02f) {
        const int z0 = ivZ();
        ivZoom += (ivZoomT - ivZoom) * fminv(1.f, dt * 16);
        if (fabsv(ivZoom - ivZoomT) < 0.05f) ivZoom = ivZoomT;
        if (ivAnchored) {
            const RECT vr = ivRect();
            const int z = ivZ();
            const float vcx = (vr.left + vr.right) * 0.5f, vcy = (vr.top + vr.bottom) * 0.5f;
            ivCX = ivAncW[0] - (ivAncP[0] - vcx) / z;
            ivCY = ivAncW[1] - (ivAncP[1] - vcy) / z;
        }
        moved = moved || ivZ() != z0;
    }
    if (moved) ivRehover();
    ivDirty = true;
}

static void ivFeedAnims(int32_t ox, int32_t oy) {
    if (!iLogN) return;
    if (smoothPct <= 0) { iLogN = 0; return; }
    const int64_t now = animNow();
    const int dur = smoothDur();
    for (int k = 0; k < iLogN; ++k) {
        const float dx = (float)(iLog[k].x - ox), dy = (float)(iLog[k].y - oy);
        const int delay = imin((int)(flen(dx, dy) * smoothPct * 0.12f), smoothPct * 4);
        iaPut(iLog[k].x, iLog[k].y, now + delay);
        if (now + delay + dur > ivAnUntil) ivAnUntil = now + delay + dur;
    }
    iLogN = 0;
}

static void ivWorldPath(wchar_t* b) { wcpy(b, saveDir); wcat(b, profName); wcat(b, L".world"); }
static void ivSave() {
    if (mode != ENDLESS) return;
    iCamX = (float)ivCX;
    iCamY = (float)ivCY;
    iZoom = ivZoomT;
    const int cap = iSaveSize();
    uint8_t* buf = (uint8_t*)HeapAlloc(GetProcessHeap(), 0, (size_t)cap);
    if (!buf) return;
    const int n = iSave(buf, cap);
    if (n > 0) {
        wchar_t p[MAX_PATH + 40], tmp[MAX_PATH + 48];
        ivWorldPath(p);
        wcpy(tmp, p);
        wcat(tmp, L".tmp");
        HANDLE f = CreateFileW(tmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (f != INVALID_HANDLE_VALUE) {
            DWORD w = 0;
            const bool ok = WriteFile(f, buf, (DWORD)n, &w, NULL) && w == (DWORD)n;
            CloseHandle(f);
            if (ok) MoveFileExW(tmp, p, MOVEFILE_REPLACE_EXISTING);
            else DeleteFileW(tmp);
        }
    }
    HeapFree(GetProcessHeap(), 0, buf);
    kvSetInt(profKv, L"inf.par", infParries);
    saveProfPending = true;
}
static uint64_t ivSeed() {
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return rnd() ^ (uint64_t)t.QuadPart * 0x9E3779B97F4A7C15ull;
}
static void ivResetView() {
    ivCX = ivCY = 0.5;
    ivZoom = ivZoomT = (float)S(28);
    ivAnchored = false;
}
static void ivLoad() {
    wchar_t p[MAX_PATH + 40];
    ivWorldPath(p);
    int n = 0;
    uint8_t* b = readWhole(p, &n, 256 << 20);
    const bool ok = b && iLoad(b, n);
    if (b) HeapFree(GetProcessHeap(), 0, b);
    if (ok) {
        ivCX = iCamX;
        ivCY = iCamY;
        ivZoom = ivZoomT = fclampv(iZoom, 3.f, ivZMax());
        ivAnchored = false;
    } else {
        iNewWorld(ivSeed());
        ivResetView();
    }
    infParries = iclamp((int)kvInt(profKv, L"inf.par", 1), 0, 9);
}

static void ivEnter() {
    setBoard(IVW, IVH, 0);
    resetBoard();
    state = PLAYING;
    iaClear();
    ivAnUntil = 0;
    ivFlN = 0;
    ivPendAt = ivBuyAt = -1;
    ivHover = false;
    ivLoad();
    hover = -1;
    applyLayout(NULL);
    ivDirty = true;
    needFull = true;
}
static void ivLeave() {
    if (mode != ENDLESS) return;
    ivSave();
    iClear();
    iaClear();
    ivFlN = 0;
    state = READY;
}
static void ivHome() {
    ivCX = iStarted ? iSafeX + 0.5 : 0.5;
    ivCY = iStarted ? iSafeY + 0.5 : 0.5;
    ivZoomT = (float)S(28);
    const RECT vr = ivRect();
    ivAnchor((vr.left + vr.right) / 2, (vr.top + vr.bottom) / 2);
    ivDirty = true;
}

static void ivReward(int c, int xp) {
    const int before = playerLevel();
    kvAdd(profKv, L"coins", c);
    kvAdd(profKv, L"earned", c);
    kvAdd(profKv, L"xp", xp);
    const int after = playerLevel();
    if (after > before) {
        int bonus = 0;
        for (int l = before + 1; l <= after; ++l) bonus += 25 + 10 * l;
        kvAdd(profKv, L"coins", bonus);
        kvAdd(profKv, L"earned", bonus);
        sound(SFX_LEVELUP);
        wchar_t t[96];
        wsprintfW(t, T(L"Новий рівень %d!\nБонус +%d монет", L"Level %d!\nBonus +%d coins"), after, bonus);
        toast(t, 4);
        updateMenus();
    }
    saveProfPending = true;
}
static void ivFlash(int32_t sx, int32_t sy, int kind) {
    if (ivFlN >= 24) { for (int k = 1; k < ivFlN; ++k) ivFl[k - 1] = ivFl[k]; --ivFlN; }
    ivFl[ivFlN++] = { sx, sy, animNow(), kind };
}

static void ivEvents() {
    bool solved = false, locked = false, unlocked = false, save = false;
    for (int k = 0; k < iEvN; ++k) {
        const IEvent& e = iEv[k];
        switch (e.kind) {
        case IE_SOLVED:
            ivReward(ICOINS, IXP);
            kvAdd(profKv, L"inf.s", 1);
            ivFlash(e.sx, e.sy, 0);
            solved = save = true;
            break;
        case IE_LOCKED:
            kvAdd(profKv, L"inf.l", 1);
            ivFlash(e.sx, e.sy, 1);
            locked = save = true;
            break;
        case IE_UNLOCKED:
            kvAdd(profKv, L"inf.u", 1);
            ivFlash(e.sx, e.sy, 2);
            unlocked = save = true;
            break;
        case IE_PARRY:
            ivReward(0, IPARRY_XP);
            kvAdd(profKv, L"inf.p", 1);
            save = true;
            break;
        }
    }
    iEvN = 0;
    if (locked) {
        playDeathSound();
        gifStart(GIF_DEATH);
        toast(T(L"Сектор заблоковано!\nРозв'яжи сусідній або клікни по ньому: 25 монет", L"Sector locked!\nSolve a neighbor or click it: 25 coins"), 0);
    } else if (solved || unlocked) sound(SFX_COIN);
    if (save) {
        ivSave();
        scheduleSave();
    }
}
