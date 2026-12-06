#pragma once

enum { MINW = 5, MINH = 5, MAXW = 100, MAXH = 60, MAXN = MAXW * MAXH };
enum : uint8_t { HIDDEN = 0, OPEN = 1, FLAG = 2 };
enum GameState { READY, PLAYING, PARRY, WON, LOST };
enum Mode { CLASSIC, PARRYMODE, RUSH, ULTRAKILL, ENDLESS, NMODES };
enum LossReason { LR_MINE, LR_PARRY, LR_TIME };
enum { EV_FLAG = 1, EV_PARRY_START = 2, EV_PARRY_OK = 4, EV_ESCAPE = 8, EV_PARRY_HIT = 16, EV_PARRY_WHIFF = 32 };
enum { PARRY_GRACE = 70, PARRY_LOCK = 380, PARRY_STOP = 90, PARRY_BACK = 400, ULTRA_REGEN = 1000 };

struct Level { int w, h, m; const wchar_t* name; const wchar_t* en; };
static const Level LEVELS[3] = {
    { 9,  9, 10, L"Легко", L"Easy" },
    {16, 16, 40, L"Середньо", L"Medium" },
    {30, 16, 99, L"Складно", L"Hard" },
};
static const wchar_t* MODE_NAMES_[2][NMODES] = {
    {L"Класика", L"Парирування", L"Втеча", L"Ultrakill", L"Нескінченний"},
    {L"Classic", L"Parry", L"Escape", L"Ultrakill", L"Endless"},
};
#define MODE_NAMES (MODE_NAMES_[langEn])

static int W, H, M, N, M0;
static uint8_t mine[MAXN], adj[MAXN], cell[MAXN];
static int stk[MAXN], pool[MAXN];
static int opened, flags;
static GameState state = READY;
static Mode mode = CLASSIC;
static LARGE_INTEGER qpf, t0;
static int64_t finalMs;
static uint64_t rng;
static int bbbv, clicksL, clicksR, clicksC;
static int parryLeft, parryCell = -1, parryUsed, boomCell = -1, lastParryCell = -1, parryDur, parryWin, parryStyle;
static int64_t parryAt, parryHitAt, parryLockUntil, parryReadyAt;
static bool parryHit;
static LossReason lossReason;
static bool escape;
static int64_t escAt, escLimit;
static unsigned events;
static int infParries;
static void infParryFail();
static void infBlast();

