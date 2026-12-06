#pragma once
static int fails;
#define CHECK(c) do { if (!(c)) { if (fails++ < 20) printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static void verifyBoard() {
    int mc = 0, op = 0, fl = 0;
    for (int i = 0; i < N; ++i) {
        mc += mine[i];
        int a = 0;
        eachNeighbor(i, [&](int j) { a += mine[j]; });
        CHECK(a == adj[i]);
        if (cell[i] == FLAG) ++fl;
        if (cell[i] == OPEN && !mine[i]) {
            ++op;
            if (!adj[i]) eachNeighbor(i, [&](int j) { CHECK(cell[j] != HIDDEN); });
        }
    }
    CHECK(mc == M); CHECK(op == opened); CHECK(fl == flags);
}

static double usSince(LARGE_INTEGER a) {
    LARGE_INTEGER b;
    QueryPerformanceCounter(&b);
    return (double)(b.QuadPart - a.QuadPart) * 1e6 / (double)qpf.QuadPart;
}

static int sim3bv() {
    static uint8_t save[MAXN];
    for (int i = 0; i < N; ++i) save[i] = cell[i];
    const int op = opened;
    for (int i = 0; i < N; ++i) cell[i] = HIDDEN;
    int clicks = 0;
    for (int i = 0; i < N; ++i) if (!mine[i] && !adj[i] && cell[i] == HIDDEN) { openCell(i); ++clicks; }
    for (int i = 0; i < N; ++i) if (!mine[i] && cell[i] == HIDDEN) { openCell(i); ++clicks; }
    for (int i = 0; i < N; ++i) cell[i] = save[i];
    opened = op;
    return clicks;
}

static void randomBoard(int g) {
    const int w = MINW + rndBelow(MAXW - MINW + 1), h = MINH + rndBelow(MAXH - MINH + 1);
    const int m = (g & 3) == 0 ? w * h - 1 - rndBelow(10) : 1 + rndBelow(w * h - 1);
    setBoard(w, h, m);
}

static void testClassic() {
    mode = CLASSIC;
    for (int l = 0; l < 4; ++l)
        for (int g = 0; g < (l < 3 ? 20000 : 5000); ++g) {
            if (l < 3) setBoard(LEVELS[l].w, LEVELS[l].h, LEVELS[l].m); else randomBoard(g);
            resetBoard();
            const int first = rndBelow(N);
            leftClick(first);
            CHECK(state == PLAYING || state == WON);
            CHECK(!mine[first]);
            int exN = 1;
            eachNeighbor(first, [&](int) { ++exN; });
            if (N - exN >= M) { CHECK(adj[first] == 0); eachNeighbor(first, [&](int j) { CHECK(!mine[j]); }); }
            CHECK(bbbv == sim3bv());
            verifyBoard();
            int guard = 0;
            while (state == PLAYING && guard++ < 10000000) {
                const int i = rndBelow(N);
                if (cell[i] == HIDDEN && !mine[i]) leftClick(i);
                else if (cell[i] == OPEN && adj[i] && (g & 1)) {
                    eachNeighbor(i, [&](int j) { if (mine[j] && cell[j] == HIDDEN) rightClick(j); });
                    chordClick(i);
                }
            }
            CHECK(state == WON); CHECK(flags == M); CHECK(opened == N - M);
            verifyBoard();
            leftClick(rndBelow(N));
            CHECK(state == WON);
        }
    for (int g = 0; g < 20000; ++g) {
        setBoard(30, 16, 99); resetBoard();
        leftClick(rndBelow(N));
        int m;
        do m = rndBelow(N); while (!mine[m]);
        rightClick(m); leftClick(m); CHECK(state == PLAYING);
        rightClick(m); leftClick(m); CHECK(state == LOST); CHECK(boomCell == m);
        const int o = opened, f = flags;
        leftClick(rndBelow(N)); rightClick(rndBelow(N));
        CHECK(state == LOST && opened == o && flags == f);
    }
    int wrongChords = 0;
    for (int g = 0; g < 20000; ++g) {
        setBoard(16, 16, 40); resetBoard();
        leftClick(rndBelow(N));
        if (state != PLAYING) continue;
        for (int i = 0; i < N; ++i) {
            if (cell[i] != OPEN || !adj[i]) continue;
            int hm = 0, hs = 0;
            eachNeighbor(i, [&](int j) { if (cell[j] == HIDDEN) { if (mine[j]) ++hm; else ++hs; } });
            if (hm >= 1 && hs >= adj[i]) {
                int need = adj[i];
                eachNeighbor(i, [&](int j) { if (need && cell[j] == HIDDEN && !mine[j]) { rightClick(j); --need; } });
                chordClick(i);
                CHECK(state == LOST);
                ++wrongChords;
                break;
            }
        }
    }
    CHECK(wrongChords > 1000);
}

