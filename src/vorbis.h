#pragma once

static const double VB_PI = 3.14159265358979323846;
static double vbFloor(double x) { const double i = (double)(int64_t)x; return x < i ? i - 1 : i; }
static double vbPow2(int e) { union { double d; uint64_t u; } p; p.u = (uint64_t)(e + 1023) << 52; return p.d; }
static double vbLdexp(double v, int e) {
    while (e > 1000) { v *= vbPow2(1000); e -= 1000; }
    while (e < -1000) { v *= vbPow2(-1000); e += 1000; }
    return v * vbPow2(e);
}
static double vbSin(double x) {
    x -= 2 * VB_PI * vbFloor(x / (2 * VB_PI));
    if (x > VB_PI) x -= 2 * VB_PI;
    if (x > VB_PI / 2) x = VB_PI - x;
    else if (x < -VB_PI / 2) x = -VB_PI - x;
    const double x2 = x * x;
    double term = x, sum = x;
    for (int k = 1; k < 12; ++k) { term *= -x2 / ((2.0 * k) * (2.0 * k + 1)); sum += term; }
    return sum;
}
static double vbCos(double x) { return vbSin(x + VB_PI / 2); }
static double vbExp(double x) {
    const double LN2 = 0.69314718055994531;
    const double k = vbFloor(x / LN2 + 0.5), r = x - k * LN2;
    double term = 1, sum = 1;
    for (int i = 1; i < 22; ++i) { term *= r / i; sum += term; }
    return vbLdexp(sum, (int)k);
}
static int vbIlog(uint32_t v) { int r = 0; while (v) { ++r; v >>= 1; } return r; }
static uint32_t vbRev32(uint32_t n) {
    n = ((n & 0xAAAAAAAAu) >> 1) | ((n & 0x55555555u) << 1);
    n = ((n & 0xCCCCCCCCu) >> 2) | ((n & 0x33333333u) << 2);
    n = ((n & 0xF0F0F0F0u) >> 4) | ((n & 0x0F0F0F0Fu) << 4);
    n = ((n & 0xFF00FF00u) >> 8) | ((n & 0x00FF00FFu) << 8);
    return (n >> 16) | (n << 16);
}

struct VbBits { const uint8_t* p; int n, pos, cnt; uint64_t acc; bool eop; };
static void vbBitsInit(VbBits& b, const uint8_t* p, int n) { b.p = p; b.n = n; b.pos = 0; b.cnt = 0; b.acc = 0; b.eop = false; }
static uint32_t vbPeek(VbBits& b) {
    while (b.cnt <= 56 && b.pos < b.n) { b.acc |= (uint64_t)b.p[b.pos++] << b.cnt; b.cnt += 8; }
    return (uint32_t)b.acc;
}
static void vbSkip(VbBits& b, int n) {
    if (n > b.cnt) { b.eop = true; b.acc = 0; b.cnt = 0; return; }
    b.acc >>= n; b.cnt -= n;
}
static uint32_t vbRead(VbBits& b, int n) {
    if (n <= 0) return 0;
    vbPeek(b);
    if (n > b.cnt) { b.eop = true; b.acc = 0; b.cnt = 0; return 0; }
    const uint32_t v = (uint32_t)(b.acc & (n >= 32 ? 0xFFFFFFFFull : ((1ull << n) - 1)));
    b.acc >>= n; b.cnt -= n;
    return v;
}

enum { VB_LUTB = 10 };
struct VbBook {
    int dim, entries, used, single, singleLen, nlong;
    uint8_t* len;
    int32_t* lut;
    uint32_t* lcode;
    int32_t* lsym;
    uint8_t* llen;
    float* vq;
};
struct VbFloor {
    int parts, mult, values;
    uint8_t pclass[32], cdim[16], csub[16];
    int16_t cmaster[16], sbooks[16][8];
    int xl[256];
    uint8_t sorted[256], lowN[256], highN[256];
};
struct VbRes { int type, begin, end, psize, classes, classbook; int16_t books[64][8]; };
struct VbMap { int submaps, steps; uint8_t mag[256], ang[256], mux[256], floorOf[16], resOf[16]; };
struct VbMode { int bf, map; };

struct Vorb {
    HANDLE heap;
    const uint8_t* data;
    int size, pos;
    uint32_t serial;
    bool haveSerial;
    const uint8_t *seg, *dp;
    int nseg, segi;
    uint8_t* pkt;
    int pktCap, pktLen;
    int ch, rate, bs[2], outCh;
    VbBook* books;
    int nbooks;
    VbFloor* floors;
    int nfloors;
    VbRes* res;
    int nres;
    VbMap* maps;
    int nmaps, nmodes;
    VbMode mode[64];
    float* slope[2];
    float* tw[2];
    float* fftw[2];
    int* rev[2];
    float *fbufA, *fbufB;
    float** vec;
    float** ybuf;
    float** prev;
    int** Y;
    int* curve;
    int* cls;
    bool* unused;
    bool* skip;
    int pn;
    float* outF;
    int16_t* out;
    int outN, outPos;
    bool eof;
};

