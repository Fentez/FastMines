#pragma once

static int64_t blastAt = -1, whiffAt = -1;
static int blastCell = -1;
static float hitX, hitY, hitR;
static bool fistOn = true;
enum { BLAST_MS = 560, FIST_OUT = 40, FIST_HOLD = 120, FIST_BACK = 360 };

struct FxGeo { float px, py, rEnd, r0, c0x, c0y, cz; };
static void ivCellScreen(int32_t x, int32_t y, float* cx, float* cy, float* sz);

static FxGeo fxGeo(int cell) {
    FxGeo g;
    const int gridH = H * cs - gap;
    g.px = gameW * 0.5f;
    g.py = fclampv(gy + gridH * 0.5f, ch * 0.32f, ch * 0.68f);
    g.rEnd = fminv((float)gameW, (float)ch) * 0.19f;
    if (mode == ENDLESS) ivCellScreen(iFxX, iFxY, &g.c0x, &g.c0y, &g.cz);
    else {
        g.cz = (float)cs;
        g.c0x = gx + (cell % W) * cs + (cs - gap) * 0.5f;
        g.c0y = gy + (cell / W) * cs + (cs - gap) * 0.5f;
    }
    g.r0 = fmaxv(2.f, g.cz * 0.26f);
    return g;
}

static void parryPose(int64_t t, float* x, float* y, float* r, float* q) {
    static const float ARC[3] = { 0.4f, 0.16f, -0.24f };
    const FxGeo g = fxGeo(parryCell);
    const float u = fclampv((float)t / (float)imax(1, parryDur), 0, 1.08f);
    *r = g.r0 * fexpv(flogv(g.rEnd / g.r0) * u * (0.6f + 0.4f * u));
    *q = fminv(u, 1.f);
    float w = fclampv(u / 0.78f, 0, 1);
    w = w * w * (3 - 2 * w);
    *x = g.c0x + (g.px - g.c0x) * w;
    *y = g.c0y + (g.py - g.c0y) * w - fsin(PI_F * w) * g.rEnd * ARC[parryStyle % 3];
}

static int64_t parryMeet() { return parryDur - (parryWin - PARRY_GRACE) / 2; }

