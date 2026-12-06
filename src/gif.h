#pragma once
#include <wincodec.h>

struct Gif { int w, h, n, total; uint32_t* px; int* delay; };
enum { GIF_PARRY, GIF_DEATH, NGIF };
static Gif gifs[NGIF];
static int64_t gifAt[NGIF] = { -1, -1 };
static int gifLen[NGIF];
static IWICImagingFactory* wicF;

static int64_t qms() {
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t.QuadPart / (qpf.QuadPart / 1000 ? qpf.QuadPart / 1000 : 1);
}

static IWICImagingFactory* wic() {
    if (!wicF) {
        CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
        if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, IID_IWICImagingFactory, (void**)&wicF))) wicF = nullptr;
    }
    return wicF;
}

static void gifFree(Gif& g) {
    if (g.px) HeapFree(GetProcessHeap(), 0, g.px);
    if (g.delay) HeapFree(GetProcessHeap(), 0, g.delay);
    __builtin_memset(&g, 0, sizeof g);
}

static int mdInt(IWICMetadataQueryReader* q, const wchar_t* name, int def) {
    if (!q) return def;
    PROPVARIANT v;
    __builtin_memset(&v, 0, sizeof v);
    int r = def;
    if (SUCCEEDED(q->GetMetadataByName(name, &v))) {
        if (v.vt == VT_UI1) r = v.bVal;
        else if (v.vt == VT_UI2) r = v.uiVal;
        else if (v.vt == VT_UI4) r = (int)v.ulVal;
        else if (v.vt == VT_I4) r = (int)v.lVal;
        else if (v.vt == VT_BOOL) r = v.boolVal ? 1 : 0;
    }
    PropVariantClear(&v);
    return r;
}

static void gifShrink(const uint32_t* src, int sw, int sh, uint32_t* dst, int dw, int dh) {
    if (sw == dw && sh == dh) { __builtin_memcpy(dst, src, (size_t)sw * sh * 4); return; }
    for (int y = 0; y < dh; ++y) {
        const int y0 = y * sh / dh, y1 = imax(y0 + 1, (y + 1) * sh / dh);
        for (int x = 0; x < dw; ++x) {
            const int x0 = x * sw / dw, x1 = imax(x0 + 1, (x + 1) * sw / dw);
            uint32_t a = 0, r = 0, g = 0, b = 0, n = 0;
            for (int yy = y0; yy < y1; ++yy) {
                const uint32_t* row = src + (size_t)yy * sw;
                for (int xx = x0; xx < x1; ++xx) {
                    const uint32_t p = row[xx];
                    a += p >> 24; r += (p >> 16) & 255; g += (p >> 8) & 255; b += p & 255; ++n;
                }
            }
            dst[(size_t)y * dw + x] = ((a / n) << 24) | ((r / n) << 16) | ((g / n) << 8) | (b / n);
        }
    }
}

