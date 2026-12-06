#pragma once

enum { IMINES = 10, ICOINS = 6, IXP = 14, IPARRY_XP = 6, IUNLOCK = 25, IPARRY_PRICE = 40, ICACHE = 4096 };
enum : uint8_t { IS_ACTIVE = 0, IS_SOLVED = 1, IS_LOCKED = 2 };
enum { IE_SOLVED = 1, IE_LOCKED, IE_UNLOCKED, IE_PARRY };

struct ISector { int32_t sx, sy; uint64_t open, flag, defused; uint8_t used, state; int8_t boom; uint8_t mark; };
struct IEvent { int kind; int32_t sx, sy; };
struct ICell { int32_t x, y; };
struct IMC { int32_t sx, sy; uint64_t m; uint32_t ok; };

static ISector* iTab;
static int iCap, iCount;
static uint64_t iSeed = 1;
static bool iStarted;
static int32_t iSafeX, iSafeY, iFxX, iFxY;
static int iSolved, iBooms, iParried, iUnlocked;
static float iCamX = 0.5f, iCamY = 0.5f, iZoom = 28;
static IEvent iEv[64];
static int iEvN;
static ICell* iLog;
static int iLogN, iLogCap;
static bool iLogOn;
static ICell *iStk, *iTouch;
static int iStkCap, iTouchCap;
static IMC iMC[ICACHE];

static void* iRealloc(void* p, size_t n) {
    return p ? HeapReAlloc(GetProcessHeap(), 0, p, n) : HeapAlloc(GetProcessHeap(), 0, n);
}
static bool iGrowArr(ICell*& a, int& cap, int need) {
    if (need <= cap) return true;
    int nc = cap ? cap * 2 : 1024;
    while (nc < need) nc *= 2;
    ICell* n = (ICell*)iRealloc(a, sizeof(ICell) * (size_t)nc);
    if (!n) return false;
    a = n;
    cap = nc;
    return true;
}

static uint32_t iHash(int32_t sx, int32_t sy) {
    uint64_t h = (uint64_t)(uint32_t)sx * 0x9E3779B97F4A7C15ull + (uint64_t)(uint32_t)sy * 0xC2B2AE3D27D4EB4Full;
    h ^= h >> 31; h *= 0xBF58476D1CE4E5B9ull; h ^= h >> 29;
    return (uint32_t)h;
}
static ISector* iFind(int32_t sx, int32_t sy) {
    if (!iCap) return nullptr;
    for (uint32_t i = iHash(sx, sy) & (uint32_t)(iCap - 1);; i = (i + 1) & (uint32_t)(iCap - 1)) {
        ISector& s = iTab[i];
        if (!s.used) return nullptr;
        if (s.sx == sx && s.sy == sy) return &s;
    }
}
static void iGrow() {
    const int nc = iCap ? iCap * 2 : 1024;
    ISector* nt = (ISector*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(ISector) * (size_t)nc);
    if (!nt) return;
    for (int k = 0; k < iCap; ++k) {
        if (!iTab[k].used) continue;
        uint32_t i = iHash(iTab[k].sx, iTab[k].sy) & (uint32_t)(nc - 1);
        while (nt[i].used) i = (i + 1) & (uint32_t)(nc - 1);
        nt[i] = iTab[k];
    }
    if (iTab) HeapFree(GetProcessHeap(), 0, iTab);
    iTab = nt;
    iCap = nc;
}
static ISector* iGet(int32_t sx, int32_t sy) {
    if (ISector* s = iFind(sx, sy)) return s;
    if ((iCount + 1) * 2 > iCap) iGrow();
    if ((iCount + 1) * 8 > iCap * 7) return nullptr;
    uint32_t i = iHash(sx, sy) & (uint32_t)(iCap - 1);
    while (iTab[i].used) i = (i + 1) & (uint32_t)(iCap - 1);
    ISector& s = iTab[i];
    __builtin_memset(&s, 0, sizeof s);
    s.used = 1;
    s.sx = sx;
    s.sy = sy;
    s.boom = -1;
    ++iCount;
    return &s;
}