static void drawFist(float ox, float oy, float tx, float ty, float F, float ext, COLORREF glow) {
    float dx = tx - ox, dy = ty - oy;
    const float L = flen(dx, dy);
    if (L < 1 || ext <= 0.001f) return;
    dx /= L; dy /= L;
    float nx = -dy, ny = dx;
    if (ny < 0) { nx = -nx; ny = -ny; }
    float ang = fatan2(dy, dx);
    if (fcos(ang) < 0) ang += PI_F;
    const float fx = ox + (tx - ox) * ext, fy = oy + (ty - oy) * ext;
    const float wx = fx - dx * F * 0.66f, wy = fy - dy * F * 0.66f;
    const float farL = L + F * 4;
    const float amx = wx - dx * farL * 0.5f, amy = wy - dy * farL * 0.5f;
    const COLORREF ol = RGB(8, 9, 12);
    obbF(amx, amy, farL * 0.5f + F * 0.04f, F * 0.4f, F * 0.14f, ang, ol, ol, 200);
    obbF(amx, amy, farL * 0.5f, F * 0.36f, F * 0.12f, ang, RGB(96, 102, 120), RGB(24, 26, 34));
    for (int k = -1; k <= 1; k += 2) {
        const float sx = nx * F * 0.2f * k, sy = ny * F * 0.2f * k;
        lineF(wx - dx * farL + sx, wy - dy * farL + sy, wx - dx * F * 0.3f + sx, wy - dy * F * 0.3f + sy, fmaxv(1.f, F * 0.025f), RGB(14, 15, 20), 200);
    }
    lineF(wx - dx * farL, wy - dy * farL, wx - dx * F * 0.32f, wy - dy * F * 0.32f, F * 0.13f, glow, 70);
    lineF(wx - dx * farL, wy - dy * farL, wx - dx * F * 0.32f, wy - dy * F * 0.32f, fmaxv(1.5f, F * 0.045f), glow, 235);
    if (ext < 0.999f)
        for (int k = 0; k < 3; ++k) {
            const float o = (k - 1) * F * 0.55f, len = F * (1.2f + 0.5f * k) * (1 - ext);
            const float bx = fx - dx * F * 0.9f + nx * o, by = fy - dy * F * 0.9f + ny * o;
            lineF(bx, by, bx - dx * len, by - dy * len, fmaxv(1.f, F * 0.035f), glow, 150);
        }
    const float cx = wx - dx * F * 0.1f, cy = wy - dy * F * 0.1f;
    obbF(cx, cy, F * 0.25f, F * 0.5f, F * 0.1f, ang, ol, ol, 200);
    obbF(cx, cy, F * 0.22f, F * 0.47f, F * 0.08f, ang, RGB(160, 166, 182), RGB(52, 56, 70));
    lineF(cx - nx * F * 0.4f, cy - ny * F * 0.4f, cx + nx * F * 0.4f, cy + ny * F * 0.4f, fmaxv(1.f, F * 0.05f), glow, 200);
    obbF(fx, fy, F * 0.6f, F * 0.57f, F * 0.24f, ang, ol, ol, 220);
    obbF(fx, fy, F * 0.56f, F * 0.53f, F * 0.21f, ang, RGB(204, 210, 224), RGB(74, 80, 98));
    for (int k = 0; k < 4; ++k) {
        const float o = -0.39f + 0.26f * k;
        const float kx = fx + dx * F * 0.47f + nx * F * o, ky = fy + dy * F * 0.47f + ny * F * o;
        obbF(kx, ky, F * 0.15f, F * 0.12f, F * 0.05f, ang, RGB(232, 236, 244), RGB(104, 110, 128));
        if (k) {
            const float sx = fx + nx * F * (o - 0.13f), sy = fy + ny * F * (o - 0.13f);
            lineF(sx + dx * F * 0.58f, sy + dy * F * 0.58f, sx + dx * F * 0.12f, sy + dy * F * 0.12f, fmaxv(1.f, F * 0.03f), RGB(30, 32, 40), 220);
        }
    }
    const float tx2 = fx + nx * F * 0.5f - dx * F * 0.04f, ty2 = fy + ny * F * 0.5f - dy * F * 0.04f;
    obbF(tx2, ty2, F * 0.36f, F * 0.16f, F * 0.14f, ang, ol, ol, 200);
    obbF(tx2, ty2, F * 0.33f, F * 0.13f, F * 0.12f, ang, RGB(182, 188, 204), RGB(66, 70, 86));
    for (int k = -1; k <= 1; k += 2)
        circleF(fx - dx * F * 0.3f + nx * F * 0.26f * k, fy - dy * F * 0.3f + ny * F * 0.26f * k, fmaxv(1.f, F * 0.045f), RGB(36, 38, 48));
    if (ext > 0.9f) {
        const float gx2 = fx + dx * F * 0.62f, gy2 = fy + dy * F * 0.62f;
        circleF(gx2, gy2, F * 0.5f, glow, 60);
        circleF(gx2, gy2, F * 0.22f, RGB(255, 255, 255), 120);
    }
}

static float fistExt(int64_t th) {
    if (th < 0) return 0;
    if (th < FIST_OUT) { const float k = (float)th / FIST_OUT; return 1 - (1 - k) * (1 - k); }
    if (th < FIST_HOLD) return 1 - 0.05f * (float)(th - FIST_OUT) / (FIST_HOLD - FIST_OUT);
    if (th < FIST_BACK) { const float k = (float)(th - FIST_HOLD) / (FIST_BACK - FIST_HOLD); return 0.95f * (1 - k * k); }
    return 0;
}

