#pragma once

static double probD[MAXN];
static uint8_t probP[MAXN];
static bool probApprox, probGeo;

static uint8_t* arBase;
static size_t arCommit, arUsed;
enum : size_t { AR_RESERVE = (size_t)512 << 20, AR_CHUNK = (size_t)1 << 20 };

static void* aalloc(size_t n) {
    n = (n + 15) & ~(size_t)15;
    if (!arBase) {
        arBase = (uint8_t*)VirtualAlloc(NULL, AR_RESERVE, MEM_RESERVE, PAGE_NOACCESS);
        if (!arBase) return NULL;
    }
    if (arUsed + n > AR_RESERVE) return NULL;
    if (arUsed + n > arCommit) {
        const size_t want = ((arUsed + n - arCommit) + AR_CHUNK - 1) / AR_CHUNK * AR_CHUNK;
        if (!VirtualAlloc(arBase + arCommit, want, MEM_COMMIT, PAGE_READWRITE)) return NULL;
        arCommit += want;
    }
    void* p = arBase + arUsed;
    arUsed += n;
    return p;
}
template <class T> static T* anew(size_t n) {
    T* p = (T*)aalloc(n * sizeof(T));
    if (p) __builtin_memset(p, 0, n * sizeof(T));
    return p;
}

struct SolveCtx { LARGE_INTEGER t0; int64_t budget; bool fail; };
static bool timeUp(SolveCtx& x) {
    if (x.fail) return true;
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    if (t.QuadPart - x.t0.QuadPart > x.budget) x.fail = true;
    return x.fail;
}
static void normalizeArr(double* p, size_t n) {
    double mx = 0;
    for (size_t i = 0; i < n; ++i) mx = dmax(mx, p[i]);
    if (mx > 0) for (size_t i = 0; i < n; ++i) p[i] /= mx;
}

struct Comp {
    int n, m;
    int *cells, *order, *need, *cOf, *cOfN, *mem, *memN, *first, *last;
    int **act, *actN, *S, *kLo, *Lw, **nx;
    double** F;
    int lo, hi;
    double *Wp, *h;
};

static bool compOrder(Comp& c) {
    int* pos = anew<int>(c.n);
    uint8_t* done = anew<uint8_t>(c.n);
    int* stamp = anew<int>(c.n);
    uint8_t* opened = anew<uint8_t>(c.m);
    int* unproc = anew<int>(c.m);
    int* cand = anew<int>(c.n);
    if (!pos || !done || !stamp || !opened || !unproc || !cand) return false;
    for (int j = 0; j < c.m; ++j) unproc[j] = c.memN[j];
    int nCand = 0, clock = 0;
    for (int step = 0; step < c.n; ++step) {
        int best = -1, bestScore = -1000000, bestK = -1;
        if (!nCand) {
            for (int v = 0; v < c.n; ++v) if (!done[v] && (best < 0 || c.cOfN[v] < c.cOfN[best])) best = v;
        } else {
            for (int k = 0; k < nCand; ++k) {
                const int v = cand[k];
                int closes = 0, act = 0, fresh = 0;
                for (int q = 0; q < c.cOfN[v]; ++q) {
                    const int j = c.cOf[v * 8 + q];
                    if (unproc[j] == 1) ++closes;
                    if (opened[j]) ++act; else ++fresh;
                }
                const int score = closes * 8 + act * 4 - fresh * 3;
                if (score > bestScore || (score == bestScore && stamp[v] > stamp[best])) { bestScore = score; best = v; bestK = k; }
            }
            cand[bestK] = cand[--nCand];
        }
        done[best] = 2;
        c.order[step] = best;
        pos[best] = step;
        ++clock;
        for (int q = 0; q < c.cOfN[best]; ++q) {
            const int j = c.cOf[best * 8 + q];
            --unproc[j];
            if (!opened[j]) {
                opened[j] = 1;
                for (int r = 0; r < c.memN[j]; ++r) {
                    const int u = c.mem[j * 8 + r];
                    if (!done[u]) { done[u] = 1; cand[nCand++] = u; }
                    if (done[u] == 1) stamp[u] = clock;
                }
            }
        }
    }
    for (int j = 0; j < c.m; ++j) {
        int a = c.n, b = -1;
        for (int r = 0; r < c.memN[j]; ++r) { const int p = pos[c.mem[j * 8 + r]]; a = imin(a, p); b = imax(b, p); }
        c.first[j] = a; c.last[j] = b;
    }
    return true;
}