static void testParryMode(Mode md) {
    mode = md;
    int parries = 0, wins = 0, whiffs = 0, cools = 0;
    for (int g = 0; g < 12000; ++g) {
        if (g % 3 == 0) setBoard(30, 16, 99); else if (g % 3 == 1) setBoard(9, 9, 10); else randomBoard(g);
        resetBoard();
        const int m0 = M;
        if (md == PARRYMODE) CHECK(parryLeft == parryCharges());
        leftClick(rndBelow(N));
        int guard = 0;
        while ((state == PLAYING || state == PARRY) && guard++ < 1000000) {
            if (state == PARRY) {
                CHECK(cell[parryCell] == OPEN && mine[parryCell] && !parryHit);
                CHECK(parryWin > 0 && parryDur > parryWin);
                if ((g & 7) == 7) { parryAt -= 100000; CHECK(checkTimeouts()); CHECK(state == LOST && lossReason == LR_PARRY); break; }
                const int left = parryLeft, p = parryCell, mBefore = M, used = parryUsed;
                if ((g & 3) == 1) {
                    parryAt = nowMs() + 5000;
                    events = 0;
                    CHECK(tryParry() == 1);
                    CHECK(events & EV_PARRY_WHIFF);
                    CHECK(state == PARRY && !parryHit);
                    CHECK(tryParry() == 0);
                    parryLockUntil = 0;
                    ++whiffs;
                }
                parryAt = nowMs() - parryDur + parryWin / 2;
                events = 0;
                rightClick(rndBelow(N));
                CHECK(state == PARRY && parryHit);
                CHECK(events & EV_PARRY_HIT);
                CHECK(parryUsed == used + 1);
                CHECK(!checkTimeouts() && state == PARRY);
                parryHitAt -= PARRY_BACK;
                events = 0;
                const bool won = checkTimeouts();
                CHECK(won == (state == WON));
                CHECK(state == PLAYING || state == WON);
                CHECK(M == mBefore - 1);
                if (md == PARRYMODE) CHECK(parryLeft == left - 1);
                CHECK(!mine[p] && cell[p] == OPEN);
                eachNeighbor(p, [&](int j) { CHECK(mine[j] ? cell[j] == FLAG : cell[j] == OPEN); });
                CHECK(events & EV_PARRY_OK);
                CHECK(lastParryCell == p);
                if (state == PLAYING) { CHECK(bbbv == sim3bv()); verifyBoard(); }
                ++parries;
                if (md == ULTRAKILL && state == PLAYING) {
                    CHECK(!parryReady());
                    if ((g & 15) == 3) {
                        int mi = -1;
                        for (int i = 0; i < N; ++i) if (mine[i] && cell[i] == HIDDEN) { mi = i; break; }
                        if (mi >= 0) { leftClick(mi); CHECK(state == LOST && lossReason == LR_MINE); ++cools; break; }
                    }
                    parryReadyAt = 0;
                }
                continue;
            }
            const int i = rndBelow(N);
            if (cell[i] != HIDDEN) continue;
            if (mine[i] && !parryReady()) continue;
            leftClick(i);
            if (state == PLAYING) verifyBoard();
        }
        if (state == WON) { ++wins; CHECK(flags == M && opened == N - M); }
        if (state == LOST) CHECK(boomCell >= 0 && mine[boomCell]);
        resetBoard();
        CHECK(M == m0);
    }
    CHECK(parries > 5000);
    CHECK(wins > 500);
    CHECK(whiffs > 1000);
    if (md == ULTRAKILL) CHECK(cools > 50);
    printf("%s: %d parries, %d whiffs, %d cooldown deaths, %d wins\n", md == ULTRAKILL ? "ultrakill" : "parry", parries, whiffs, cools, wins);
}
static void testParry() {
    testParryMode(PARRYMODE);
    testParryMode(ULTRAKILL);
}

