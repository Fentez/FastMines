#pragma once

struct Canvas { uint32_t* px; int w, h; };
static Canvas cv;
static int clipX1 = 1 << 30;

static const float PI_F = 3.14159265f, TAU_F = 6.28318531f;
static inline float fabsv(float x) { return x < 0 ? -x : x; }
static inline float fminv(float a, float b) { return a < b ? a : b; }
static inline float fmaxv(float a, float b) { return a > b ? a : b; }
static inline float fclampv(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float flen(float x, float y) { return __builtin_sqrtf(x * x + y * y); }

static float fatan2(float y, float x) {
    const float ax = fabsv(x), ay = fabsv(y), mx = fmaxv(ax, ay);
    if (mx == 0) return 0;
    const float a = fminv(ax, ay) / mx, s = a * a;
    float r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;
    if (ay > ax) r = PI_F / 2 - r;
    if (x < 0) r = PI_F - r;
    return y < 0 ? -r : r;
}
static float fsin(float x) {
    x -= TAU_F * (float)(int)(x / TAU_F);
    if (x > PI_F) x -= TAU_F;
    else if (x < -PI_F) x += TAU_F;
    if (x > PI_F / 2) x = PI_F - x;
    else if (x < -PI_F / 2) x = -PI_F - x;
    const float x2 = x * x;
    return x * (1 - x2 / 6 * (1 - x2 / 20 * (1 - x2 / 42 * (1 - x2 / 72))));
}
static float fcos(float x) { return fsin(x + PI_F / 2); }
static float fexpv(float x) {
    if (x < -80) return 0;
    if (x > 80) x = 80;
    const int k = (int)(x * 1.44269504f + (x >= 0 ? 0.5f : -0.5f));
    const float r = x - (float)k * 0.69314718f;
    const float p = 1 + r * (1 + r * (0.5f + r * (1.f / 6 + r * (1.f / 24 + r * (1.f / 120 + r / 720)))));
    union { float f; uint32_t u; } v;
    v.u = (uint32_t)(iclamp(k, -126, 127) + 127) << 23;
    return p * v.f;
}
static float flogv(float x) {
    if (x <= 0) return -80;
    union { float f; uint32_t u; } v;
    v.f = x;
    const int e = (int)((v.u >> 23) & 255) - 127;
    v.u = (v.u & 0x7FFFFFu) | 0x3F800000u;
    const float t = (v.f - 1) / (v.f + 1), t2 = t * t;
    return 2 * t * (1 + t2 * (1.f / 3 + t2 * (1.f / 5 + t2 * (1.f / 7 + t2 / 9)))) + (float)e * 0.69314718f;
}

static inline uint32_t px32(COLORREF c) {
    return 0xFF000000u | ((uint32_t)GetRValue(c) << 16) | ((uint32_t)GetGValue(c) << 8) | GetBValue(c);
}
static inline uint32_t mix32(uint32_t d, uint32_t s, uint32_t a) {
    const uint32_t rb = (((s & 0xFF00FFu) * a + (d & 0xFF00FFu) * (256 - a)) >> 8) & 0xFF00FFu;
    const uint32_t ag = ((((s >> 8) & 0xFF00FFu) * a + ((d >> 8) & 0xFF00FFu) * (256 - a)) >> 8) & 0xFF00FFu;
    return rb | (ag << 8);
}
static inline uint32_t lerp32(uint32_t a, uint32_t b, float t) { return mix32(a, b, (uint32_t)(fclampv(t, 0, 1) * 256)); }
static inline int lum(COLORREF c) { return (GetRValue(c) * 3 + GetGValue(c) * 6 + GetBValue(c)) / 10; }

struct Solid {
    uint32_t c;
    uint32_t operator()(float, float) const { return c; }
};

template <class Dist, class Col>
static void raster(float x0, float y0, float x1, float y1, Dist dist, Col col, int alpha = 256) {
    GdiFlush();
    const int ix0 = imax(0, (int)(x0 - 1.5f)), iy0 = imax(0, (int)(y0 - 1.5f));
    const int ix1 = imin(imin(cv.w, clipX1), (int)(x1 + 2.5f)), iy1 = imin(cv.h, (int)(y1 + 2.5f));
    for (int y = iy0; y < iy1; ++y) {
        uint32_t* row = cv.px + (size_t)y * cv.w;
        const float fy = y + 0.5f;
        for (int x = ix0; x < ix1; ++x) {
            const float fx = x + 0.5f, d = dist(fx, fy);
            if (d >= 0.5f) continue;
            const int a = d <= -0.5f ? alpha : (int)((0.5f - d) * alpha);
            if (a > 0) row[x] = mix32(row[x], col(fx, fy), (uint32_t)a);
        }
    }
}

static float sdRRect(float px, float py, float x, float y, float w, float h, float r) {
    const float hw = w * 0.5f, hh = h * 0.5f;
    r = fclampv(r, 0, fminv(hw, hh));
    const float qx = fabsv(px - x - hw) - hw + r, qy = fabsv(py - y - hh) - hh + r;
    return flen(fmaxv(qx, 0), fmaxv(qy, 0)) + fminv(fmaxv(qx, qy), 0) - r;
}
static float sdSeg(float px, float py, float ax, float ay, float bx, float by) {
    const float pax = px - ax, pay = py - ay, bax = bx - ax, bay = by - ay;
    const float dd = bax * bax + bay * bay;
    const float h = dd > 0 ? fclampv((pax * bax + pay * bay) / dd, 0, 1) : 0;
    return flen(pax - bax * h, pay - bay * h);
}

static void rrectF(float x, float y, float w, float h, float r, COLORREF c, int a = 256) {
    if (w <= 0 || h <= 0) return;
    raster(x, y, x + w, y + h, [=](float px, float py) { return sdRRect(px, py, x, y, w, h, r); }, Solid{ px32(c) }, a);
}
static void rrect(const RECT& rc, float r, COLORREF c, int a = 256) {
    rrectF((float)rc.left, (float)rc.top, (float)(rc.right - rc.left), (float)(rc.bottom - rc.top), r, c, a);
}
static void rrectV(const RECT& rc, float r, COLORREF top, COLORREF bot) {
    const float x = (float)rc.left, y = (float)rc.top, w = (float)(rc.right - rc.left), h = (float)(rc.bottom - rc.top);
    if (w <= 0 || h <= 0) return;
    const uint32_t a = px32(top), b = px32(bot);
    raster(x, y, x + w, y + h, [=](float px, float py) { return sdRRect(px, py, x, y, w, h, r); },
           [=](float, float py) { return lerp32(a, b, (py - y) / h); });
}
static void rrectLine(const RECT& rc, float r, float t, COLORREF c, int a = 256) {
    const float x = (float)rc.left, y = (float)rc.top, w = (float)(rc.right - rc.left), h = (float)(rc.bottom - rc.top);
    if (w <= 0 || h <= 0) return;
    raster(x, y, x + w, y + h, [=](float px, float py) { return fabsv(sdRRect(px, py, x, y, w, h, r) + t * 0.5f) - t * 0.5f; },
           Solid{ px32(c) }, a);
}
static void shadowF(const RECT& rc, float r, float blur, int alpha) {
    const float x = (float)rc.left, y = (float)rc.top, w = (float)(rc.right - rc.left), h = (float)(rc.bottom - rc.top);
    GdiFlush();
    const int ix0 = imax(0, (int)(x - blur)), iy0 = imax(0, (int)(y - blur));
    const int ix1 = imin(cv.w, (int)(x + w + blur + 1)), iy1 = imin(cv.h, (int)(y + h + blur + 1));
    for (int py = iy0; py < iy1; ++py) {
        uint32_t* row = cv.px + (size_t)py * cv.w;
        for (int px = ix0; px < ix1; ++px) {
            const float d = sdRRect(px + 0.5f, py + 0.5f, x, y, w, h, r);
            if (d >= blur) continue;
            float t = d <= 0 ? 1 : 1 - d / blur;
            t *= t;
            row[px] = mix32(row[px], 0xFF000000u, (uint32_t)(t * alpha));
        }
    }
}
static void circleF(float cx, float cy, float r, COLORREF c, int a = 256) {
    raster(cx - r, cy - r, cx + r, cy + r, [=](float px, float py) { return flen(px - cx, py - cy) - r; }, Solid{ px32(c) }, a);
}
static void ringF(float cx, float cy, float r, float t, COLORREF c, int a = 256) {
    const float o = r + t;
    raster(cx - o, cy - o, cx + o, cy + o, [=](float px, float py) { return fabsv(flen(px - cx, py - cy) - r) - t * 0.5f; },
           Solid{ px32(c) }, a);
}
static void arcF(float cx, float cy, float r, float t, float a0, float sweep, COLORREF c, int a = 256) {
    if (sweep <= 0) return;
    if (sweep >= TAU_F) { ringF(cx, cy, r, t, c, a); return; }
    const float e0x = cx + r * fcos(a0), e0y = cy + r * fsin(a0), e1x = cx + r * fcos(a0 + sweep), e1y = cy + r * fsin(a0 + sweep);
    const float o = r + t;
    raster(cx - o, cy - o, cx + o, cy + o,
           [=](float px, float py) {
               float ang = fatan2(py - cy, px - cx) - a0;
               while (ang < 0) ang += TAU_F;
               while (ang >= TAU_F) ang -= TAU_F;
               if (ang <= sweep) return fabsv(flen(px - cx, py - cy) - r) - t * 0.5f;
               return fminv(flen(px - e0x, py - e0y), flen(px - e1x, py - e1y)) - t * 0.5f;
           },
           Solid{ px32(c) }, a);
}
static void lineF(float ax, float ay, float bx, float by, float w, COLORREF c, int a = 256) {
    const float r = w * 0.5f;
    raster(fminv(ax, bx) - r, fminv(ay, by) - r, fmaxv(ax, bx) + r, fmaxv(ay, by) + r,
           [=](float px, float py) { return sdSeg(px, py, ax, ay, bx, by) - r; }, Solid{ px32(c) }, a);
}
static void obbF(float cx, float cy, float hw, float hh, float r, float ang, COLORREF top, COLORREF bot, int a = 256) {
    if (hw <= 0 || hh <= 0) return;
    const float c = fcos(ang), s = fsin(ang);
    const float ex = fabsv(hw * c) + fabsv(hh * s), ey = fabsv(hw * s) + fabsv(hh * c);
    const uint32_t t = px32(top), b = px32(bot);
    raster(cx - ex, cy - ey, cx + ex, cy + ey,
           [=](float px, float py) {
               const float dx = px - cx, dy = py - cy;
               return sdRRect(dx * c + dy * s, -dx * s + dy * c, -hw, -hh, 2 * hw, 2 * hh, r);
           },
           [=](float px, float py) {
               const float ly = -(px - cx) * s + (py - cy) * c;
               return lerp32(t, b, (ly + hh) / (2 * hh));
           },
           a);
}
static void polyF(const float* xy, int n, COLORREF c, int a = 256) {
    float nx[8], ny[8], nd[8], mx = 0, my = 0, x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    n = imin(n, 8);
    for (int i = 0; i < n; ++i) {
        mx += xy[2 * i] / n; my += xy[2 * i + 1] / n;
        x0 = fminv(x0, xy[2 * i]); x1 = fmaxv(x1, xy[2 * i]);
        y0 = fminv(y0, xy[2 * i + 1]); y1 = fmaxv(y1, xy[2 * i + 1]);
    }
    for (int i = 0; i < n; ++i) {
        const float ax = xy[2 * i], ay = xy[2 * i + 1], bx = xy[2 * ((i + 1) % n)], by = xy[2 * ((i + 1) % n) + 1];
        float ex = by - ay, ey = ax - bx;
        const float l = flen(ex, ey);
        ex /= l; ey /= l;
        if (ex * (mx - ax) + ey * (my - ay) > 0) { ex = -ex; ey = -ey; }
        nx[i] = ex; ny[i] = ey; nd[i] = ex * ax + ey * ay;
    }
    raster(x0, y0, x1, y1,
           [&](float px, float py) {
               float d = -1e9f;
               for (int i = 0; i < n; ++i) d = fmaxv(d, nx[i] * px + ny[i] * py - nd[i]);
               return d;
           },
           Solid{ px32(c) }, a);
}
static void triF(float ax, float ay, float bx, float by, float cx, float cy, COLORREF c, int a = 256) {
    const float p[6] = { ax, ay, bx, by, cx, cy };
    polyF(p, 3, c, a);
}
static void starF(float cx, float cy, float r, COLORREF c, int a = 256) {
    const float k1x = 0.809016994f, k1y = -0.587785252f, k2x = -k1x, k2y = k1y, rf = 0.46f;
    raster(cx - r, cy - r, cx + r, cy + r,
           [=](float px, float py) {
               float x = fabsv(px - cx), y = cy - py;
               float d = fmaxv(k1x * x + k1y * y, 0);
               x -= 2 * d * k1x; y -= 2 * d * k1y;
               d = fmaxv(k2x * x + k2y * y, 0);
               x -= 2 * d * k2x; y -= 2 * d * k2y;
               x = fabsv(x);
               y -= r;
               const float bax = rf * -k1y * r, bay = rf * k1x * r - r;
               const float h = fclampv((x * bax + y * bay) / (bax * bax + bay * bay), 0, 1);
               const float l = flen(x - bax * h, y - bay * h);
               return y * bax - x * bay > 0 ? l : -l;
           },
           Solid{ px32(c) }, a);
}

static void icMine(float cx, float cy, float s, COLORREF body, bool shade) {
    const float R = s * 0.25f, L = s * 0.39f, D = s * 0.30f, w = fmaxv(1.2f, s * 0.085f);
    lineF(cx - L, cy, cx + L, cy, w, body);
    lineF(cx, cy - L, cx, cy + L, w, body);
    lineF(cx - D, cy - D, cx + D, cy + D, w * 0.9f, body);
    lineF(cx - D, cy + D, cx + D, cy - D, w * 0.9f, body);
    if (!shade) { circleF(cx, cy, R, body); return; }
    const bool light = lum(body) > 140;
    const uint32_t hi = px32(light ? body : blend(body, RGB(255, 255, 255), 110));
    const uint32_t lo = px32(light ? blend(body, RGB(0, 0, 0), 92) : body);
    const float hx = cx - R * 0.4f, hy = cy - R * 0.4f;
    raster(cx - R, cy - R, cx + R, cy + R, [=](float px, float py) { return flen(px - cx, py - cy) - R; },
           [=](float px, float py) { return lerp32(hi, lo, flen(px - hx, py - hy) / (R * 1.7f)); });
    circleF(cx - R * 0.36f, cy - R * 0.36f, R * 0.22f, RGB(255, 255, 255), light ? 150 : 220);
}
static void icFlag(float x, float y, float s, COLORREF cloth, COLORREF pole) {
    const float px = x + s * 0.40f, w = fmaxv(1.2f, s * 0.075f);
    rrectF(x + s * 0.23f, y + s * 0.71f, s * 0.42f, s * 0.085f, s * 0.04f, pole);
    rrectF(x + s * 0.32f, y + s * 0.66f, s * 0.24f, s * 0.08f, s * 0.03f, pole);
    lineF(px, y + s * 0.19f, px, y + s * 0.70f, w, pole);
    const float t[6] = { px - w * 0.3f, y + s * 0.15f, x + s * 0.80f, y + s * 0.315f, px - w * 0.3f, y + s * 0.48f };
    polyF(t, 3, cloth);
    const float sh[6] = { px - w * 0.3f, y + s * 0.315f, x + s * 0.80f, y + s * 0.315f, px - w * 0.3f, y + s * 0.48f };
    polyF(sh, 3, blend(cloth, RGB(0, 0, 0), 46));
}
static void icX(float cx, float cy, float h, float w, COLORREF c) {
    lineF(cx - h, cy - h, cx + h, cy + h, w, c);
    lineF(cx - h, cy + h, cx + h, cy - h, w, c);
}
static void icRestart(float cx, float cy, float s, COLORREF c) {
    const float r = s * 0.27f, t = s * 0.095f, a0 = -PI_F / 2 + 0.35f, sweep = TAU_F - 1.25f;
    arcF(cx, cy, r, t, a0, sweep, c);
    const float e = a0 + sweep + 0.12f, ex = cx + r * fcos(e), ey = cy + r * fsin(e);
    const float tx = -fsin(e), ty = fcos(e), nx = fcos(e), ny = fsin(e), hl = s * 0.20f, hw = s * 0.165f;
    triF(ex + tx * hl, ey + ty * hl, ex + nx * hw - tx * s * 0.03f, ey + ny * hw - ty * s * 0.03f,
         ex - nx * hw - tx * s * 0.03f, ey - ny * hw - ty * s * 0.03f, c);
}
static void icFull(float cx, float cy, float s, bool exitIcon, COLORREF c) {
    const float h = s * 0.28f, a = s * 0.16f, w = fmaxv(1.3f, s * 0.085f);
    for (int k = 0; k < 4; ++k) {
        const float dx = (k & 1) ? 1.f : -1.f, dy = (k & 2) ? 1.f : -1.f;
        float x = cx + dx * h, y = cy + dy * h;
        float ix = -dx, iy = -dy;
        if (exitIcon) { x = cx + dx * (h - a); y = cy + dy * (h - a); ix = dx; iy = dy; }
        lineF(x, y, x + ix * a, y, w, c);
        lineF(x, y, x, y + iy * a, w, c);
    }
}
static void icMenu(float cx, float cy, float s, COLORREF c) {
    const float h = s * 0.25f, w = fmaxv(1.3f, s * 0.085f);
    for (int k = -1; k <= 1; ++k) lineF(cx - h, cy + k * s * 0.19f, cx + h, cy + k * s * 0.19f, w, c);
}
static void icClock(float cx, float cy, float s, COLORREF c) {
    const float r = s * 0.30f, w = fmaxv(1.2f, s * 0.085f);
    ringF(cx, cy + s * 0.05f, r, w, c);
    rrectF(cx - s * 0.09f, cy - s * 0.40f, s * 0.18f, s * 0.08f, s * 0.03f, c);
    lineF(cx, cy - s * 0.33f, cx, cy - s * 0.27f, w, c);
    lineF(cx, cy + s * 0.05f, cx, cy - s * 0.12f, w, c);
    lineF(cx, cy + s * 0.05f, cx + s * 0.12f, cy + s * 0.05f, w, c);
}
static void icNote(float cx, float cy, float s, COLORREF c) {
    const float w = fmaxv(1.3f, s * 0.09f);
    circleF(cx - s * 0.12f, cy + s * 0.22f, s * 0.14f, c);
    lineF(cx + s * 0.02f - w * 0.5f, cy + s * 0.22f, cx + s * 0.02f - w * 0.5f, cy - s * 0.32f, w, c);
    lineF(cx + s * 0.02f - w * 0.5f, cy - s * 0.32f, cx + s * 0.22f, cy - s * 0.18f, w, c);
    lineF(cx + s * 0.22f, cy - s * 0.18f, cx + s * 0.22f, cy - s * 0.06f, w, c);
}
static void icBag(float cx, float cy, float s, COLORREF c) {
    const float w = fmaxv(1.2f, s * 0.08f);
    rrectF(cx - s * 0.27f, cy - s * 0.12f, s * 0.54f, s * 0.44f, s * 0.07f, c);
    arcF(cx, cy - s * 0.12f, s * 0.14f, w, PI_F, PI_F, c);
}
static void icChart(float cx, float cy, float s, COLORREF c) {
    const float bw = s * 0.13f, b = cy + s * 0.29f, r = s * 0.04f;
    rrectF(cx - s * 0.26f, b - s * 0.28f, bw, s * 0.28f, r, c);
    rrectF(cx - bw * 0.5f, b - s * 0.56f, bw, s * 0.56f, r, c);
    rrectF(cx + s * 0.26f - bw, b - s * 0.40f, bw, s * 0.40f, r, c);
}
static void icSwords(float cx, float cy, float s, COLORREF c) {
    const float k = 0.70710678f;
    for (int i = 0; i < 2; ++i) {
        const float d = i ? -1.f : 1.f, ux = d * k, uy = k, px = k, py = -d * k;
        const float tx = cx - ux * s * 0.50f, ty = cy - uy * s * 0.50f;
        const float gx = cx + ux * s * 0.20f, gy = cy + uy * s * 0.20f, bw = s * 0.055f;
        const float nx = tx + ux * s * 0.10f, ny = ty + uy * s * 0.10f;
        const float blade[10] = { tx, ty, nx + px * bw, ny + py * bw, gx + px * bw, gy + py * bw, gx - px * bw, gy - py * bw, nx - px * bw, ny - py * bw };
        polyF(blade, 5, c);
        lineF(gx - px * s * 0.15f, gy - py * s * 0.15f, gx + px * s * 0.15f, gy + py * s * 0.15f, fmaxv(1.2f, s * 0.075f), c);
        lineF(gx, gy, gx + ux * s * 0.15f, gy + uy * s * 0.15f, fmaxv(1.2f, s * 0.08f), c);
        circleF(gx + ux * s * 0.19f, gy + uy * s * 0.19f, fmaxv(0.9f, s * 0.05f), c);
    }
}
static void icCoin(float cx, float cy, float r) {
    const uint32_t hi = px32(RGB(255, 222, 110)), lo = px32(RGB(236, 160, 34));
    circleF(cx, cy, r, RGB(206, 134, 24));
    const float ri = r * 0.82f;
    raster(cx - ri, cy - ri, cx + ri, cy + ri, [=](float px, float py) { return flen(px - cx, py - cy) - ri; },
           [=](float, float py) { return lerp32(hi, lo, (py - cy + ri) / (2 * ri)); });
    if (r >= 4) ringF(cx, cy, r * 0.5f, fmaxv(0.9f, r * 0.13f), RGB(214, 142, 26), 200);
}
static void icPlay(float cx, float cy, float s, COLORREF c) {
    triF(cx - s * 0.20f, cy - s * 0.27f, cx - s * 0.20f, cy + s * 0.27f, cx + s * 0.27f, cy, c);
}
static void icPause(float cx, float cy, float s, COLORREF c) {
    rrectF(cx - s * 0.22f, cy - s * 0.25f, s * 0.15f, s * 0.5f, s * 0.04f, c);
    rrectF(cx + s * 0.07f, cy - s * 0.25f, s * 0.15f, s * 0.5f, s * 0.04f, c);
}
static void icSkip(float cx, float cy, float s, int dir, COLORREF c) {
    const float d = (float)dir;
    triF(cx - d * s * 0.22f, cy - s * 0.22f, cx - d * s * 0.22f, cy + s * 0.22f, cx + d * s * 0.12f, cy, c);
    rrectF(dir > 0 ? cx + s * 0.13f : cx - s * 0.23f, cy - s * 0.22f, s * 0.10f, s * 0.44f, s * 0.03f, c);
}
static void icFolder(float cx, float cy, float s, COLORREF c) {
    rrectF(cx - s * 0.32f, cy - s * 0.24f, s * 0.28f, s * 0.14f, s * 0.05f, c);
    rrectF(cx - s * 0.32f, cy - s * 0.16f, s * 0.64f, s * 0.42f, s * 0.07f, c);
}
static void icCheck(float cx, float cy, float s, COLORREF c) {
    const float w = fmaxv(1.3f, s * 0.11f);
    lineF(cx - s * 0.26f, cy, cx - s * 0.08f, cy + s * 0.18f, w, c);
    lineF(cx - s * 0.08f, cy + s * 0.18f, cx + s * 0.28f, cy - s * 0.2f, w, c);
}
static void icLock(float cx, float cy, float s, COLORREF c) {
    rrectF(cx - s * 0.24f, cy - s * 0.05f, s * 0.48f, s * 0.36f, s * 0.07f, c);
    arcF(cx, cy - s * 0.05f, s * 0.15f, fmaxv(1.2f, s * 0.08f), PI_F, PI_F, c);
}
static void icSkull(float cx, float cy, float s, COLORREF c, COLORREF bg) {
    circleF(cx, cy - s * 0.06f, s * 0.27f, c);
    rrectF(cx - s * 0.16f, cy + s * 0.08f, s * 0.32f, s * 0.2f, s * 0.05f, c);
    circleF(cx - s * 0.10f, cy - s * 0.04f, s * 0.07f, bg);
    circleF(cx + s * 0.10f, cy - s * 0.04f, s * 0.07f, bg);
    triF(cx, cy + s * 0.05f, cx - s * 0.04f, cy + s * 0.12f, cx + s * 0.04f, cy + s * 0.12f, bg);
    for (int k = -1; k <= 1; ++k) lineF(cx + k * s * 0.07f, cy + s * 0.20f, cx + k * s * 0.07f, cy + s * 0.27f, fmaxv(1.f, s * 0.035f), bg);
}

static void bigMine(float cx, float cy, float R, float a, float b, bool led) {
    const float k = 0.57735027f;
    static const float D[14][3] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 },
                                    { k, k, k }, { k, k, -k }, { k, -k, k }, { k, -k, -k }, { -k, k, k }, { -k, k, -k }, { -k, -k, k }, { -k, -k, -k } };
    float sx[14], sy[14], sz[14];
    int ord[14];
    const float ca = fcos(a), sa = fsin(a), cb = fcos(b), sb = fsin(b);
    for (int i = 0; i < 14; ++i) {
        const float x = D[i][0] * ca + D[i][2] * sa, z1 = -D[i][0] * sa + D[i][2] * ca;
        sx[i] = x; sy[i] = D[i][1] * cb - z1 * sb; sz[i] = D[i][1] * sb + z1 * cb;
        ord[i] = i;
        for (int j = i; j > 0 && sz[ord[j - 1]] > sz[ord[j]]; --j) { const int t = ord[j]; ord[j] = ord[j - 1]; ord[j - 1] = t; }
    }
    auto spike = [&](int i) {
        const float len = flen(sx[i], sy[i]), sh = 0.5f + 0.5f * sz[i];
        const COLORREF col = blend(RGB(34, 36, 44), RGB(178, 184, 200), (int)(sh * 256));
        const float bx = cx + sx[i] * R * 0.8f, by = cy + sy[i] * R * 0.8f, tx = cx + sx[i] * R * 1.46f, ty = cy + sy[i] * R * 1.46f;
        if (len > 0.04f) {
            const float nx = -sy[i] / len, ny = sx[i] / len, w0 = R * 0.17f, w1 = R * 0.06f;
            const float q[8] = { bx + nx * w0, by + ny * w0, tx + nx * w1, ty + ny * w1, tx - nx * w1, ty - ny * w1, bx - nx * w0, by - ny * w0 };
            polyF(q, 4, col);
        }
        circleF(tx, ty, R * 0.09f, blend(col, RGB(255, 255, 255), (int)(sh * 70)));
    };
    for (int n = 0; n < 14; ++n) if (sz[ord[n]] < 0) spike(ord[n]);
    const uint32_t hi = px32(RGB(158, 164, 182)), lo = px32(RGB(16, 17, 22));
    const float hx = cx - R * 0.38f, hy = cy - R * 0.42f;
    raster(cx - R, cy - R, cx + R, cy + R, [=](float px, float py) { return flen(px - cx, py - cy) - R; },
           [=](float px, float py) { return lerp32(hi, lo, flen(px - hx, py - hy) / (R * 1.85f)); });
    arcF(cx, cy, R * 0.93f, R * 0.07f, 0.15f, 1.3f, RGB(255, 255, 255), 50);
    for (int n = 0; n < 14; ++n) if (sz[ord[n]] >= 0) spike(ord[n]);
    circleF(cx - R * 0.36f, cy - R * 0.40f, R * 0.22f, RGB(255, 255, 255), 120);
    circleF(cx - R * 0.40f, cy - R * 0.44f, R * 0.09f, RGB(255, 255, 255), 220);
    if (led) {
        circleF(cx + R * 0.28f, cy + R * 0.22f, R * 0.24f, RGB(255, 50, 50), 70);
        circleF(cx + R * 0.28f, cy + R * 0.22f, R * 0.11f, RGB(255, 80, 70));
    } else circleF(cx + R * 0.28f, cy + R * 0.22f, R * 0.11f, RGB(90, 24, 24));
}
static void icHome(float cx, float cy, float s, COLORREF c) {
    const float w = s * 0.2f;
    triF(cx - w * 1.45f, cy - s * 0.02f, cx, cy - s * 0.3f, cx + w * 1.45f, cy - s * 0.02f, c);
    rrectF(cx - w, cy - s * 0.06f, 2 * w, s * 0.3f, s * 0.03f, c);
}
static void icShuffle(float cx, float cy, float s, COLORREF c) {
    const float w = fmaxv(1.2f, s * 0.075f), a = s * 0.3f, h = s * 0.17f, hd = s * 0.1f;
    lineF(cx - a, cy + h, cx + a - hd, cy - h, w, c);
    lineF(cx - a, cy - h, cx + a - hd, cy + h, w, c);
    triF(cx + a + hd * 0.4f, cy - h, cx + a - hd * 0.9f, cy - h - hd, cx + a - hd * 0.9f, cy - h + hd, c);
    triF(cx + a + hd * 0.4f, cy + h, cx + a - hd * 0.9f, cy + h - hd, cx + a - hd * 0.9f, cy + h + hd, c);
}
static void icRepeat(float cx, float cy, float s, COLORREF c, bool one) {
    const float w = fmaxv(1.2f, s * 0.075f), a = s * 0.3f, h = s * 0.17f, hd = s * 0.1f;
    lineF(cx - a + h, cy - h, cx + a - h, cy - h, w, c);
    lineF(cx - a + h, cy + h, cx + a - h, cy + h, w, c);
    arcF(cx - a + h, cy, h, w, PI_F / 2, PI_F, c);
    arcF(cx + a - h, cy, h, w, -PI_F / 2, PI_F, c);
    triF(cx + hd * 1.3f, cy - h, cx - hd * 0.5f, cy - h - hd, cx - hd * 0.5f, cy - h + hd, c);
    triF(cx - hd * 1.3f, cy + h, cx + hd * 0.5f, cy + h - hd, cx + hd * 0.5f, cy + h + hd, c);
    if (one) lineF(cx, cy - h * 0.45f, cx, cy + h * 0.45f, w * 0.9f, c);
}
static void icPalette(float cx, float cy, float s, COLORREF bg) {
    circleF(cx, cy, s * 0.42f, RGB(236, 226, 206));
    circleF(cx + s * 0.16f, cy + s * 0.16f, s * 0.1f, bg);
    const COLORREF dots[4] = { RGB(232, 72, 72), RGB(255, 196, 64), RGB(80, 190, 110), RGB(80, 150, 255) };
    const float px[4] = { -0.2f, -0.02f, 0.18f, -0.22f }, py[4] = { -0.06f, -0.24f, -0.12f, 0.16f };
    for (int k = 0; k < 4; ++k) circleF(cx + px[k] * s, cy + py[k] * s, s * 0.075f, dots[k]);
}