typedef unsigned __int128 u128;
enum { DP_MAXACT = 32, DP_MAXSTATES = 1 << 17 };
static double dpRho;
static const size_t DP_MAXCELLS = (size_t)24 << 20;

static bool compForward(Comp& c, SolveCtx& x) {
    const int n = c.n;
    c.act = anew<int*>(n + 1); c.actN = anew<int>(n + 1);
    c.S = anew<int>(n + 1); c.kLo = anew<int>(n + 1); c.Lw = anew<int>(n + 1);
    c.F = anew<double*>(n + 1); c.nx = anew<int*>(n + 1);
    int* rem = anew<int>(c.m);
    int* slotA = anew<int>(c.m);
    u128** keys = anew<u128*>(n + 1);
    if (!c.act || !c.actN || !c.S || !c.kLo || !c.Lw || !c.F || !c.nx || !rem || !slotA || !keys) return false;
    for (int j = 0; j < c.m; ++j) rem[j] = c.memN[j];
    for (int t = 0; t <= n; ++t) {
        int cnt = 0;
        for (int j = 0; j < c.m; ++j) if (c.first[j] < t && c.last[j] >= t) ++cnt;
        if (cnt > DP_MAXACT) return false;
        c.act[t] = anew<int>(cnt + 1);
        if (!c.act[t]) return false;
        int k = 0;
        for (int j = 0; j < c.m; ++j) if (c.first[j] < t && c.last[j] >= t) c.act[t][k++] = j;
        c.actN[t] = cnt;
    }
    c.S[0] = 1; c.kLo[0] = 0; c.Lw[0] = 1;
    c.F[0] = anew<double>(1);
    keys[0] = anew<u128>(1);
    if (!c.F[0] || !keys[0]) return false;
    c.F[0][0] = 1;
    size_t total = 1;
    int fromA[DP_MAXACT], fromV[DP_MAXACT], vSlot[8], vNew[8];
    for (int t = 0; t < n; ++t) {
        if ((t & 7) == 0 && timeUp(x)) return false;
        const int v = c.order[t];
        const int a = c.actN[t], b = c.actN[t + 1];
        for (int k = 0; k < a; ++k) slotA[c.act[t][k]] = k;
        const int nv = c.cOfN[v];
        for (int q = 0; q < nv; ++q) {
            const int j = c.cOf[v * 8 + q];
            vSlot[q] = c.first[j] < t ? slotA[j] : -1;
        }
        for (int k = 0; k < b; ++k) {
            const int j = c.act[t + 1][k];
            fromA[k] = -1; fromV[k] = -1;
            for (int q = 0; q < nv; ++q) if (c.cOf[v * 8 + q] == j) fromV[k] = q;
            if (fromV[k] < 0) fromA[k] = slotA[j];
        }
        const int S0 = c.S[t];
        int cap = 16;
        while (cap < S0 * 4) cap <<= 1;
        int* table = (int*)aalloc((size_t)cap * sizeof(int));
        u128* nk = (u128*)aalloc((size_t)S0 * 2 * sizeof(u128));
        c.nx[t] = (int*)aalloc((size_t)S0 * 2 * sizeof(int));
        if (!table || !nk || !c.nx[t]) return false;
        for (int q = 0; q < cap; ++q) table[q] = -1;
        int S1 = 0;
        for (int s = 0; s < S0; ++s) {
            const u128 key = keys[t][s];
            for (int bit = 0; bit < 2; ++bit) {
                c.nx[t][s * 2 + bit] = -1;
                bool ok = true;
                for (int q = 0; q < nv && ok; ++q) {
                    const int j = c.cOf[v * 8 + q];
                    const int val = (vSlot[q] >= 0 ? (int)((key >> (4 * vSlot[q])) & 15) : 0) + bit;
                    if (val > c.need[j] || c.need[j] - val > rem[j] - 1) ok = false;
                    else if (c.last[j] == t && val != c.need[j]) ok = false;
                    vNew[q] = val;
                }
                if (!ok) continue;
                u128 k2 = 0;
                for (int k = 0; k < b; ++k) {
                    const u128 val = fromV[k] >= 0 ? (u128)vNew[fromV[k]] : (key >> (4 * fromA[k])) & 15;
                    k2 |= val << (4 * k);
                }
                const uint64_t hsh = ((uint64_t)k2 ^ (uint64_t)(k2 >> 64) * 0xC2B2AE3D27D4EB4Full) * 0x9E3779B97F4A7C15ull;
                int slot = (int)(hsh >> 40) & (cap - 1);
                while (table[slot] >= 0 && nk[table[slot]] != k2) slot = (slot + 1) & (cap - 1);
                if (table[slot] < 0) { table[slot] = S1; nk[S1++] = k2; }
                c.nx[t][s * 2 + bit] = table[slot];
            }
        }
        if (S1 > DP_MAXSTATES || S1 == 0) return false;
        keys[t + 1] = nk;
        const int L0 = c.Lw[t], lo0 = c.kLo[t];
        const int L1 = dpRho > 0 ? 1 : imin(lo0 + L0, M) - lo0 + 1;
        total += (size_t)S1 * L1;
        if (total > DP_MAXCELLS) return false;
        double* F1 = anew<double>((size_t)S1 * L1);
        if (!F1) return false;
        const double* F0 = c.F[t];
        for (int s = 0; s < S0; ++s)
            for (int bit = 0; bit < 2; ++bit) {
                const int idx = c.nx[t][s * 2 + bit];
                if (idx < 0) continue;
                const double* src = F0 + (size_t)s * L0;
                double* dst = F1 + (size_t)idx * L1;
                const int qn = imin(L0, L1 - bit);
                if (dpRho > 0) dst[0] += src[0] * (bit ? dpRho : 1.0);
                else for (int q = 0; q < qn; ++q) dst[q + bit] += src[q];
            }
        int qa = L1, qb = -1;
        for (int s = 0; s < S1; ++s)
            for (int q = 0; q < L1; ++q) if (F1[(size_t)s * L1 + q] != 0) { qa = imin(qa, q); qb = imax(qb, q); }
        if (qb < 0) return false;
        if (qa > 0 || qb < L1 - 1) {
            const int w = qb - qa + 1;
            for (int s = 0; s < S1; ++s)
                for (int q = 0; q < w; ++q) F1[(size_t)s * w + q] = F1[(size_t)s * L1 + qa + q];
            c.Lw[t + 1] = w;
        } else c.Lw[t + 1] = L1;
        c.kLo[t + 1] = lo0 + qa;
        c.S[t + 1] = S1;
        normalizeArr(F1, (size_t)S1 * c.Lw[t + 1]);
        c.F[t + 1] = F1;
        for (int q = 0; q < nv; ++q) --rem[c.cOf[v * 8 + q]];
    }
    if (c.S[n] != 1) return false;
    c.lo = c.kLo[n]; c.hi = c.kLo[n] + c.Lw[n] - 1;
    c.Wp = c.F[n];
    return true;
}