static void testRush() {
    mode = RUSH;
    int esc = 0, timeouts = 0;
    for (int g = 0; g < 5000; ++g) {
        setBoard(16, 16, 40); resetBoard();
        leftClick(rndBelow(N));
        while (state == PLAYING) {
            const int i = rndBelow(N);
            if (cell[i] == HIDDEN && !mine[i]) leftClick(i);
            if (escape && state == PLAYING && (g & 1)) {
                CHECK(escLimit >= 8000);
                CHECK(opened * 2 >= N - M);
                escAt -= escLimit + 1;
                CHECK(checkTimeouts());
                CHECK(state == LOST && lossReason == LR_TIME);
                ++timeouts;
            }
        }
        esc += escape;
    }
    CHECK(esc > 4000);
    CHECK(timeouts > 1500);
    mode = CLASSIC;
}

static void testSolver() {
    mode = CLASSIC;
    int checked = 0, exactCells = 0;
    for (int g = 0; g < 4000; ++g) {
        const int w = 5 + rndBelow(3), h = 5;
        setBoard(w, h, 3 + rndBelow(5));
        resetBoard();
        leftClick(rndBelow(N));
        for (int k = rndBelow(3); k > 0 && state == PLAYING; --k) {
            int i; do i = rndBelow(N); while (cell[i] != HIDDEN || mine[i]);
            leftClick(i);
        }
        if (state != PLAYING) continue;
        if (g & 1) for (int i = 0; i < N; ++i) if (cell[i] == HIDDEN && rndBelow(4) == 0) rightClick(i);
        static int U[MAXN];
        int u = 0;
        for (int i = 0; i < N; ++i) if (cell[i] != OPEN) U[u++] = i;
        if (u > 24) continue;
        static int pos[MAXN];
        for (int i = 0; i < N; ++i) pos[i] = -1;
        for (int k = 0; k < u; ++k) pos[U[k]] = k;
        uint32_t nb[MAXN]; int need[MAXN]; int nc = 0;
        for (int i = 0; i < N; ++i) if (cell[i] == OPEN) {
            uint32_t m = 0;
            eachNeighbor(i, [&](int j) { if (pos[j] >= 0) m |= 1u << pos[j]; });
            nb[nc] = m; need[nc++] = adj[i];
        }
        double cnt[32] = {}, total = 0;
        if (M > u) continue;
        uint32_t mask = (M == 0) ? 0 : ((1u << M) - 1);
        const uint64_t limit = 1ull << u;
        while (mask < limit) {
            bool ok = true;
            for (int k = 0; k < nc && ok; ++k) ok = __builtin_popcount(mask & nb[k]) == need[k];
            if (ok) { total += 1; for (int k = 0; k < u; ++k) if (mask >> k & 1) cnt[k] += 1; }
            if (!mask) break;
            const uint32_t t = mask | (mask - 1);
            mask = (t + 1) | (((~t & -~t) - 1) >> (__builtin_ctz(mask) + 1));
        }
        CHECK(total > 0);
        const int r = solveProbs(1000);
        CHECK(r == 1);
        for (int k = 0; k < u; ++k) {
            const double e = cnt[k] / total, d = probD[U[k]];
            const double diff = e > d ? e - d : d - e;
            CHECK(diff < 1e-9);
            if (diff >= 1e-9 && fails < 25) printf("  cell %d expected %.6f got %.6f\n", U[k], e, d);
            if (e == 0) { CHECK(probP[U[k]] == 0); ++exactCells; }
            if (e == 1) { CHECK(probP[U[k]] == 100); ++exactCells; }
            if (e > 0 && e < 1) CHECK(probP[U[k]] > 0 && probP[U[k]] < 100);
        }
        ++checked;
    }
    CHECK(checked > 1000);
    printf("solver brute-force: %d positions, %d certain cells\n", checked, exactCells);

    double worst = 0, sum = 0;
    int runs = 0, approx = 0;
    for (int g = 0; g < 600; ++g) {
        if (g % 3 == 0) setBoard(30, 16, 99); else if (g % 3 == 1) setBoard(16, 16, 40); else setBoard(100, 60, 1200);
        resetBoard();
        leftClick(rndBelow(N));
        for (int k = rndBelow(40); k > 0 && state == PLAYING; --k) {
            int i; do i = rndBelow(N); while (cell[i] != HIDDEN || mine[i]);
            leftClick(i);
        }
        if (state != PLAYING) continue;
        LARGE_INTEGER a; QueryPerformanceCounter(&a);
        const int r = solveProbs(40);
        const double us = usSince(a);
        worst = us > worst ? us : worst; sum += us; ++runs;
        if (r == 2) { ++approx; continue; }
        for (int i = 0; i < N; ++i) {
            if (cell[i] == OPEN) continue;
            if (probP[i] == 0) CHECK(!mine[i]);
            if (probP[i] == 100) CHECK(mine[i]);
        }
    }
    printf("solver on real boards: %d runs, avg %.0f us, worst %.0f us, approx %d\n", runs, sum / runs, worst, approx);
}