static void drawFistAt(int64_t th, COLORREF glow) {
    if (!fistOn) return;
    const float e = fistExt(th);
    if (e <= 0) return;
    const float F = fmaxv(hitR * 0.95f, (float)SF(18));
    const float ox = gameW * 0.88f, oy = ch * 1.18f;
    float dx = hitX - ox, dy = hitY - oy;
    const float L = flen(dx, dy);
    if (L < 1) return;
    dx /= L; dy /= L;
    const float reach = hitR * 1.02f + F * 0.6f;
    drawFist(ox, oy, hitX - dx * reach, hitY - dy * reach, F, e, glow);
}

static bool fxActive() {
    return state == PARRY || (blastAt >= 0 && nowMs() - blastAt < BLAST_MS);
}

static void dimGame(int a) {
    GdiFlush();
    const int w = imin(gameW, bufW);
    for (int y = 0; y < bufH; ++y) {
        uint32_t* row = bufPx + (size_t)y * bufW;
        for (int x = 0; x < w; ++x) row[x] = mix32(row[x], 0xFF000000u, (uint32_t)a);
    }
}

static void flashGame(COLORREF c, int a) {
    GdiFlush();
    const int w = imin(gameW, bufW);
    const uint32_t s = px32(c);
    for (int y = 0; y < bufH; ++y) {
        uint32_t* row = bufPx + (size_t)y * bufW;
        for (int x = 0; x < w; ++x) row[x] = mix32(row[x], s, (uint32_t)a);
    }
}

static void parryText(float cx, float cy, COLORREF c) {
    const wchar_t* t = T(L"ПАРИРУВАННЯ!", L"PARRY!");
    const int sh = imax(2, SF(2));
    textAt(memDC, fBig, (int)cx + sh, (int)cy + sh, t, RGB(0, 0, 0), TA_CENTER | TA_BASELINE);
    textAt(memDC, fBig, (int)cx, (int)cy, t, c, TA_CENTER | TA_BASELINE);
}