static bool compBackward(Comp& c, SolveCtx& x) {
    const int n = c.n;
    double* H1 = anew<double>(c.Lw[n]);
    if (!H1) return false;
    for (int k = 0; k < c.Lw[n]; ++k) H1[k] = dpRho > 0 ? 1.0 : c.h[k];
    for (int t = n - 1; t >= 0; --t) {
        if ((t & 7) == 0 && timeUp(x)) return false;
        const int S0 = c.S[t], L0 = c.Lw[t], L1 = c.Lw[t + 1], d = c.kLo[t] - c.kLo[t + 1];
        double* H0 = anew<double>((size_t)S0 * L0);
        if (!H0) return false;
        double num = 0, tot = 0;
        for (int s = 0; s < S0; ++s) {
            const double* f = c.F[t] + (size_t)s * L0;
            double* h0 = H0 + (size_t)s * L0;
            for (int bit = 0; bit < 2; ++bit) {
                const int idx = c.nx[t][s * 2 + bit];
                if (idx < 0) continue;
                const double* h1 = H1 + (size_t)idx * L1;
                for (int q = 0; q < L0; ++q) {
                    const int r = dpRho > 0 ? 0 : q + bit + d;
                    if (r < 0 || r >= L1) continue;
                    const double hv = dpRho > 0 && bit ? h1[r] * dpRho : h1[r];
                    h0[q] += hv;
                    const double w = f[q] * hv;
                    tot += w;
                    if (bit) num += w;
                }
            }
        }
        probD[c.cells[c.order[t]]] = tot > 0 ? num / tot : 0;
        normalizeArr(H0, (size_t)S0 * L0);
        H1 = H0;
    }
    return true;
}