static void iVerify() {
    int solved = 0;
    for (int k = 0; k < iCap; ++k) {
        const ISector& s = iTab[k];
        if (!s.used) continue;
        const uint64_t m = iMines(s.sx, s.sy);
        CHECK(!(s.open & s.flag));
        if (s.state == IS_SOLVED) { ++solved; CHECK((s.open | m) == ~0ull); CHECK(s.flag == m); CHECK(!(s.open & m)); }
        if (s.state == IS_LOCKED) { CHECK(s.boom >= 0 && ((m >> s.boom) & 1) && ((s.open >> s.boom) & 1)); CHECK(__builtin_popcountll(s.open & m) == 1); }
        else { CHECK(!(s.open & m)); CHECK(s.boom < 0); }
        for (int b = 0; b < 64; ++b) {
            if (!((s.open >> b) & 1) || ((m >> b) & 1)) continue;
            const int32_t x = s.sx * 8 + (b & 7), y = s.sy * 8 + (b >> 3);
            if (iAdj(x, y)) continue;
            for (int dy = -1; dy <= 1; ++dy)
                for (int dx = -1; dx <= 1; ++dx) {
                    if (!dx && !dy) continue;
                    const ISector* n = iFind((x + dx) >> 3, (y + dy) >> 3);
                    const int nb = iBit(x + dx, y + dy);
                    CHECK(n && (n->state == IS_LOCKED || (((n->open | n->flag) >> nb) & 1)));
                }
        }
    }
    CHECK(solved == iSolved);
}