static void* vbAlloc(Vorb* v, size_t n) { return HeapAlloc(v->heap, HEAP_ZERO_MEMORY, n ? n : 1); }

static bool vbNextPage(Vorb* v) {
    for (;;) {
        if (v->pos + 27 > v->size) return false;
        const uint8_t* p = v->data + v->pos;
        if (p[0] != 'O' || p[1] != 'g' || p[2] != 'g' || p[3] != 'S') {
            int k = v->pos + 1;
            while (k + 4 <= v->size && !(v->data[k] == 'O' && v->data[k + 1] == 'g' && v->data[k + 2] == 'g' && v->data[k + 3] == 'S')) ++k;
            if (k + 4 > v->size) return false;
            v->pos = k;
            continue;
        }
        const int nseg = p[26];
        if (v->pos + 27 + nseg > v->size) return false;
        int body = 0;
        for (int i = 0; i < nseg; ++i) body += p[27 + i];
        if (v->pos + 27 + nseg + body > v->size) return false;
        const uint32_t serial = (uint32_t)p[14] | ((uint32_t)p[15] << 8) | ((uint32_t)p[16] << 16) | ((uint32_t)p[17] << 24);
        const int next = v->pos + 27 + nseg + body;
        if (!v->haveSerial) { v->haveSerial = true; v->serial = serial; }
        else if (serial != v->serial) { v->pos = next; continue; }
        v->seg = p + 27;
        v->nseg = nseg;
        v->segi = 0;
        v->dp = p + 27 + nseg;
        v->pos = next;
        return true;
    }
}

static bool vbNextPacket(Vorb* v) {
    v->pktLen = 0;
    for (;;) {
        if (v->segi >= v->nseg) {
            if (!vbNextPage(v)) return false;
            continue;
        }
        const int L = v->seg[v->segi++];
        if (v->pktLen + L > v->pktCap) {
            int cap = v->pktCap ? v->pktCap * 2 : 65536;
            while (cap < v->pktLen + L) cap *= 2;
            uint8_t* np = (uint8_t*)vbAlloc(v, (size_t)cap);
            if (!np) return false;
            if (v->pktLen) __builtin_memcpy(np, v->pkt, (size_t)v->pktLen);
            if (v->pkt) HeapFree(v->heap, 0, v->pkt);
            v->pkt = np;
            v->pktCap = cap;
        }
        __builtin_memcpy(v->pkt + v->pktLen, v->dp, (size_t)L);
        v->pktLen += L;
        v->dp += L;
        if (L < 255) return true;
    }
}

static float vbF32(uint32_t x) {
    const uint32_t mant = x & 0x1FFFFF;
    const int ex = (int)((x & 0x7FE00000u) >> 21);
    const double r = (x & 0x80000000u) ? -(double)mant : (double)mant;
    return (float)vbLdexp(r, ex - 788);
}
static int vbLookup1(int entries, int dim) {
    int lo = 1, hi = entries;
    auto fits = [&](int r) {
        uint64_t p = 1;
        for (int i = 0; i < dim; ++i) { p *= (uint64_t)r; if (p > (uint64_t)entries) return false; }
        return true;
    };
    while (lo < hi) {
        const int mid = lo + (hi - lo + 1) / 2;
        if (fits(mid)) lo = mid; else hi = mid - 1;
    }
    return lo;
}