static double solvedInterior;
struct Dist { int lo, len; double* p; };
struct Tree { Comp* comps; Dist* nd; int *kidA, *kidB, *leaf; int cnt; };

static int treeBuild(Tree& tr, SolveCtx& x, int l, int r) {
    const int id = tr.cnt++;
    tr.leaf[id] = -1; tr.kidA[id] = tr.kidB[id] = -1;
    if (r - l == 1) {
        const Comp& c = tr.comps[l];
        tr.nd[id] = { c.lo, c.hi - c.lo + 1, c.Wp };
        tr.leaf[id] = l;
        return id;
    }
    const int m = (l + r) / 2;
    const int a = treeBuild(tr, x, l, m), b = treeBuild(tr, x, m, r);
    tr.kidA[id] = a; tr.kidB[id] = b;
    const Dist A = tr.nd[a], B = tr.nd[b];
    Dist D = { A.lo + B.lo, A.len + B.len - 1, nullptr };
    if (timeUp(x) || !(D.p = anew<double>(D.len))) { x.fail = true; tr.nd[id] = D; return id; }
    for (int i = 0; i < A.len; ++i)
        if (A.p[i] != 0) for (int j = 0; j < B.len; ++j) D.p[i + j] += A.p[i] * B.p[j];
    normalizeArr(D.p, D.len);
    tr.nd[id] = D;
    return id;
}

static void treeDown(Tree& tr, SolveCtx& x, int id, double* out) {
    if (x.fail) return;
    if (tr.leaf[id] >= 0) { tr.comps[tr.leaf[id]].h = out; return; }
    if (timeUp(x)) return;
    const Dist A = tr.nd[tr.kidA[id]], B = tr.nd[tr.kidB[id]];
    double* oa = anew<double>(A.len);
    double* ob = anew<double>(B.len);
    if (!oa || !ob) { x.fail = true; return; }
    for (int i = 0; i < A.len; ++i)
        for (int j = 0; j < B.len; ++j) {
            const double o = out[i + j];
            if (o == 0) continue;
            oa[i] += B.p[j] * o;
            ob[j] += A.p[i] * o;
        }
    normalizeArr(oa, A.len);
    normalizeArr(ob, B.len);
    treeDown(tr, x, tr.kidA[id], oa);
    treeDown(tr, x, tr.kidB[id], ob);
}

static bool combineComps(Comp* comps, int C, int I, SolveCtx& x) {
    if (C == 0) { solvedInterior = I ? (double)M / I : 0; return M <= I; }
    Tree tr = { comps, anew<Dist>(2 * C), anew<int>(2 * C), anew<int>(2 * C), anew<int>(2 * C), 0 };
    if (!tr.nd || !tr.kidA || !tr.kidB || !tr.leaf) return false;
    const int root = treeBuild(tr, x, 0, C);
    if (x.fail) return false;
    const Dist R = tr.nd[root];
    const int Flo = R.lo, Fhi = R.lo + R.len - 1;
    double* g = anew<double>(R.len);
    if (!g) return false;
    const int Rlo = imax(0, M - Fhi), Rhi = imin(I, M - Flo);
    if (Rlo > Rhi) return false;
    const int Rref = iclamp(I / 2, Rlo, Rhi);
    double v = 1;
    g[M - Rref - Flo] = 1;
    for (int r = Rref + 1; r <= Rhi; ++r) { v *= (double)(I - r + 1) / r; if (v < 1e-290) v = 0; g[M - r - Flo] = v; }
    v = 1;
    for (int r = Rref - 1; r >= Rlo; --r) { v *= (double)(r + 1) / (I - r); if (v < 1e-290) v = 0; g[M - r - Flo] = v; }
    double Z = 0, ER = 0;
    for (int i = 0; i < R.len; ++i) {
        const double w = R.p[i] * g[i];
        Z += w; ER += w * (M - (Flo + i));
    }
    if (!(Z > 0)) return false;
    solvedInterior = I > 0 ? dmin(1.0, ER / (Z * I)) : 0;
    treeDown(tr, x, root, g);
    return !x.fail;
}