static bool gifLoad(Gif& out, const wchar_t* path) {
    gifFree(out);
    IWICImagingFactory* f = wic();
    if (!f) return false;
    IWICBitmapDecoder* dec = nullptr;
    if (FAILED(f->CreateDecoderFromFilename(path, NULL, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &dec)) || !dec) return false;
    UINT nf = 0;
    dec->GetFrameCount(&nf);
    int n = imin((int)nf, 400);
    int lw = 0, lh = 0;
    IWICMetadataQueryReader* gq = nullptr;
    if (SUCCEEDED(dec->GetMetadataQueryReader(&gq)) && gq) {
        lw = mdInt(gq, L"/logscrdesc/Width", 0);
        lh = mdInt(gq, L"/logscrdesc/Height", 0);
        gq->Release();
    }
    if (n > 0 && (lw <= 0 || lh <= 0)) {
        IWICBitmapFrameDecode* f0 = nullptr;
        if (SUCCEEDED(dec->GetFrame(0, &f0)) && f0) {
            UINT a = 0, b = 0;
            f0->GetSize(&a, &b);
            lw = (int)a; lh = (int)b;
            f0->Release();
        }
    }
    if (n <= 0 || lw <= 0 || lh <= 0 || lw > 8192 || lh > 8192) { dec->Release(); return false; }
    float sc = fminv(1.f, 560.f / (float)imax(lw, lh));
    int tw = imax(1, (int)(lw * sc)), th = imax(1, (int)(lh * sc));
    while ((int64_t)tw * th * 4 * n > (56ll << 20)) {
        if (tw > 96 && th > 96) { tw = tw * 7 / 8; th = th * 7 / 8; }
        else n = imax(1, n * 3 / 4);
    }
    HANDLE hp = GetProcessHeap();
    uint32_t* canvas = (uint32_t*)HeapAlloc(hp, HEAP_ZERO_MEMORY, (size_t)lw * lh * 4);
    uint32_t* prev = (uint32_t*)HeapAlloc(hp, 0, (size_t)lw * lh * 4);
    uint32_t* fbuf = nullptr;
    out.px = (uint32_t*)HeapAlloc(hp, 0, (size_t)tw * th * 4 * n);
    out.delay = (int*)HeapAlloc(hp, 0, sizeof(int) * (size_t)n);
    int done = 0;
    if (canvas && prev && out.px && out.delay) {
        for (int k = 0; k < n; ++k) {
            IWICBitmapFrameDecode* fr = nullptr;
            if (FAILED(dec->GetFrame((UINT)k, &fr)) || !fr) break;
            IWICMetadataQueryReader* q = nullptr;
            fr->GetMetadataQueryReader(&q);
            const int left = mdInt(q, L"/imgdesc/Left", 0), top = mdInt(q, L"/imgdesc/Top", 0);
            const int dly = mdInt(q, L"/grctlext/Delay", 0), disp = mdInt(q, L"/grctlext/Disposal", 0);
            if (q) q->Release();
            UINT fw = 0, fh = 0;
            fr->GetSize(&fw, &fh);
            IWICFormatConverter* cvt = nullptr;
            bool ok = fw > 0 && fh > 0 && fw <= 8192 && fh <= 8192 && SUCCEEDED(f->CreateFormatConverter(&cvt)) && cvt &&
                      SUCCEEDED(cvt->Initialize(fr, GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, NULL, 0, WICBitmapPaletteTypeMedianCut));
            if (ok) {
                fbuf = (uint32_t*)(fbuf ? HeapReAlloc(hp, 0, fbuf, (size_t)fw * fh * 4) : HeapAlloc(hp, 0, (size_t)fw * fh * 4));
                ok = fbuf && SUCCEEDED(cvt->CopyPixels(NULL, fw * 4, fw * fh * 4, (BYTE*)fbuf));
            }
            if (cvt) cvt->Release();
            fr->Release();
            if (!ok) break;
            if (disp == 3) __builtin_memcpy(prev, canvas, (size_t)lw * lh * 4);
            for (int y = 0; y < (int)fh; ++y) {
                const int cy = top + y;
                if (cy < 0 || cy >= lh) continue;
                for (int x = 0; x < (int)fw; ++x) {
                    const int cx = left + x;
                    if (cx < 0 || cx >= lw) continue;
                    const uint32_t s = fbuf[(size_t)y * fw + x], a = s >> 24;
                    if (!a) continue;
                    uint32_t& d = canvas[(size_t)cy * lw + cx];
                    d = a == 255 ? s : s + mix32(0, d, 255 - a);
                }
            }
            gifShrink(canvas, lw, lh, out.px + (size_t)done * tw * th, tw, th);
            out.delay[done++] = dly >= 2 ? dly * 10 : 100;
            if (disp == 2) {
                for (int y = imax(0, top); y < imin(lh, top + (int)fh); ++y)
                    for (int x = imax(0, left); x < imin(lw, left + (int)fw); ++x) canvas[(size_t)y * lw + x] = 0;
            } else if (disp == 3) __builtin_memcpy(canvas, prev, (size_t)lw * lh * 4);
        }
    }
    if (canvas) HeapFree(hp, 0, canvas);
    if (prev) HeapFree(hp, 0, prev);
    if (fbuf) HeapFree(hp, 0, fbuf);
    dec->Release();
    if (!done) { gifFree(out); return false; }
    out.w = tw;
    out.h = th;
    out.n = done;
    out.total = 0;
    for (int k = 0; k < done; ++k) out.total += out.delay[k];
    return true;
}

static int gifFrameAt(const Gif& g, int64_t t) {
    if (g.n <= 1 || g.total <= 0) return 0;
    t %= g.total;
    for (int k = 0; k < g.n; ++k) {
        if (t < g.delay[k]) return k;
        t -= g.delay[k];
    }
    return g.n - 1;
}