static bool vbBook(Vorb* v, VbBits& b, VbBook& c) {
    if (vbRead(b, 24) != 0x564342) return false;
    c.dim = (int)vbRead(b, 16);
    c.entries = (int)vbRead(b, 24);
    c.single = -1;
    if (c.entries <= 0) return false;
    c.len = (uint8_t*)vbAlloc(v, (size_t)c.entries);
    if (!vbRead(b, 1)) {
        const bool sparse = vbRead(b, 1) != 0;
        for (int i = 0; i < c.entries; ++i) {
            if (sparse && !vbRead(b, 1)) { c.len[i] = 0; continue; }
            c.len[i] = (uint8_t)(vbRead(b, 5) + 1);
        }
    } else {
        int cur = 0, clen = (int)vbRead(b, 5) + 1;
        while (cur < c.entries) {
            const int num = (int)vbRead(b, vbIlog((uint32_t)(c.entries - cur)));
            if (cur + num > c.entries || clen > 32 || b.eop) return false;
            for (int k = 0; k < num; ++k) c.len[cur + k] = (uint8_t)clen;
            cur += num;
            ++clen;
        }
    }
    const int lookup = (int)vbRead(b, 4);
    if (lookup == 1 || lookup == 2) {
        const float mn = vbF32(vbRead(b, 32)), dl = vbF32(vbRead(b, 32));
        const int vbits = (int)vbRead(b, 4) + 1;
        const bool seq = vbRead(b, 1) != 0;
        if (!c.dim) return false;
        const int lv = lookup == 1 ? vbLookup1(c.entries, c.dim) : c.entries * c.dim;
        uint32_t* mult = (uint32_t*)vbAlloc(v, (size_t)lv * 4);
        for (int i = 0; i < lv; ++i) mult[i] = vbRead(b, vbits);
        if (b.eop) return false;
        c.vq = (float*)vbAlloc(v, (size_t)c.entries * c.dim * 4);
        if (!c.vq) return false;
        for (int e = 0; e < c.entries; ++e) {
            float last = 0;
            uint64_t div = 1;
            for (int i = 0; i < c.dim; ++i) {
                const int off = lookup == 1 ? (int)((uint64_t)e / div % (uint64_t)lv) : e * c.dim + i;
                const float val = mult[off] * dl + mn + last;
                if (seq) last = val;
                c.vq[e * c.dim + i] = val;
                if (lookup == 1) div *= (uint64_t)lv;
            }
        }
        HeapFree(v->heap, 0, mult);
    } else if (lookup != 0) return false;
    if (b.eop) return false;

    int first = 0, used = 0;
    while (first < c.entries && !c.len[first]) ++first;
    for (int i = 0; i < c.entries; ++i) used += c.len[i] != 0;
    c.used = used;
    if (!used) return true;
    if (used == 1) { c.single = first; c.singleLen = c.len[first]; return true; }
    uint32_t* code = (uint32_t*)vbAlloc(v, (size_t)c.entries * 4);
    uint32_t avail[33] = {};
    code[first] = 0;
    for (int i = 1; i <= c.len[first]; ++i) avail[i] = 1u << (32 - i);
    int nlong = c.len[first] > VB_LUTB;
    for (int i = first + 1; i < c.entries; ++i) {
        int z = c.len[i];
        if (!z) continue;
        while (z > 0 && !avail[z]) --z;
        if (z == 0) return false;
        const uint32_t r = avail[z];
        avail[z] = 0;
        code[i] = r;
        if (z != c.len[i])
            for (int y = c.len[i]; y > z; --y) avail[y] = r + (1u << (32 - y));
        nlong += c.len[i] > VB_LUTB;
    }
    c.lut = (int32_t*)vbAlloc(v, (size_t)4 << VB_LUTB);
    for (int i = 0; i < (1 << VB_LUTB); ++i) c.lut[i] = -1;
    c.lcode = (uint32_t*)vbAlloc(v, (size_t)nlong * 4 + 4);
    c.lsym = (int32_t*)vbAlloc(v, (size_t)nlong * 4 + 4);
    c.llen = (uint8_t*)vbAlloc(v, (size_t)nlong + 1);
    for (int i = 0; i < c.entries; ++i) {
        const int L = c.len[i];
        if (!L) continue;
        const uint32_t rc = vbRev32(code[i]);
        if (L <= VB_LUTB) {
            for (uint32_t f = rc; f < (1u << VB_LUTB); f += 1u << L) c.lut[f] = (i << 6) | L;
        } else {
            c.lcode[c.nlong] = rc;
            c.lsym[c.nlong] = i;
            c.llen[c.nlong] = (uint8_t)L;
            ++c.nlong;
        }
    }
    HeapFree(v->heap, 0, code);
    return true;
}

static int vbDecode(VbBits& b, const VbBook& c) {
    if (c.single >= 0) { vbPeek(b); vbSkip(b, c.singleLen); return b.eop ? -1 : c.single; }
    if (!c.used) { b.eop = true; return -1; }
    const uint32_t pk = vbPeek(b);
    const int32_t e = c.lut[pk & ((1u << VB_LUTB) - 1)];
    if (e >= 0) { vbSkip(b, e & 63); return b.eop ? -1 : e >> 6; }
    for (int i = 0; i < c.nlong; ++i) {
        const uint32_t m = c.llen[i] >= 32 ? 0xFFFFFFFFu : (1u << c.llen[i]) - 1;
        if ((pk & m) == c.lcode[i]) { vbSkip(b, c.llen[i]); return b.eop ? -1 : c.lsym[i]; }
    }
    b.eop = true;
    return -1;
}