static void iCacheClear() { __builtin_memset(iMC, 0, sizeof iMC); }
static uint64_t iGen(int32_t sx, int32_t sy) {
    IMC& c = iMC[iHash(sx, sy) & (ICACHE - 1)];
    if (c.ok && c.sx == sx && c.sy == sy) return c.m;
    uint64_t r = iSeed ^ ((uint64_t)(uint32_t)sx * 0x9E3779B97F4A7C15ull) ^ ((uint64_t)(uint32_t)sy * 0xD1B54A32D192ED03ull);
    auto next = [&]() {
        uint64_t z = (r += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    };
    uint64_t ex = 0;
    if (iStarted)
        for (int dy = -1; dy <= 1; ++dy)
            for (int dx = -1; dx <= 1; ++dx) {
                const int32_t x = iSafeX + dx, y = iSafeY + dy;
                if ((x >> 3) == sx && (y >> 3) == sy) ex |= 1ull << ((y & 7) * 8 + (x & 7));
            }
    uint8_t cand[64];
    int n = 0;
    for (int k = 0; k < 64; ++k) if (!((ex >> k) & 1)) cand[n++] = (uint8_t)k;
    uint64_t m = 0;
    for (int k = 0; k < IMINES && k < n; ++k) {
        const int j = k + (int)(next() % (uint64_t)(n - k));
        const uint8_t t = cand[k]; cand[k] = cand[j]; cand[j] = t;
        m |= 1ull << cand[k];
    }
    c.sx = sx; c.sy = sy; c.m = m; c.ok = 1;
    return m;
}
static uint64_t iMines(int32_t sx, int32_t sy) {
    const uint64_t m = iGen(sx, sy);
    const ISector* s = iFind(sx, sy);
    return s ? m & ~s->defused : m;
}
static inline int iBit(int32_t x, int32_t y) { return (y & 7) * 8 + (x & 7); }
static bool iMineAt(int32_t x, int32_t y) { return (iMines(x >> 3, y >> 3) >> iBit(x, y)) & 1; }
static int iAdj(int32_t x, int32_t y) {
    int a = 0;
    for (int dy = -1; dy <= 1; ++dy)
        for (int dx = -1; dx <= 1; ++dx)
            if (dx || dy) a += iMineAt(x + dx, y + dy);
    return a;
}
static void iSectorNums(int32_t sx, int32_t sy, uint8_t* nums, uint64_t* own) {
    uint64_t mm[3][3];
    for (int ny = 0; ny < 3; ++ny)
        for (int nx = 0; nx < 3; ++nx) mm[ny][nx] = iMines(sx + nx - 1, sy + ny - 1);
    *own = mm[1][1];
    auto at = [&](int lx, int ly) -> int {
        const int nx = lx < 0 ? 0 : lx > 7 ? 2 : 1, ny = ly < 0 ? 0 : ly > 7 ? 2 : 1;
        return (int)((mm[ny][nx] >> (((ly + 8) & 7) * 8 + ((lx + 8) & 7))) & 1);
    };
    for (int ly = 0; ly < 8; ++ly)
        for (int lx = 0; lx < 8; ++lx) {
            int a = 0;
            for (int dy = -1; dy <= 1; ++dy)
                for (int dx = -1; dx <= 1; ++dx)
                    if (dx || dy) a += at(lx + dx, ly + dy);
            nums[ly * 8 + lx] = (uint8_t)a;
        }
}

static void iEvent(int kind, int32_t sx, int32_t sy) { if (iEvN < 64) iEv[iEvN++] = { kind, sx, sy }; }
static void iLogCell(int32_t x, int32_t y) {
    if (!iLogOn || !iGrowArr(iLog, iLogCap, iLogN + 1) || iLogN >= 60000) return;
    iLog[iLogN++] = { x, y };
}

static void iCheckSolved(int32_t sx, int32_t sy);
static int iFlood(int32_t x0, int32_t y0);

static bool iOpenZeroNear(int32_t x, int32_t y) {
    for (int dy = -1; dy <= 1; ++dy)
        for (int dx = -1; dx <= 1; ++dx) {
            if (!dx && !dy) continue;
            const int32_t nx = x + dx, ny = y + dy;
            const ISector* n = iFind(nx >> 3, ny >> 3);
            if (n && n->state != IS_LOCKED && ((n->open >> iBit(nx, ny)) & 1) && !iMineAt(nx, ny) && !iAdj(nx, ny)) return true;
        }
    return false;
}
static void iRefeed(int32_t x0, int32_t y0, int32_t x1, int32_t y1) {
    for (int32_t y = y0; y <= y1; ++y)
        for (int32_t x = x0; x <= x1; ++x) {
            const ISector* s = iFind(x >> 3, y >> 3);
            if (s && (s->state == IS_LOCKED || (((s->open | s->flag) >> iBit(x, y)) & 1))) continue;
            if (!iMineAt(x, y) && iOpenZeroNear(x, y)) iFlood(x, y);
        }
}

static void iUnlock(int32_t sx, int32_t sy) {
    ISector* s = iFind(sx, sy);
    if (!s || s->state != IS_LOCKED) return;
    s->state = IS_ACTIVE;
    if (s->boom >= 0) {
        const uint64_t bit = 1ull << s->boom;
        s->open &= ~bit;
        s->flag |= bit;
        s->boom = -1;
    }
    ++iUnlocked;
    iEvent(IE_UNLOCKED, sx, sy);
    iRefeed(sx * 8 - 1, sy * 8 - 1, sx * 8 + 8, sy * 8 + 8);
    iCheckSolved(sx, sy);
}

static void iCheckSolved(int32_t sx, int32_t sy) {
    ISector* s = iFind(sx, sy);
    if (!s || s->state != IS_ACTIVE) return;
    const uint64_t m = iMines(sx, sy);
    if ((s->open | m) != ~0ull) return;
    s->state = IS_SOLVED;
    s->flag = m;
    ++iSolved;
    iEvent(IE_SOLVED, sx, sy);
    for (int dy = -1; dy <= 1; ++dy)
        for (int dx = -1; dx <= 1; ++dx) {
            const ISector* n = iFind(sx + dx, sy + dy);
            if (n && n->state == IS_LOCKED) iUnlock(sx + dx, sy + dy);
        }
}

static int iFlood(int32_t x0, int32_t y0) {
    int sp = 0, cnt = 0, nt = 0;
    if (!iGrowArr(iStk, iStkCap, 16)) return 0;
    iStk[sp++] = { x0, y0 };
    while (sp) {
        const ICell c = iStk[--sp];
        ISector* s = iGet(c.x >> 3, c.y >> 3);
        if (!s || s->state == IS_LOCKED) continue;
        const int b = iBit(c.x, c.y);
        const uint64_t bit = 1ull << b;
        if ((s->open | s->flag) & bit) continue;
        if ((iMines(s->sx, s->sy) >> b) & 1) continue;
        s->open |= bit;
        ++cnt;
        iLogCell(c.x, c.y);
        if (!s->mark && iGrowArr(iTouch, iTouchCap, nt + 1)) { s->mark = 1; iTouch[nt++] = { s->sx, s->sy }; }
        if (cnt > 250000) break;
        if (iAdj(c.x, c.y)) continue;
        if (!iGrowArr(iStk, iStkCap, sp + 8)) break;
        for (int dy = -1; dy <= 1; ++dy)
            for (int dx = -1; dx <= 1; ++dx)
                if (dx || dy) iStk[sp++] = { c.x + dx, c.y + dy };
    }
    for (int k = 0; k < nt; ++k) if (ISector* s = iFind(iTouch[k].x, iTouch[k].y)) s->mark = 0;
    if (nt) {
        ICell* snap = (ICell*)HeapAlloc(GetProcessHeap(), 0, sizeof(ICell) * (size_t)nt);
        if (snap) {
            __builtin_memcpy(snap, iTouch, sizeof(ICell) * (size_t)nt);
            for (int k = 0; k < nt; ++k) iCheckSolved(snap[k].x, snap[k].y);
            HeapFree(GetProcessHeap(), 0, snap);
        }
    }
    return cnt;
}

static void iLock(int32_t x, int32_t y) {
    ISector* s = iGet(x >> 3, y >> 3);
    if (!s) return;
    if (s->state == IS_LOCKED) return;
    const int b = iBit(x, y);
    s->open |= 1ull << b;
    s->flag &= ~(1ull << b);
    s->state = IS_LOCKED;
    s->boom = (int8_t)b;
    ++iBooms;
    iEvent(IE_LOCKED, x >> 3, y >> 3);
}

static void iStartParry(int32_t x, int32_t y) {
    state = PARRY;
    parryCell = 0;
    parryAt = nowMs();
    parryHit = false;
    parryLockUntil = 0;
    rollParry();
    iFxX = x;
    iFxY = y;
    events |= EV_PARRY_START;
}
static void iHitMine(int32_t x, int32_t y, bool allowParry) {
    if (allowParry && state == PLAYING && infParries > 0) { iStartParry(x, y); return; }
    iLock(x, y);
}

static bool iOpenAt(const ISector* s, int b) { return s && ((s->open >> b) & 1); }

static void iChord(int32_t x, int32_t y) {
    const ISector* s = iFind(x >> 3, y >> 3);
    if (!iOpenAt(s, iBit(x, y)) || iMineAt(x, y)) return;
    const int a = iAdj(x, y);
    if (!a) return;
    int f = 0;
    for (int dy = -1; dy <= 1; ++dy)
        for (int dx = -1; dx <= 1; ++dx) {
            if (!dx && !dy) continue;
            const int32_t nx = x + dx, ny = y + dy;
            const ISector* n = iFind(nx >> 3, ny >> 3);
            const int nb = iBit(nx, ny);
            if (n && (((n->flag >> nb) & 1) || (iOpenAt(n, nb) && iMineAt(nx, ny)))) ++f;
        }
    if (f != a) return;
    int32_t hx[8], hy[8];
    int nh = 0;
    for (int dy = -1; dy <= 1; ++dy)
        for (int dx = -1; dx <= 1; ++dx) {
            if (!dx && !dy) continue;
            const int32_t nx = x + dx, ny = y + dy;
            const ISector* n = iFind(nx >> 3, ny >> 3);
            const int nb = iBit(nx, ny);
            if (n && (n->state == IS_LOCKED || (((n->open | n->flag) >> nb) & 1))) continue;
            if (iMineAt(nx, ny)) { hx[nh] = nx; hy[nh] = ny; ++nh; }
            else iFlood(nx, ny);
        }
    for (int k = 0; k < nh; ++k) iHitMine(hx[k], hy[k], nh == 1);
}

static int iLeft(int32_t x, int32_t y) {
    if (state != PLAYING) return 0;
    if (!iStarted) { iStarted = true; iSafeX = x; iSafeY = y; iCacheClear(); }
    const ISector* s = iFind(x >> 3, y >> 3);
    if (s && s->state == IS_LOCKED) return -1;
    const int b = iBit(x, y);
    if (s && ((s->open >> b) & 1)) { iChord(x, y); return 1; }
    if (s && ((s->flag >> b) & 1)) return 0;
    if (iMineAt(x, y)) { iHitMine(x, y, true); return 1; }
    iFlood(x, y);
    return 1;
}
static int iRight(int32_t x, int32_t y) {
    if (state != PLAYING) return 0;
    ISector* s = iFind(x >> 3, y >> 3);
    const int b = iBit(x, y);
    if (s && s->state == IS_LOCKED) return -1;
    if (s && ((s->open >> b) & 1)) { iChord(x, y); return 1; }
    if (s && s->state == IS_SOLVED) return 0;
    s = iGet(x >> 3, y >> 3);
    if (!s) return 0;
    s->flag ^= 1ull << b;
    events |= EV_FLAG;
    if (!((s->flag >> b) & 1) && !iMineAt(x, y) && iOpenZeroNear(x, y)) iFlood(x, y);
    return 1;
}

static void infBlast() {
    const int32_t x = iFxX, y = iFxY;
    state = PLAYING;
    parryCell = -1;
    parryHit = false;
    lastParryCell = 0;
    ISector* s = iGet(x >> 3, y >> 3);
    if (!s) return;
    const uint64_t bit = 1ull << iBit(x, y);
    s->defused |= bit;
    s->flag &= ~bit;
    s->open &= ~bit;
    ++iParried;
    iEvent(IE_PARRY, x >> 3, y >> 3);
    iFlood(x, y);
    for (int dy = -1; dy <= 1; ++dy)
        for (int dx = -1; dx <= 1; ++dx) {
            if (!dx && !dy) continue;
            const int32_t nx = x + dx, ny = y + dy;
            ISector* n = iGet(nx >> 3, ny >> 3);
            if (!n || n->state == IS_LOCKED) continue;
            const int nb = iBit(nx, ny);
            const uint64_t nbit = 1ull << nb;
            if (iMineAt(nx, ny)) {
                if (!(n->open & nbit)) n->flag |= nbit;
                continue;
            }
            n->flag &= ~nbit;
            iFlood(nx, ny);
        }
    iRefeed(x - 2, y - 2, x + 2, y + 2);
    for (int dy = -1; dy <= 1; ++dy)
        for (int dx = -1; dx <= 1; ++dx) iCheckSolved((x >> 3) + dx, (y >> 3) + dy);
    events |= EV_PARRY_OK;
}
static void infParryFail() {
    state = PLAYING;
    parryCell = -1;
    parryHit = false;
    iLock(iFxX, iFxY);
}

static void iClear() {
    if (iTab) HeapFree(GetProcessHeap(), 0, iTab);
    iTab = nullptr;
    iCap = iCount = 0;
    iCacheClear();
    iStarted = false;
    iSafeX = iSafeY = 0;
    iSolved = iBooms = iParried = iUnlocked = 0;
    iCamX = iCamY = 0.5f;
    iZoom = 28;
    iEvN = 0;
}
static void iNewWorld(uint64_t seed) {
    iClear();
    iSeed = seed | 1;
}

static int iSaveSize() { return 80 + iCount * 42; }
static int iSave(uint8_t* buf, int cap) {
    int p = 0;
    auto put = [&](const void* v, int n) { if (p + n <= cap) __builtin_memcpy(buf + p, v, (size_t)n); p += n; };
    const uint32_t magic = 0x32494D46u, ver = 1;
    const uint8_t st = iStarted;
    const uint32_t cnt = (uint32_t)iCount;
    put(&magic, 4); put(&ver, 4); put(&iSeed, 8); put(&st, 1); put(&iSafeX, 4); put(&iSafeY, 4);
    put(&iCamX, 4); put(&iCamY, 4); put(&iZoom, 4);
    put(&iSolved, 4); put(&iBooms, 4); put(&iParried, 4); put(&iUnlocked, 4); put(&cnt, 4);
    for (int k = 0; k < iCap; ++k) {
        const ISector& s = iTab[k];
        if (!s.used) continue;
        put(&s.sx, 4); put(&s.sy, 4); put(&s.open, 8); put(&s.flag, 8); put(&s.defused, 8); put(&s.state, 1); put(&s.boom, 1);
    }
    return p <= cap ? p : -1;
}
static bool iLoad(const uint8_t* buf, int n) {
    int p = 0;
    auto get = [&](void* v, int k) { if (p + k > n) { p = n + 1; return false; } __builtin_memcpy(v, buf + p, (size_t)k); p += k; return true; };
    uint32_t magic = 0, ver = 0, cnt = 0;
    uint64_t seed = 0;
    uint8_t st = 0;
    if (!get(&magic, 4) || magic != 0x32494D46u || !get(&ver, 4) || ver != 1 || !get(&seed, 8)) return false;
    iNewWorld(seed);
    get(&st, 1); get(&iSafeX, 4); get(&iSafeY, 4);
    get(&iCamX, 4); get(&iCamY, 4); get(&iZoom, 4);
    get(&iSolved, 4); get(&iBooms, 4); get(&iParried, 4); get(&iUnlocked, 4);
    if (!get(&cnt, 4)) { iNewWorld(seed); return false; }
    iStarted = st != 0;
    iCacheClear();
    for (uint32_t k = 0; k < cnt; ++k) {
        int32_t sx, sy;
        uint64_t op, fl, df;
        uint8_t state2;
        int8_t boom;
        if (!get(&sx, 4) || !get(&sy, 4) || !get(&op, 8) || !get(&fl, 8) || !get(&df, 8) || !get(&state2, 1) || !get(&boom, 1)) break;
        ISector* s = iGet(sx, sy);
        if (!s) break;
        s->open = op; s->flag = fl; s->defused = df;
        s->state = state2 <= IS_LOCKED ? state2 : (uint8_t)IS_ACTIVE;
        s->boom = boom;
    }
    if (!(iZoom >= 2 && iZoom <= 96)) iZoom = 28;
    if (!(iCamX > -1e8f && iCamX < 1e8f)) iCamX = 0.5f;
    if (!(iCamY > -1e8f && iCamY < 1e8f)) iCamY = 0.5f;
    iEvN = 0;
    return true;
}