static void testInfinite() {
    mode = ENDLESS;
    int parries = 0, fails2 = 0, locks = 0, unlocks = 0, solvedTotal = 0, chords = 0;
    static uint8_t buf[1 << 22];
    for (int w = 0; w < 400; ++w) {
        state = PLAYING;
        infParries = 0;
        iNewWorld(rnd());
        const int32_t ox = rndBelow(4000) - 2000, oy = rndBelow(4000) - 2000;
        CHECK(iLeft(ox, oy) == 1);
        CHECK(!iMineAt(ox, oy) && iAdj(ox, oy) == 0);
        for (int sx = -3; sx <= 3; ++sx)
            for (int sy = -3; sy <= 3; ++sy) {
                const int c = __builtin_popcountll(iGen((ox >> 3) + sx, (oy >> 3) + sy));
                CHECK(c == IMINES);
            }
        for (int step = 0; step < 2500; ++step) {
            const int32_t x = ox + rndBelow(97) - 48, y = oy + rndBelow(97) - 48;
            const int r = rndBelow(100);
            const ISector* s = iFind(x >> 3, y >> 3);
            const bool open = s && ((s->open >> iBit(x, y)) & 1);
            if (r < 70) {
                if (iMineAt(x, y) && rndBelow(25)) continue;
                if (iMineAt(x, y) && !open && (!s || s->state == IS_ACTIVE) && (w & 1)) infParries = 1;
                const int res = iLeft(x, y);
                if (res == -1) { CHECK(s && s->state == IS_LOCKED); if (rndBelow(2)) { iUnlock(x >> 3, y >> 3); ++unlocks; } }
            } else if (r < 88) {
                if (iMineAt(x, y) || rndBelow(12) == 0) iRight(x, y);
            } else if (r < 94) {
                if (open) { ++chords; iRight(x, y); }
            } else {
                const int32_t sx = x >> 3, sy = y >> 3;
                for (int b = 0; b < 64 && state == PLAYING; ++b) {
                    const ISector* q = iFind(sx, sy);
                    if (q && q->state != IS_ACTIVE) break;
                    const int32_t cx = sx * 8 + (b & 7), cy = sy * 8 + (b >> 3);
                    if (iMineAt(cx, cy)) continue;
                    if (q && ((q->open >> b) & 1)) continue;
                    if (q && ((q->flag >> b) & 1)) iRight(cx, cy);
                    q = iFind(sx, sy);
                    if (!q || !((q->open >> b) & 1)) iLeft(cx, cy);
                }
            }
            if (state == PARRY) {
                CHECK(iMineAt(iFxX, iFxY));
                const int32_t fx = iFxX, fy = iFxY;
                if (rndBelow(3)) {
                    parryAt = nowMs() - parryDur + parryWin / 2;
                    CHECK(tryParry() == 2);
                    CHECK(infParries == 0);
                    parryHitAt -= PARRY_BACK;
                    events = 0;
                    CHECK(!checkTimeouts());
                    CHECK(state == PLAYING && (events & EV_PARRY_OK));
                    CHECK(!iMineAt(fx, fy));
                    const ISector* ps = iFind(fx >> 3, fy >> 3);
                    CHECK(ps && ((ps->open >> iBit(fx, fy)) & 1));
                    for (int dy = -1; dy <= 1; ++dy)
                        for (int dx = -1; dx <= 1; ++dx) {
                            const ISector* n = iFind((fx + dx) >> 3, (fy + dy) >> 3);
                            if (!n || n->state == IS_LOCKED) continue;
                            const int nb = iBit(fx + dx, fy + dy);
                            if (iMineAt(fx + dx, fy + dy)) CHECK(((n->flag | n->open) >> nb) & 1);
                            else CHECK((n->open >> nb) & 1);
                        }
                    ++parries;
                } else {
                    parryAt -= 100000;
                    CHECK(!checkTimeouts());
                    CHECK(state == PLAYING);
                    const ISector* ps = iFind(fx >> 3, fy >> 3);
                    CHECK(ps && ps->state == IS_LOCKED);
                    ++fails2;
                }
                infParries = 0;
            }
        }
        iVerify();
        locks += iBooms;
        solvedTotal += iSolved;
        const int len = iSave(buf, sizeof buf);
        CHECK(len > 0 && len <= iSaveSize());
        static ISector snap[1 << 16];
        int ns = 0;
        for (int k = 0; k < iCap && ns < (1 << 16); ++k) if (iTab[k].used) snap[ns++] = iTab[k];
        const int solvedBefore = iSolved, cnt = iCount;
        const uint64_t seed = iSeed;
        CHECK(iLoad(buf, len));
        CHECK(iCount == cnt && iSolved == solvedBefore && iSeed == seed && iStarted);
        for (int k = 0; k < ns; ++k) {
            const ISector* s = iFind(snap[k].sx, snap[k].sy);
            CHECK(s && s->open == snap[k].open && s->flag == snap[k].flag && s->defused == snap[k].defused && s->state == snap[k].state && s->boom == snap[k].boom);
        }
        iVerify();
    }
    CHECK(parries > 300 && fails2 > 100 && locks > 1000 && unlocks > 300 && solvedTotal > 5000 && chords > 1000);
    printf("infinite: %d worlds, %d sectors solved, %d locks, %d unlocks, %d parries, %d parry fails\n", 400, solvedTotal, locks, unlocks, parries, fails2);
    LARGE_INTEGER a;
    QueryPerformanceCounter(&a);
    iNewWorld(99);
    state = PLAYING;
    for (int k = 0; k < 2000; ++k) { const int32_t x = rndBelow(400), y = rndBelow(400); if (!iMineAt(x, y)) iLeft(x, y); }
    printf("infinite: 2000 clicks over 400x400 in %.0f us, %d sectors\n", usSince(a), iCount);
    mode = CLASSIC;
}

int main() {
    QueryPerformanceFrequency(&qpf);
    rng = 0x1234567;
    testClassic();
    testParry();
    testRush();
    testSolver();
    testInfinite();
    mode = CLASSIC;
    LARGE_INTEGER a;
    const int B = 200000;
    QueryPerformanceCounter(&a);
    for (int k = 0; k < B; ++k) { setBoard(30, 16, 99); resetBoard(); leftClick(rndBelow(N)); }
    printf("Hard 30x16/99: new game + first click (mines + 3BV + flood fill): %.2f us\n", usSince(a) / B);
    QueryPerformanceCounter(&a);
    for (int k = 0; k < 20000; ++k) { setBoard(MAXW, MAXH, 1); resetBoard(); leftClick(0); }
    printf("Worst-case flood fill of %d cells: %.2f us\n", MAXN, usSince(a) / 20000);
    if (fails) printf("FAILED: %d checks\n", fails);
    else printf("OK: all checks passed\n");
    return fails != 0;
}