static bool vbSetup(Vorb* v, VbBits& b) {
    v->nbooks = (int)vbRead(b, 8) + 1;
    v->books = (VbBook*)vbAlloc(v, sizeof(VbBook) * (size_t)v->nbooks);
    for (int i = 0; i < v->nbooks; ++i) if (!vbBook(v, b, v->books[i])) return false;
    const int times = (int)vbRead(b, 6) + 1;
    for (int i = 0; i < times; ++i) if (vbRead(b, 16)) return false;
    v->nfloors = (int)vbRead(b, 6) + 1;
    v->floors = (VbFloor*)vbAlloc(v, sizeof(VbFloor) * (size_t)v->nfloors);
    for (int i = 0; i < v->nfloors; ++i) {
        if (vbRead(b, 16) != 1) return false;
        VbFloor& f = v->floors[i];
        f.parts = (int)vbRead(b, 5);
        int maxc = -1;
        for (int k = 0; k < f.parts; ++k) { f.pclass[k] = (uint8_t)vbRead(b, 4); if (f.pclass[k] > maxc) maxc = f.pclass[k]; }
        for (int k = 0; k <= maxc; ++k) {
            f.cdim[k] = (uint8_t)(vbRead(b, 3) + 1);
            f.csub[k] = (uint8_t)vbRead(b, 2);
            f.cmaster[k] = f.csub[k] ? (int16_t)vbRead(b, 8) : -1;
            if (f.cmaster[k] >= v->nbooks) return false;
            for (int j = 0; j < (1 << f.csub[k]); ++j) {
                f.sbooks[k][j] = (int16_t)((int)vbRead(b, 8) - 1);
                if (f.sbooks[k][j] >= v->nbooks) return false;
            }
        }
        f.mult = (int)vbRead(b, 2) + 1;
        const int rb = (int)vbRead(b, 4);
        f.xl[0] = 0;
        f.xl[1] = 1 << rb;
        f.values = 2;
        for (int k = 0; k < f.parts; ++k)
            for (int j = 0; j < f.cdim[f.pclass[k]]; ++j) {
                if (f.values >= 256) return false;
                f.xl[f.values++] = (int)vbRead(b, rb);
            }
        for (int k = 0; k < f.values; ++k) f.sorted[k] = (uint8_t)k;
        for (int k = 1; k < f.values; ++k)
            for (int j = k; j > 0 && f.xl[f.sorted[j - 1]] > f.xl[f.sorted[j]]; --j) {
                const uint8_t t = f.sorted[j]; f.sorted[j] = f.sorted[j - 1]; f.sorted[j - 1] = t;
            }
        for (int k = 2; k < f.values; ++k) {
            int lo = 0, hi = 1, lx = -1, hx = 1 << 30;
            for (int j = 0; j < k; ++j) {
                const int x = f.xl[j];
                if (x < f.xl[k] && x > lx) { lx = x; lo = j; }
                if (x > f.xl[k] && x < hx) { hx = x; hi = j; }
            }
            f.lowN[k] = (uint8_t)lo;
            f.highN[k] = (uint8_t)hi;
        }
    }
    v->nres = (int)vbRead(b, 6) + 1;
    v->res = (VbRes*)vbAlloc(v, sizeof(VbRes) * (size_t)v->nres);
    for (int i = 0; i < v->nres; ++i) {
        VbRes& r = v->res[i];
        r.type = (int)vbRead(b, 16);
        if (r.type > 2) return false;
        r.begin = (int)vbRead(b, 24);
        r.end = (int)vbRead(b, 24);
        r.psize = (int)vbRead(b, 24) + 1;
        r.classes = (int)vbRead(b, 6) + 1;
        r.classbook = (int)vbRead(b, 8);
        if (r.classbook >= v->nbooks || v->books[r.classbook].dim > 64) return false;
        uint8_t casc[64];
        for (int k = 0; k < r.classes; ++k) {
            const int low = (int)vbRead(b, 3);
            const int high = vbRead(b, 1) ? (int)vbRead(b, 5) : 0;
            casc[k] = (uint8_t)(high * 8 + low);
        }
        for (int k = 0; k < r.classes; ++k)
            for (int j = 0; j < 8; ++j) {
                r.books[k][j] = (casc[k] >> j) & 1 ? (int16_t)vbRead(b, 8) : (int16_t)-1;
                if (r.books[k][j] >= v->nbooks || (r.books[k][j] >= 0 && !v->books[r.books[k][j]].vq)) return false;
            }
    }
    v->nmaps = (int)vbRead(b, 6) + 1;
    v->maps = (VbMap*)vbAlloc(v, sizeof(VbMap) * (size_t)v->nmaps);
    for (int i = 0; i < v->nmaps; ++i) {
        VbMap& m = v->maps[i];
        if (vbRead(b, 16) != 0) return false;
        m.submaps = vbRead(b, 1) ? (int)vbRead(b, 4) + 1 : 1;
        m.steps = vbRead(b, 1) ? (int)vbRead(b, 8) + 1 : 0;
        const int cb = vbIlog((uint32_t)(v->ch - 1));
        for (int k = 0; k < m.steps; ++k) {
            m.mag[k] = (uint8_t)vbRead(b, cb);
            m.ang[k] = (uint8_t)vbRead(b, cb);
            if (m.mag[k] >= v->ch || m.ang[k] >= v->ch || m.mag[k] == m.ang[k]) return false;
        }
        if (vbRead(b, 2)) return false;
        for (int c = 0; c < v->ch; ++c) {
            m.mux[c] = m.submaps > 1 ? (uint8_t)vbRead(b, 4) : 0;
            if (m.mux[c] >= m.submaps) return false;
        }
        for (int s = 0; s < m.submaps; ++s) {
            vbRead(b, 8);
            m.floorOf[s] = (uint8_t)vbRead(b, 8);
            m.resOf[s] = (uint8_t)vbRead(b, 8);
            if (m.floorOf[s] >= v->nfloors || m.resOf[s] >= v->nres) return false;
        }
    }
    v->nmodes = (int)vbRead(b, 6) + 1;
    for (int i = 0; i < v->nmodes; ++i) {
        v->mode[i].bf = (int)vbRead(b, 1);
        vbRead(b, 16);
        vbRead(b, 16);
        v->mode[i].map = (int)vbRead(b, 8);
        if (v->mode[i].map >= v->nmaps) return false;
    }
    return !b.eop;
}