static inline uint64_t rnd() {
    uint64_t z = (rng += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}
static inline int rndBelow(int n) { return (int)(((rnd() >> 32) * (uint64_t)n) >> 32); }

template <class F> static inline void eachNeighbor(int i, F f) {
    const int x = i % W, y = i / W;
    const int xa = x > 0 ? x - 1 : 0, xb = x < W - 1 ? x + 1 : x;
    const int ya = y > 0 ? y - 1 : 0, yb = y < H - 1 ? y + 1 : y;
    for (int yy = ya; yy <= yb; ++yy)
        for (int xx = xa; xx <= xb; ++xx) {
            const int j = yy * W + xx;
            if (j != i) f(j);
        }
}

static int64_t nowMs() {
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return (t.QuadPart - t0.QuadPart) * 1000 / qpf.QuadPart;
}
static void setBoard(int w, int h, int m) { W = w; H = h; N = w * h; M = M0 = imin(m, N - 1); }
static int parryCharges() { return imin(3, 1 + M / 50); }
static bool parryMode() { return mode == PARRYMODE || mode == ULTRAKILL; }
static bool parryReady() { return mode == ULTRAKILL ? nowMs() >= parryReadyAt : parryLeft > 0; }

static void resetBoard() {
    __builtin_memset(mine, 0, N); __builtin_memset(adj, 0, N); __builtin_memset(cell, 0, N);
    M = M0; opened = flags = 0; state = READY; finalMs = 0;
    bbbv = clicksL = clicksR = clicksC = 0;
    parryLeft = mode == PARRYMODE ? parryCharges() : 0;
    parryCell = boomCell = -1; parryUsed = 0; parryHit = false; parryReadyAt = 0;
    escape = false; escLimit = 0; events = 0; lossReason = LR_MINE;
}

static int calc3bv(bool hiddenOnly) {
    static uint8_t seen[MAXN];
    static int st[MAXN];
    __builtin_memset(seen, 0, N);
    int r = 0;
    for (int i = 0; i < N; ++i) {
        if (mine[i] || adj[i] || seen[i]) continue;
        bool any = false;
        int sp = 0;
        st[sp++] = i; seen[i] = 1;
        while (sp) {
            const int c = st[--sp];
            if (cell[c] != OPEN) any = true;
            eachNeighbor(c, [&](int j) {
                if (seen[j] || mine[j]) return;
                seen[j] = 1;
                if (!adj[j]) st[sp++] = j;
                else if (cell[j] != OPEN) any = true;
            });
        }
        r += !hiddenOnly || any;
    }
    for (int i = 0; i < N; ++i)
        if (!mine[i] && !seen[i] && (!hiddenOnly || cell[i] != OPEN)) ++r;
    return r;
}

static void placeMines(int safe) {
    static uint8_t ex[MAXN];
    __builtin_memset(ex, 0, N);
    ex[safe] = 1;
    int exN = 1;
    eachNeighbor(safe, [&](int j) { ex[j] = 1; ++exN; });
    if (N - exN < M) { __builtin_memset(ex, 0, N); ex[safe] = 1; }
    int cnt = 0;
    for (int i = 0; i < N; ++i) if (!ex[i]) pool[cnt++] = i;
    for (int k = 0; k < M; ++k) {
        const int r = k + rndBelow(cnt - k);
        const int t = pool[k]; pool[k] = pool[r]; pool[r] = t;
        mine[pool[k]] = 1;
    }
    for (int k = 0; k < M; ++k) eachNeighbor(pool[k], [&](int j) { ++adj[j]; });
    bbbv = calc3bv(false);
}

static bool openCell(int i) {
    if (cell[i] != HIDDEN) return false;
    cell[i] = OPEN;
    if (mine[i]) return true;
    ++opened;
    if (adj[i]) return false;
    int sp = 0;
    stk[sp++] = i;
    while (sp) {
        const int c = stk[--sp];
        eachNeighbor(c, [&](int j) {
            if (cell[j] == HIDDEN) {
                cell[j] = OPEN; ++opened;
                if (!adj[j]) stk[sp++] = j;
            }
        });
    }
    return false;
}

static void finish(GameState s) {
    finalMs = nowMs();
    state = s;
    if (s == WON) {
        for (int i = 0; i < N; ++i) if (mine[i]) cell[i] = FLAG;
        flags = M;
    }
}

static int64_t escLeft() { return escLimit - (nowMs() - escAt); }

static void rollParry() {
    const bool u = mode == ULTRAKILL;
    parryDur = u ? 640 + rndBelow(241) : 820 + rndBelow(321);
    parryWin = iclamp(parryDur / 5, u ? 125 : 160, u ? 180 : 230);
    parryStyle = rndBelow(3);
}

static void afterOpen(int booms, int bc) {
    if (booms) {
        if (parryMode() && booms == 1 && state == PLAYING && parryReady()) {
            state = PARRY; parryCell = bc; parryAt = nowMs(); parryHit = false; parryLockUntil = 0;
            rollParry();
            events |= EV_PARRY_START;
            return;
        }
        boomCell = bc; lossReason = LR_MINE;
        finish(LOST);
        return;
    }
    if (opened == N - M) { finish(WON); return; }
    if (mode == RUSH && !escape && state == PLAYING && opened * 2 >= N - M) {
        escape = true;
        escAt = nowMs();
        escLimit = 8000 + (int64_t)calc3bv(true) * 1200;
        events |= EV_ESCAPE;
    }
}

static void chord(int i) {
    if (state != PLAYING || cell[i] != OPEN || mine[i] || !adj[i]) return;
    int f = 0;
    eachNeighbor(i, [&](int j) { f += cell[j] == FLAG; });
    if (f != adj[i]) return;
    int booms = 0, bc = -1;
    eachNeighbor(i, [&](int j) { if (openCell(j)) { ++booms; bc = j; } });
    afterOpen(booms, bc);
}

static void leftClick(int i) {
    if (state != READY && state != PLAYING) return;
    ++clicksL;
    if (cell[i] == OPEN) { chord(i); return; }
    if (cell[i] == FLAG) return;
    if (state == READY) { placeMines(i); QueryPerformanceCounter(&t0); state = PLAYING; }
    const bool b = openCell(i);
    afterOpen(b, i);
}

static int64_t parryImpact() { return parryAt + parryDur; }

static int tryParry() {
    if (state != PARRY || parryHit) return 0;
    const int64_t t = nowMs();
    if (t < parryLockUntil) return 0;
    if (parryImpact() - t > parryWin) {
        parryLockUntil = t + PARRY_LOCK;
        events |= EV_PARRY_WHIFF;
        return 1;
    }
    parryHit = true; parryHitAt = t;
    ++parryUsed;
    if (mode == PARRYMODE) --parryLeft;
    if (mode == ENDLESS && infParries > 0) --infParries;
    events |= EV_PARRY_HIT;
    return 2;
}

static void blastParry() {
    const int p = parryCell;
    mine[p] = 0; --M;
    eachNeighbor(p, [&](int j) { --adj[j]; });
    cell[p] = HIDDEN;
    lastParryCell = p; parryCell = -1; parryHit = false;
    state = PLAYING;
    if (mode == ULTRAKILL) parryReadyAt = nowMs() + ULTRA_REGEN;
    openCell(p);
    eachNeighbor(p, [&](int j) {
        if (mine[j]) { if (cell[j] == HIDDEN) { cell[j] = FLAG; ++flags; } return; }
        if (cell[j] == FLAG) { cell[j] = HIDDEN; --flags; }
        openCell(j);
    });
    eachNeighbor(p, [&](int j) {
        if (cell[j] == OPEN && !mine[j] && !adj[j]) eachNeighbor(j, [&](int k) { if (cell[k] == HIDDEN) openCell(k); });
    });
    bbbv = calc3bv(false);
    events |= EV_PARRY_OK;
    afterOpen(0, -1);
}

static void rightClick(int i) {
    if (state == PARRY) { tryParry(); return; }
    if (state != READY && state != PLAYING) return;
    ++clicksR;
    if (cell[i] == OPEN) { chord(i); return; }
    if (cell[i] == FLAG) { cell[i] = HIDDEN; --flags; }
    else { cell[i] = FLAG; ++flags; }
    events |= EV_FLAG;
}

static void chordClick(int i) {
    if (state == PARRY) { tryParry(); return; }
    if (state != PLAYING) return;
    ++clicksC;
    chord(i);
}

static bool checkTimeouts() {
    if (state == PARRY && !parryHit && nowMs() > parryImpact() + PARRY_GRACE) {
        if (mode == ENDLESS) { infParryFail(); return false; }
        boomCell = parryCell; parryCell = -1; lossReason = LR_PARRY;
        finish(LOST);
        return true;
    }
    if (state == PARRY && parryHit && nowMs() >= parryHitAt + PARRY_BACK) {
        if (mode == ENDLESS) { infBlast(); return false; }
        blastParry();
        return state == WON;
    }
    if (state == PLAYING && escape && escLeft() <= 0) {
        lossReason = LR_TIME;
        finish(LOST);
        return true;
    }
    return false;
}