static int ufP[MAXN];
static int ufFind(int v) {
    while (ufP[v] != v) { ufP[v] = ufP[ufP[v]]; v = ufP[v]; }
    return v;
}

static void approxProbs() {
    probApprox = true;
    double frontSum = 0;
    int interior = 0;
    for (int i = 0; i < N; ++i) {
        probD[i] = -1;
        if (cell[i] == OPEN) continue;
        double best = -1;
        eachNeighbor(i, [&](int j) {
            if (cell[j] != OPEN || mine[j]) return;
            int u = 0;
            eachNeighbor(j, [&](int k) { u += cell[k] != OPEN; });
            const double p = u ? (double)adj[j] / u : 0;
            if (p > best) best = p;
        });
        if (best >= 0) { probD[i] = dmin(best, 1.0); frontSum += probD[i]; }
        else ++interior;
    }
    const double ip = interior ? dmax(0.0, dmin(1.0, (M - frontSum) / interior)) : 0;
    for (int i = 0; i < N; ++i) if (cell[i] != OPEN && probD[i] < 0) probD[i] = ip;
}

static bool solveExact(SolveCtx& x) {
    static int cons[MAXN], loc[MAXN], compOf[MAXN], consComp[MAXN], tmp[MAXN];
    static uint8_t front[MAXN];
    int nc = 0, unknown = 0, nf = 0;
    __builtin_memset(front, 0, N);
    for (int i = 0; i < N; ++i) {
        if (cell[i] != OPEN) { ++unknown; continue; }
        if (mine[i]) return false;
        bool has = false;
        eachNeighbor(i, [&](int j) { if (cell[j] != OPEN) { has = true; if (!front[j]) { front[j] = 1; ufP[j] = j; ++nf; } } });
        if (has) cons[nc++] = i;
    }
    const int I = unknown - nf;
    for (int k = 0; k < nc; ++k) {
        int f = -1;
        eachNeighbor(cons[k], [&](int j) {
            if (cell[j] == OPEN) return;
            if (f < 0) f = ufFind(j);
            else { const int r = ufFind(j); if (r != f) ufP[r] = f; }
        });
    }
    int C = 0;
    for (int i = 0; i < N; ++i) compOf[i] = -1;
    for (int i = 0; i < N; ++i) if (front[i]) { const int r = ufFind(i); if (compOf[r] < 0) compOf[r] = C++; }
    Comp* comps = anew<Comp>(C + 1);
    int* cStart = anew<int>(C + 2);
    int* consSorted = anew<int>(nc + 1);
    if (!comps || !cStart || !consSorted) return false;
    for (int k = 0; k < nc; ++k) {
        int c = -1;
        eachNeighbor(cons[k], [&](int j) { if (c < 0 && cell[j] != OPEN) c = compOf[ufFind(j)]; });
        consComp[k] = c;
        ++cStart[c + 1];
    }
    for (int c = 0; c < C; ++c) cStart[c + 1] += cStart[c];
    for (int k = 0; k < nc; ++k) consSorted[cStart[consComp[k]]++] = cons[k];
    for (int c = C; c > 0; --c) cStart[c] = cStart[c - 1];
    cStart[0] = 0;
    for (int c = 0; c < C; ++c) {
        Comp& cp = comps[c];
        const int* lc = consSorted + cStart[c];
        const int m = cStart[c + 1] - cStart[c];
        int n = 0;
        for (int k = 0; k < m; ++k) eachNeighbor(lc[k], [&](int j) { if (cell[j] != OPEN) loc[j] = -1; });
        for (int k = 0; k < m; ++k) eachNeighbor(lc[k], [&](int j) { if (cell[j] != OPEN && loc[j] < 0) { loc[j] = n; tmp[n++] = j; } });
        cp.n = n; cp.m = m;
        cp.cells = anew<int>(n); cp.order = anew<int>(n); cp.cOf = anew<int>((size_t)n * 8); cp.cOfN = anew<int>(n);
        cp.need = anew<int>(m); cp.mem = anew<int>((size_t)m * 8); cp.memN = anew<int>(m);
        cp.first = anew<int>(m); cp.last = anew<int>(m);
        if (!cp.cells || !cp.order || !cp.cOf || !cp.cOfN || !cp.need || !cp.mem || !cp.memN || !cp.first || !cp.last) return false;
        for (int q = 0; q < n; ++q) cp.cells[q] = tmp[q];
        for (int k = 0; k < m; ++k) {
            cp.need[k] = adj[lc[k]];
            eachNeighbor(lc[k], [&](int j) {
                if (cell[j] == OPEN) return;
                const int l = loc[j];
                cp.cOf[l * 8 + cp.cOfN[l]++] = k;
                cp.mem[k * 8 + cp.memN[k]++] = l;
            });
        }
        if (!compOrder(cp)) return false;
    }
    const size_t mark = arUsed;
    dpRho = 0;
    bool full = true;
    for (int c = 0; c < C && full; ++c) full = compForward(comps[c], x);
    if (full && combineComps(comps, C, I, x)) {
        bool ok = true;
        for (int c = 0; c < C && ok; ++c) ok = compBackward(comps[c], x);
        if (ok) {
            for (int i = 0; i < N; ++i) if (cell[i] != OPEN && !front[i]) probD[i] = solvedInterior;
            return true;
        }
    }
    if (x.fail) return false;
    auto geoPass = [&](double rho, double* e) -> bool {
        dpRho = rho;
        *e = 0;
        for (int c = 0; c < C; ++c) {
            arUsed = mark;
            if (!compForward(comps[c], x) || !compBackward(comps[c], x)) { dpRho = 0; return false; }
            for (int q = 0; q < comps[c].n; ++q) *e += probD[comps[c].cells[q]];
        }
        dpRho = 0;
        return true;
    };
    double lo = 1e-9, hi = 1e9, e = 0;
    for (int it = 0; it < 40; ++it) {
        const double rho = __builtin_sqrt(lo * hi);
        if (!geoPass(rho, &e)) return false;
        if (e + I * rho / (1 + rho) > M) hi = rho; else lo = rho;
    }
    const double rho = __builtin_sqrt(lo * hi);
    if (!geoPass(rho, &e)) return false;
    for (int i = 0; i < N; ++i) if (cell[i] != OPEN && !front[i]) probD[i] = rho / (1 + rho);
    probGeo = true;
    return true;
}

static int solveProbs(int budgetMs) {
    probApprox = false;
    probGeo = false;
    for (int i = 0; i < N; ++i) { probD[i] = -1; probP[i] = 255; }
    if (state != PLAYING) return 0;
    arUsed = 0;
    SolveCtx x;
    QueryPerformanceCounter(&x.t0);
    x.budget = qpf.QuadPart * budgetMs / 1000;
    x.fail = false;
    if (!solveExact(x)) approxProbs();
    for (int i = 0; i < N; ++i) {
        if (cell[i] == OPEN || probD[i] < 0) { probP[i] = 255; continue; }
        const double p = probD[i];
        int pct = (int)(p * 100 + 0.5);
        if (p > 1e-9 && pct == 0) pct = 1;
        if (p < 1 - 1e-9 && pct == 100) pct = 99;
        if (probApprox) pct = iclamp(pct, 1, 99);
        probP[i] = (uint8_t)iclamp(pct, 0, 100);
    }
    return probApprox || probGeo ? 2 : 1;
}