static void vbTables(Vorb* v) {
    for (int k = 0; k < 2; ++k) {
        const int n = v->bs[k], M = n / 2, K = n / 4, L = n / 2;
        v->slope[k] = (float*)vbAlloc(v, (size_t)L * 4);
        for (int i = 0; i < L; ++i) {
            const double s = vbSin((i + 0.5) / L * VB_PI / 2);
            v->slope[k][i] = (float)vbSin(VB_PI / 2 * s * s);
        }
        v->tw[k] = (float*)vbAlloc(v, (size_t)K * 8);
        for (int p = 0; p < K; ++p) {
            const double a = -VB_PI * (p + 0.125) / M;
            v->tw[k][2 * p] = (float)vbCos(a);
            v->tw[k][2 * p + 1] = (float)vbSin(a);
        }
        v->fftw[k] = (float*)vbAlloc(v, (size_t)K * 4 + 8);
        for (int p = 0; p < K / 2; ++p) {
            const double a = -2 * VB_PI * p / K;
            v->fftw[k][2 * p] = (float)vbCos(a);
            v->fftw[k][2 * p + 1] = (float)vbSin(a);
        }
        v->rev[k] = (int*)vbAlloc(v, (size_t)K * 4);
        const int bits = vbIlog((uint32_t)K) - 1;
        for (int i = 0; i < K; ++i) v->rev[k][i] = (int)(vbRev32((uint32_t)i) >> (32 - bits));
    }
}

static void vbImdct(Vorb* v, int k, const float* X, float* y) {
    const int n = v->bs[k], M = n / 2, K = n / 4;
    float* z = v->fbufA;
    float* u = v->fbufB;
    const float* tw = v->tw[k];
    const int* rv = v->rev[k];
    for (int p = 0; p < K; ++p) {
        const float a = X[2 * p], b = X[M - 1 - 2 * p], c = tw[2 * p], s = tw[2 * p + 1];
        const int q = rv[p];
        z[2 * q] = a * c - b * s;
        z[2 * q + 1] = a * s + b * c;
    }
    const float* fw = v->fftw[k];
    for (int len = 2; len <= K; len <<= 1) {
        const int half = len >> 1, step = K / len;
        for (int i = 0; i < K; i += len)
            for (int j = 0; j < half; ++j) {
                const float wr = fw[2 * j * step], wi = fw[2 * j * step + 1];
                float* e = z + 2 * (i + j);
                float* o = z + 2 * (i + j + half);
                const float tr = o[0] * wr - o[1] * wi, ti = o[0] * wi + o[1] * wr;
                o[0] = e[0] - tr; o[1] = e[1] - ti;
                e[0] += tr; e[1] += ti;
            }
    }
    for (int j = 0; j < K; ++j) {
        const float a = z[2 * j], b = z[2 * j + 1], c = tw[2 * j], s = tw[2 * j + 1];
        u[2 * j] = a * c - b * s;
        u[M - 1 - 2 * j] = -(a * s + b * c);
    }
    const int h = M / 2;
    for (int i = 0; i < h; ++i) y[i] = u[i + h];
    for (int i = h; i < 3 * h; ++i) y[i] = -u[3 * h - 1 - i];
    for (int i = 3 * h; i < n; ++i) y[i] = -u[i - 3 * h];
}

static bool vbFloorDecode(Vorb* v, VbBits& b, const VbFloor& f, int* Y) {
    if (!vbRead(b, 1)) return false;
    static const int RANGE[4] = { 256, 128, 86, 64 };
    const int rb = vbIlog((uint32_t)(RANGE[f.mult - 1] - 1));
    Y[0] = (int)vbRead(b, rb);
    Y[1] = (int)vbRead(b, rb);
    int off = 2;
    for (int i = 0; i < f.parts; ++i) {
        const int c = f.pclass[i], cd = f.cdim[c], cb = f.csub[c], cs = (1 << cb) - 1;
        int cval = 0;
        if (cb) { cval = vbDecode(b, v->books[f.cmaster[c]]); if (cval < 0) return false; }
        for (int j = 0; j < cd; ++j) {
            const int bk = f.sbooks[c][cval & cs];
            cval >>= cb;
            if (bk >= 0) { const int r = vbDecode(b, v->books[bk]); if (r < 0) return false; Y[off + j] = r; }
            else Y[off + j] = 0;
        }
        off += cd;
    }
    return !b.eop;
}

static void vbRenderLine(int x0, int y0, int x1, int y1, int* out, int n) {
    const int dy = y1 - y0, adx = x1 - x0, base = dy / adx;
    int ady = dy < 0 ? -dy : dy;
    const int sy = dy < 0 ? base - 1 : base + 1;
    ady -= (base < 0 ? -base : base) * adx;
    int y = y0, err = 0;
    if (x0 < n) out[x0] = y;
    for (int x = x0 + 1; x < x1 && x < n; ++x) {
        err += ady;
        if (err >= adx) { err -= adx; y += sy; } else y += base;
        out[x] = y;
    }
}