static void drawParryFx() {
    const int64_t now = nowMs();
    clipX1 = gameW;
    const COLORREF fc = FX_COLORS[fxKind % NFX];
    if (state == PARRY && parryCell >= 0 && !parryHit) {
        const FxGeo g = fxGeo(parryCell);
        const int64_t t = now - parryAt;
        float x, y, r, q;
        parryPose(t, &x, &y, &r, &q);
        dimGame(50 + (int)(110 * q));
        const int64_t left = parryImpact() - now;
        const bool inWin = left <= parryWin && left >= -PARRY_GRACE;
        const bool whiff = whiffAt >= 0 && now - whiffAt < 260;
        const float ringR = g.rEnd * 1.06f;
        const int ra = (int)fclampv(60 + 220 * (float)t / (float)imax(1, parryDur), 0, 255);
        if (whiff) ringF(g.px, g.py, ringR, fmaxv(2.f, SF(4) * 1.f), C_BOOM, 230);
        else if (inWin) {
            ringF(g.px, g.py, ringR, (float)SF(12), C_ACCENT, 70);
            ringF(g.px, g.py, ringR, fmaxv(2.5f, SF(5) * 1.f), C_ACCENT);
        } else ringF(g.px, g.py, ringR, fmaxv(1.5f, SF(2) * 1.f), RGB(255, 255, 255), ra);
        const float km = fclampv((float)t / (float)imax(1, (int)parryMeet()), 0, 1);
        if (!whiff && left >= -PARRY_GRACE)
            ringF(g.px, g.py, ringR * (1 + 1.5f * (1 - km)), fmaxv(1.5f, SF(3) * 1.f), inWin ? C_ACCENT : fc, (int)(60 + 170 * km));
        const float spin = (float)t * (0.004f + 0.0015f * parryStyle);
        const int64_t period = 70 + (int64_t)(260 * (1 - q));
        bigMine(x, y, r, spin, 0.6f + (float)t * 0.0023f, (t / period) & 1);
        if (gameW > SF(220)) {
            const wchar_t* hint = whiff ? T(L"Зарано!", L"Too early!") : T(L"ПКМ · Пробіл · F", L"RMB · Space · F");
            textAt(memDC, fSmallB, (int)g.px, (int)(g.py + ringR + SF(26)), hint, whiff ? C_BOOM : C_TEXT, TA_CENTER | TA_BASELINE);
        }
    } else if (state == PARRY && parryCell >= 0 && parryHit) {
        const FxGeo g = fxGeo(parryCell);
        const int64_t th = now - parryHitAt;
        if (th < PARRY_STOP) {
            dimGame(150);
            const float k = (float)th / PARRY_STOP;
            flashGame(RGB(255, 255, 255), (int)(140 * (1 - k)));
            ringF(hitX, hitY, hitR * (1.3f + 1.2f * k), fmaxv(2.f, hitR * 0.18f * (1 - k)), fc, (int)(255 * (1 - k)));
            bigMine(hitX, hitY, hitR, 0.4f, 0.9f, true);
            drawFistAt(th, fc);
        } else {
            dimGame(120);
            const float p = fclampv((float)(th - PARRY_STOP) / (PARRY_BACK - PARRY_STOP), 0, 1);
            const float d1 = hitR / g.r0;
            for (int k = 3; k >= 0; --k) {
                const float pk = fmaxv(0.f, p - k * 0.06f), e = pk * pk;
                const float d = 1 + (d1 - 1) * e, r = hitR / d;
                const float w = fclampv((hitR - r) / fmaxv(1.f, hitR - g.r0), 0, 1);
                const float x = hitX + (g.c0x - hitX) * w, y = hitY + (g.c0y - hitY) * w - fsin(PI_F * w) * g.rEnd * 0.35f;
                if (k) circleF(x, y, r * 1.1f, fc, 110 - k * 25);
                else bigMine(x, y, r, (float)th * 0.02f, 1.2f + (float)th * 0.01f, true);
            }
            drawFistAt(th, fc);
        }
        parryText(g.px, fmaxv((float)gy + SF(40), g.py - g.rEnd * 1.75f), fc);
    }
    if (blastAt >= 0 && blastCell >= 0) {
        const int64_t tb = now - blastAt;
        if (tb >= BLAST_MS) blastAt = -1;
        else {
            const FxGeo g = fxGeo(blastCell);
            const float k = (float)tb / BLAST_MS, e = 1 - (1 - k) * (1 - k);
            const float cx = g.c0x, cy = g.c0y;
            if (tb < 170) circleF(cx, cy, g.cz * (0.7f + 0.9f * e), RGB(255, 255, 255), (int)(230 * (1 - tb / 170.f)));
            ringF(cx, cy, g.cz * (0.5f + 1.9f * e), fmaxv(1.5f, g.cz * 0.45f * (1 - k)), fc, (int)(240 * (1 - k)));
            ringF(cx, cy, g.cz * (0.3f + 1.2f * e), fmaxv(1.f, g.cz * 0.2f * (1 - k)), RGB(255, 255, 255), (int)(200 * (1 - k)));
            for (int s = 0; s < 12; ++s) {
                const float a = s * TAU_F / 12 + 0.26f * (s & 1), d0 = g.cz * (0.5f + 2.1f * e), d1 = d0 + g.cz * 0.45f * (1 - k);
                lineF(cx + fcos(a) * d0, cy + fsin(a) * d0, cx + fcos(a) * d1, cy + fsin(a) * d1, fmaxv(1.2f, g.cz * 0.08f), fc, (int)(255 * (1 - k)));
            }
            if (tb < 260) parryText(g.px, fmaxv((float)gy + SF(40), g.py - g.rEnd * 1.75f), fc);
        }
    }
    clipX1 = 1 << 30;
}