static void gifDraw(const Gif& g, int frame, float cx, float cy, float bw, float bh, int alpha) {
    if (!g.n || alpha <= 0) return;
    GdiFlush();
    const float s = fminv(bw / g.w, bh / g.h);
    if (s <= 0) return;
    const float dw = g.w * s, dh = g.h * s, x0 = cx - dw * 0.5f, y0 = cy - dh * 0.5f;
    const int ix0 = imax(0, (int)x0), iy0 = imax(0, (int)y0);
    const int ix1 = imin(imin(cv.w, clipX1), (int)(x0 + dw + 1)), iy1 = imin(cv.h, (int)(y0 + dh + 1));
    const uint32_t* src = g.px + (size_t)frame * g.w * g.h;
    const float inv = 1.f / s;
    const int al = imin(256, alpha);
    static int16_t tXa[8192], tXb[8192];
    static uint16_t tWx[8192];
    if (ix1 - ix0 > 8192) return;
    for (int x = ix0; x < ix1; ++x) {
        const float u = (x + 0.5f - x0) * inv - 0.5f;
        const int ux = (int)(u + 1) - 1;
        tWx[x - ix0] = (uint16_t)((u - ux) * 256);
        tXa[x - ix0] = (int16_t)imax(0, imin(g.w - 1, ux));
        tXb[x - ix0] = (int16_t)imax(0, imin(g.w - 1, ux + 1));
    }
    for (int y = iy0; y < iy1; ++y) {
        const float v = (y + 0.5f - y0) * inv - 0.5f;
        int vy = (int)(v + 1) - 1;
        const float fy = v - vy;
        const int ya = imax(0, imin(g.h - 1, vy)), yb = imax(0, imin(g.h - 1, vy + 1));
        const uint32_t *ra = src + (size_t)ya * g.w, *rb = src + (size_t)yb * g.w;
        uint32_t* row = cv.px + (size_t)y * cv.w;
        const int wy = (int)(fy * 256);
        for (int x = ix0; x < ix1; ++x) {
            const int wx = tWx[x - ix0], xa = tXa[x - ix0], xb = tXb[x - ix0];
            const uint32_t top = mix32(ra[xa], ra[xb], (uint32_t)wx), bot = mix32(rb[xa], rb[xb], (uint32_t)wx);
            uint32_t p = mix32(top, bot, (uint32_t)wy);
            const uint32_t pa = (((p >> 24) * (uint32_t)al) >> 8);
            if (!pa) continue;
            const uint32_t rbp = ((p & 0xFF00FFu) * (uint32_t)al >> 8) & 0xFF00FFu, gp = (((p >> 8) & 0xFFu) * (uint32_t)al >> 8) & 0xFFu;
            const uint32_t d = row[x], keep = 256 - pa - (pa >> 7);
            const uint32_t drb = ((d & 0xFF00FFu) * keep >> 8) & 0xFF00FFu, dg = (((d >> 8) & 0xFFu) * keep >> 8) & 0xFFu;
            uint32_t orb = drb + rbp, og = dg + gp;
            if ((orb & 0x1FF) > 255) orb = (orb & 0xFFFF0000u) | 255;
            if (((orb >> 16) & 0x1FF) > 255) orb = (orb & 0xFFFFu) | 0xFF0000u;
            if (og > 255) og = 255;
            row[x] = 0xFF000000u | orb | (og << 8);
        }
    }
}

static void gifStart(int k) {
    if (k < 0 || k >= NGIF || !gifs[k].n) return;
    const Gif& g = gifs[k];
    const int loop = g.n > 1 ? g.total : 0;
    if (k == GIF_PARRY) gifLen[k] = loop ? imin(loop, 4000) : 1200;
    else gifLen[k] = (loop ? iclamp(loop, 600, 3000) : 900) + 1000;
    gifAt[k] = qms();
}
static void gifStop() { for (int k = 0; k < NGIF; ++k) gifAt[k] = -1; }
static bool gifBusy() {
    bool any = false;
    const int64_t now = qms();
    for (int k = 0; k < NGIF; ++k) {
        if (gifAt[k] < 0) continue;
        if (!gifs[k].n || now - gifAt[k] >= gifLen[k]) gifAt[k] = -1;
        else any = true;
    }
    return any;
}

static void drawGifs(float cx, float cy, float aw, float ah) {
    const int64_t now = qms();
    for (int k = 0; k < NGIF; ++k) {
        if (gifAt[k] < 0 || !gifs[k].n) continue;
        const int64_t t = now - gifAt[k];
        if (t < 0 || t >= gifLen[k]) continue;
        const Gif& g = gifs[k];
        float a;
        if (k == GIF_PARRY) a = fminv(1.f, fminv((float)t / 100.f, (float)(gifLen[k] - t) / 250.f));
        else a = fminv(1.f, fminv((float)t / 120.f, (float)(gifLen[k] - t) / 1000.f));
        const int al = (int)(fclampv(a, 0, 1) * 256);
        const float box = k == GIF_PARRY ? 0.5f : 0.62f;
        gifDraw(g, gifFrameAt(g, t), cx, cy, aw * box, ah * box, al);
    }
}