static void vbFloorCurve(const VbFloor& f, const int* Y, int* curve, int n2) {
    static const int RANGE[4] = { 256, 128, 86, 64 };
    const int range = RANGE[f.mult - 1];
    int fy[256];
    uint8_t ok[256];
    fy[0] = Y[0]; fy[1] = Y[1]; ok[0] = ok[1] = 1;
    for (int i = 2; i < f.values; ++i) {
        const int lo = f.lowN[i], hi = f.highN[i];
        const int x0 = f.xl[lo], y0 = fy[lo], x1 = f.xl[hi], y1 = fy[hi], X = f.xl[i];
        const int dy = y1 - y0, adx = x1 - x0, ady = dy < 0 ? -dy : dy;
        const int off = adx ? ady * (X - x0) / adx : 0;
        const int pred = dy < 0 ? y0 - off : y0 + off;
        const int val = Y[i], hroom = range - pred, lroom = pred, room = (hroom < lroom ? hroom : lroom) * 2;
        if (val) {
            ok[lo] = ok[hi] = ok[i] = 1;
            if (val >= room) fy[i] = hroom > lroom ? val - lroom + pred : pred - val + hroom - 1;
            else fy[i] = (val & 1) ? pred - ((val + 1) >> 1) : pred + (val >> 1);
        } else { ok[i] = 0; fy[i] = pred; }
    }
    int lx = 0, ly = fy[f.sorted[0]] * f.mult, hx = 0, hy = ly;
    for (int k = 1; k < f.values; ++k) {
        const int i = f.sorted[k];
        if (!ok[i]) continue;
        hy = fy[i] * f.mult;
        hx = f.xl[i];
        if (hx > lx) vbRenderLine(lx, ly, hx, hy, curve, n2);
        lx = hx; ly = hy;
    }
    if (hx < n2) vbRenderLine(hx, hy, n2, hy, curve, n2);
}

static float VB_FLOOR_DB[256];

static void vbResidue(Vorb* v, VbBits& b, const VbRes& r, float** vecs, const bool* skip, int nch, int n2) {
    const VbBook& cbk = v->books[r.classbook];
    const int cpw = cbk.dim;
    if (cpw <= 0) return;
    if (r.type == 2) {
        bool any = false;
        for (int c = 0; c < nch; ++c) any |= !skip[c];
        if (!any) return;
        float* iv = v->fbufA;
        const int total = n2 * nch;
        for (int i = 0; i < total; ++i) iv[i] = 0;
        const int beg = r.begin < total ? r.begin : total, end = r.end < total ? r.end : total;
        if (end > beg) {
            const int parts = (end - beg) / r.psize;
            int* cls = v->cls;
            for (int pass = 0; pass < 8 && !b.eop; ++pass) {
                int pc = 0;
                while (pc < parts) {
                    if (pass == 0) {
                        int t = vbDecode(b, cbk);
                        if (t < 0) goto deint;
                        for (int i = cpw - 1; i >= 0; --i) { cls[pc + i] = t % r.classes; t /= r.classes; }
                    }
                    for (int i = 0; i < cpw && pc < parts; ++i, ++pc) {
                        const int bk = r.books[cls[pc]][pass];
                        if (bk < 0) continue;
                        const VbBook& vb = v->books[bk];
                        const int off = beg + pc * r.psize;
                        for (int k = 0; k < r.psize;) {
                            const int e = vbDecode(b, vb);
                            if (e < 0) goto deint;
                            const float* q = vb.vq + e * vb.dim;
                            for (int d = 0; d < vb.dim && k < r.psize; ++d) iv[off + k++] += q[d];
                        }
                    }
                }
            }
        }
    deint:
        for (int c = 0; c < nch; ++c) {
            float* o = vecs[c];
            for (int i = 0; i < n2; ++i) o[i] = iv[i * nch + c];
        }
        return;
    }
    const int beg = r.begin < n2 ? r.begin : n2, end = r.end < n2 ? r.end : n2;
    if (end <= beg) return;
    const int parts = (end - beg) / r.psize, stride = parts + cpw;
    int* cls = v->cls;
    for (int pass = 0; pass < 8; ++pass) {
        int pc = 0;
        while (pc < parts) {
            if (pass == 0)
                for (int c = 0; c < nch; ++c) {
                    if (skip[c]) continue;
                    int t = vbDecode(b, cbk);
                    if (t < 0) return;
                    for (int i = cpw - 1; i >= 0; --i) { cls[c * stride + pc + i] = t % r.classes; t /= r.classes; }
                }
            for (int i = 0; i < cpw && pc < parts; ++i, ++pc)
                for (int c = 0; c < nch; ++c) {
                    if (skip[c]) continue;
                    const int bk = r.books[cls[c * stride + pc]][pass];
                    if (bk < 0) continue;
                    const VbBook& vb = v->books[bk];
                    float* o = vecs[c] + beg + pc * r.psize;
                    if (r.type == 0) {
                        const int step = r.psize / vb.dim;
                        for (int j = 0; j < step; ++j) {
                            const int e = vbDecode(b, vb);
                            if (e < 0) return;
                            const float* q = vb.vq + e * vb.dim;
                            for (int d = 0; d < vb.dim; ++d) o[j + d * step] += q[d];
                        }
                    } else {
                        for (int k = 0; k < r.psize;) {
                            const int e = vbDecode(b, vb);
                            if (e < 0) return;
                            const float* q = vb.vq + e * vb.dim;
                            for (int d = 0; d < vb.dim && k < r.psize; ++d) o[k++] += q[d];
                        }
                    }
                }
        }
    }
}

static int vbAudio(Vorb* v) {
    VbBits b;
    vbBitsInit(b, v->pkt, v->pktLen);
    if (vbRead(b, 1) != 0) return -1;
    const int mi = (int)vbRead(b, vbIlog((uint32_t)(v->nmodes - 1)));
    if (mi >= v->nmodes || b.eop) return -1;
    const VbMode& md = v->mode[mi];
    const int bf = md.bf, n = v->bs[bf], n2 = n / 2;
    int pw = 0, nw = 0;
    if (bf) { pw = (int)vbRead(b, 1); nw = (int)vbRead(b, 1); }
    const VbMap& m = v->maps[md.map];
    for (int c = 0; c < v->ch; ++c) {
        const VbFloor& f = v->floors[m.floorOf[m.mux[c]]];
        v->unused[c] = !vbFloorDecode(v, b, f, v->Y[c]);
        for (int i = 0; i < n2; ++i) v->vec[c][i] = 0;
    }
    for (int c = 0; c < v->ch; ++c) v->skip[c] = v->unused[c];
    for (int i = 0; i < m.steps; ++i)
        if (!v->skip[m.mag[i]] || !v->skip[m.ang[i]]) v->skip[m.mag[i]] = v->skip[m.ang[i]] = false;
    for (int s = 0; s < m.submaps; ++s) {
        float* vs[256];
        bool sk[256];
        int nch = 0;
        for (int c = 0; c < v->ch; ++c)
            if (m.mux[c] == s) { vs[nch] = v->vec[c]; sk[nch] = v->skip[c]; ++nch; }
        vbResidue(v, b, v->res[m.resOf[s]], vs, sk, nch, n2);
    }
    for (int i = m.steps - 1; i >= 0; --i) {
        float* M = v->vec[m.mag[i]];
        float* A = v->vec[m.ang[i]];
        for (int j = 0; j < n2; ++j) {
            const float mm = M[j], aa = A[j];
            float nm, na;
            if (mm > 0) { if (aa > 0) { nm = mm; na = mm - aa; } else { na = mm; nm = mm + aa; } }
            else { if (aa > 0) { nm = mm; na = mm + aa; } else { na = mm; nm = mm - aa; } }
            M[j] = nm; A[j] = na;
        }
    }
    const int bs0 = v->bs[0];
    const int ls = bf && !pw ? n / 4 - bs0 / 4 : 0, le = bf && !pw ? n / 4 + bs0 / 4 : n2;
    const int rs = bf && !nw ? n * 3 / 4 - bs0 / 4 : n2, re = bf && !nw ? n * 3 / 4 + bs0 / 4 : n;
    const float* lsl = v->slope[bf && !pw ? 0 : bf];
    const float* rsl = v->slope[bf && !nw ? 0 : bf];
    const int pn = v->pn, outN = pn ? pn / 4 + n / 4 : 0;
    for (int c = 0; c < v->ch; ++c) {
        float* y = v->ybuf[c];
        if (v->unused[c]) {
            for (int i = 0; i < n; ++i) y[i] = 0;
        } else {
            const VbFloor& f = v->floors[m.floorOf[m.mux[c]]];
            vbFloorCurve(f, v->Y[c], v->curve, n2);
            float* x = v->vec[c];
            for (int i = 0; i < n2; ++i) {
                int q = v->curve[i];
                q = q < 0 ? 0 : q > 255 ? 255 : q;
                x[i] *= VB_FLOOR_DB[q];
            }
            vbImdct(v, bf, x, y);
            for (int i = 0; i < ls; ++i) y[i] = 0;
            for (int i = ls; i < le; ++i) y[i] *= lsl[i - ls];
            for (int i = rs; i < re; ++i) y[i] *= rsl[re - 1 - i];
            for (int i = re; i < n; ++i) y[i] = 0;
        }
        if (pn) {
            const float* pv = v->prev[c];
            float* o = v->outF + c;
            const int ph = pn / 2, shift = n / 4 - pn / 4;
            for (int t = 0; t < outN; ++t) {
                float s = t < ph ? pv[t] : 0;
                const int ci = t + shift;
                if (ci >= 0 && ci < n) s += y[ci];
                o[t * v->ch] = s;
            }
        }
        float* pv = v->prev[c];
        for (int i = 0; i < n2; ++i) pv[i] = y[n2 + i];
    }
    v->pn = n;
    return outN;
}

static void vbEmit(Vorb* v, int frames) {
    const int ch = v->ch, oc = v->outCh;
    for (int t = 0; t < frames; ++t) {
        const float* s = v->outF + t * ch;
        float l, r;
        if (ch == 1) l = r = s[0];
        else if (ch == 2) { l = s[0]; r = s[1]; }
        else if (ch == 4) { l = (s[0] + s[2]) * 0.7f; r = (s[1] + s[3]) * 0.7f; }
        else { l = s[0] + 0.7f * s[1]; r = s[2] + 0.7f * s[1]; if (ch >= 5) { l += 0.6f * s[3]; r += 0.6f * s[4]; } l *= 0.6f; r *= 0.6f; }
        for (int k = 0; k < oc; ++k) {
            const float x = (k ? r : l) * 32768.f;
            const int q = (int)(x + (x >= 0 ? 0.5f : -0.5f));
            v->out[t * oc + k] = (int16_t)(q > 32767 ? 32767 : q < -32768 ? -32768 : q);
        }
    }
    v->outN = frames;
    v->outPos = 0;
}

static void vbClose(Vorb* v) {
    if (!v) return;
    HANDLE h = v->heap;
    if (h) HeapDestroy(h);
}

static Vorb* vbOpen(const uint8_t* data, int size) {
    HANDLE h = HeapCreate(0, 0, 0);
    if (!h) return nullptr;
    Vorb* v = (Vorb*)HeapAlloc(h, HEAP_ZERO_MEMORY, sizeof(Vorb));
    if (!v) { HeapDestroy(h); return nullptr; }
    v->heap = h;
    v->data = data;
    v->size = size;
    if (!VB_FLOOR_DB[255]) {
        const double L = 16.055133 / 255.0;
        for (int i = 0; i < 256; ++i) VB_FLOOR_DB[i] = (float)vbExp((i - 255) * L);
    }
    VbBits b;
    if (!vbNextPacket(v)) goto fail;
    vbBitsInit(b, v->pkt, v->pktLen);
    if (vbRead(b, 8) != 1) goto fail;
    for (int i = 0; i < 6; ++i) if (vbRead(b, 8) != (uint32_t)"vorbis"[i]) goto fail;
    if (vbRead(b, 32) != 0) goto fail;
    v->ch = (int)vbRead(b, 8);
    v->rate = (int)vbRead(b, 32);
    vbRead(b, 32); vbRead(b, 32); vbRead(b, 32);
    v->bs[0] = 1 << vbRead(b, 4);
    v->bs[1] = 1 << vbRead(b, 4);
    if (!v->ch || v->rate <= 0 || v->bs[0] < 64 || v->bs[1] > 8192 || v->bs[0] > v->bs[1] || b.eop) goto fail;
    if (!vbNextPacket(v)) goto fail;
    if (!vbNextPacket(v)) goto fail;
    vbBitsInit(b, v->pkt, v->pktLen);
    if (vbRead(b, 8) != 5) goto fail;
    for (int i = 0; i < 6; ++i) if (vbRead(b, 8) != (uint32_t)"vorbis"[i]) goto fail;
    if (!vbSetup(v, b)) goto fail;
    vbTables(v);
    {
        const int bs1 = v->bs[1], ch = v->ch;
        v->outCh = ch > 1 ? 2 : 1;
        v->fbufA = (float*)vbAlloc(v, (size_t)4 * bs1 * (ch > 2 ? ch : 2));
        v->fbufB = (float*)vbAlloc(v, (size_t)4 * bs1);
        v->vec = (float**)vbAlloc(v, sizeof(float*) * (size_t)ch);
        v->ybuf = (float**)vbAlloc(v, sizeof(float*) * (size_t)ch);
        v->prev = (float**)vbAlloc(v, sizeof(float*) * (size_t)ch);
        v->Y = (int**)vbAlloc(v, sizeof(int*) * (size_t)ch);
        for (int c = 0; c < ch; ++c) {
            v->vec[c] = (float*)vbAlloc(v, (size_t)2 * bs1);
            v->ybuf[c] = (float*)vbAlloc(v, (size_t)4 * bs1);
            v->prev[c] = (float*)vbAlloc(v, (size_t)2 * bs1);
            v->Y[c] = (int*)vbAlloc(v, 4 * 256);
        }
        v->curve = (int*)vbAlloc(v, (size_t)2 * bs1);
        v->cls = (int*)vbAlloc(v, (size_t)4 * (bs1 * (ch > 2 ? ch : 2) + 64 * ch));
        v->unused = (bool*)vbAlloc(v, (size_t)ch);
        v->skip = (bool*)vbAlloc(v, (size_t)ch);
        v->outF = (float*)vbAlloc(v, (size_t)4 * bs1 * ch);
        v->out = (int16_t*)vbAlloc(v, (size_t)2 * bs1 * 2);
        if (!v->fbufA || !v->outF || !v->out || !v->cls) goto fail;
    }
    return v;
fail:
    HeapDestroy(h);
    return nullptr;
}

static int vbRead16(Vorb* v, int16_t* dst, int frames) {
    int got = 0;
    const int oc = v->outCh;
    while (got < frames) {
        if (v->outPos < v->outN) {
            int k = v->outN - v->outPos;
            if (k > frames - got) k = frames - got;
            __builtin_memcpy(dst + got * oc, v->out + v->outPos * oc, (size_t)k * oc * 2);
            v->outPos += k;
            got += k;
            continue;
        }
        if (v->eof) break;
        if (!vbNextPacket(v)) { v->eof = true; break; }
        if (!v->pktLen) continue;
        const int n = vbAudio(v);
        if (n > 0) vbEmit(v, n);
    }
    return got;
}
