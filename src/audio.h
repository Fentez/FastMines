#pragma once

enum {
    SFX_DEATH0, SFX_DEATH1, SFX_DEATH2, SFX_DEATH3, SFX_DEATH4, SFX_DEATH5, SFX_DEATH6, SFX_DEATH7, SFX_WIN, SFX_FLAG,
    SFX_PARRY0, SFX_PARRY1, SFX_PARRY2, SFX_PARRY3, SFX_PARRY4, SFX_PARRY5, SFX_ALERT, SFX_LEVELUP, SFX_TICK, SFX_ESCAPE, SFX_COIN,
    SFX_WHIFF, SFX_BLAST, SFX_PUNCH, NSFX
};
enum { AC_SFX = WM_APP + 100, AC_BUILTIN, AC_FILE, AC_STOP, AC_PAUSE, AC_RESUME, AC_MVOL, AC_SVOL, AC_FINITE, AC_SETSND, AC_PLAYSND, AC_QUIT };
enum { WM_APP_TRACKEND = WM_APP + 20 };
enum { SR = 22050, NSONGS = 6, NVOICES = 6, MAXSONG = SR * 64 };
enum { NSLOT = 2, SLOT_PARRY = 0, SLOT_DEATH = 1, STRM_BUFS = 4, STRM_FRAMES = 4096 };

static DWORD audioTid;
static HANDLE audioThread, audioReady;
static HWND audioNotify;

static float synth[MAXSONG];
static uint32_t nz = 0x9E3779B9u;
static float noise() {
    nz ^= nz << 13; nz ^= nz >> 17; nz ^= nz << 5;
    return (float)(int32_t)nz * (1.0f / 2147483648.0f);
}
static float edecay(float x) {
    if (x <= 0) return 1;
    if (x > 16) return 0;
    float y = 1.0f - x / 64.0f;
    for (int i = 0; i < 6; ++i) y *= y;
    return y;
}
static float wave(int w, float ph) {
    ph -= (float)(int)ph;
    switch (w) {
    case 1: return ph < 0.5f ? 0.8f : -0.8f;
    case 2: return ph < 0.5f ? 4 * ph - 1 : 3 - 4 * ph;
    case 3: return ph < 0.25f ? 0.8f : -0.8f;
    default: return sin01(ph);
    }
}
static void tone(float* b, int len, float at, float dur, float f0, float f1, float amp, float dec, int w, float vib = 0) {
    const int s = (int)(at * SR), n = (int)(dur * SR);
    float ph = 0;
    for (int i = 0; i < n && s + i < len; ++i) {
        const float t = (float)i / SR, u = (float)i / n;
        float f = f0 + (f1 - f0) * u;
        if (vib > 0) f *= 1.0f + vib * sin01(t * 9.0f);
        ph += f / SR;
        float env = edecay(t * dec) * amp;
        if (i < 40) env *= i / 40.0f;
        if (n - i < 60) env *= (n - i) / 60.0f;
        b[s + i] += wave(w, ph) * env;
    }
}
static void hiss(float* b, int len, float at, float dur, float amp, float dec, float lp0, float lp1, bool gate = false) {
    const int s = (int)(at * SR), n = (int)(dur * SR);
    float y = 0, g = 1;
    for (int i = 0; i < n && s + i < len; ++i) {
        const float t = (float)i / SR, u = (float)i / n;
        const float k = lp0 + (lp1 - lp0) * u;
        y += k * (noise() - y);
        if (gate && (i % 170) == 0) g = noise() > -0.2f ? 1.0f : 0.0f;
        float env = edecay(t * dec) * amp * g;
        if (n - i < 60) env *= (n - i) / 60.0f;
        b[s + i] += y * env;
    }
}

struct Snd { int16_t* data; int n; };
static Snd sfx[NSFX];
static int16_t* toPcm(const float* b, int n, float peak) {
    float mx = 0.0001f;
    for (int i = 0; i < n; ++i) { const float a = b[i] < 0 ? -b[i] : b[i]; if (a > mx) mx = a; }
    const float g = peak / mx * 32000.0f;
    int16_t* o = (int16_t*)HeapAlloc(GetProcessHeap(), 0, (size_t)n * 2);
    if (!o) return nullptr;
    for (int i = 0; i < n; ++i) o[i] = (int16_t)(b[i] * g);
    return o;
}
static float sfxLen(int id) {
    switch (id) {
    case SFX_DEATH0: case SFX_DEATH3: case SFX_DEATH4: return 0.95f;
    case SFX_DEATH1: return 0.5f;
    case SFX_DEATH2: return 0.75f;
    case SFX_DEATH5: return 0.98f;
    case SFX_DEATH6: return 0.62f;
    case SFX_DEATH7: return 0.5f;
    case SFX_WIN: return 0.8f;
    case SFX_FLAG: return 0.05f;
    case SFX_PARRY0: case SFX_PARRY3: return 0.65f;
    case SFX_PARRY1: return 0.85f;
    case SFX_PARRY2: return 0.5f;
    case SFX_PARRY4: return 0.7f;
    case SFX_PARRY5: return 0.6f;
    case SFX_ALERT: return 0.14f;
    case SFX_LEVELUP: return 0.85f;
    case SFX_TICK: return 0.035f;
    case SFX_ESCAPE: return 0.9f;
    case SFX_COIN: return 0.38f;
    case SFX_WHIFF: return 0.16f;
    case SFX_PUNCH: return 0.48f;
    default: return 0.7f;
    }
}
static void makeSfx(int id) {
    const int n = (int)(sfxLen(id) * SR);
    float* b = synth;
    __builtin_memset(b, 0, sizeof(float) * n);
    float peak = 0.9f;
    switch (id) {
    case SFX_DEATH0: hiss(b, n, 0, 0.95f, 1.0f, 4.5f, 0.6f, 0.03f); tone(b, n, 0, 0.6f, 75, 35, 0.9f, 5, 0); break;
    case SFX_DEATH1: tone(b, n, 0, 0.5f, 120, 38, 1.0f, 8, 0); hiss(b, n, 0, 0.06f, 0.5f, 30, 0.15f, 0.05f); break;
    case SFX_DEATH2:
        for (int k = 0; k < 16; ++k) { float f = 560; for (int q = 0; q < k; ++q) f *= 0.86f; tone(b, n, k * 0.045f, 0.045f, f, f, 0.4f * edecay(k * 0.12f), 0, 1); }
        break;
    case SFX_DEATH3:
        hiss(b, n, 0, 0.03f, 0.7f, 20, 0.9f, 0.9f);
        tone(b, n, 0, 0.9f, 2100, 2080, 0.3f, 6, 0); tone(b, n, 0.01f, 0.85f, 3170, 3150, 0.25f, 7, 0);
        tone(b, n, 0.02f, 0.8f, 4260, 4240, 0.2f, 9, 0); tone(b, n, 0.03f, 0.7f, 5620, 5600, 0.15f, 12, 0);
        tone(b, n, 0.12f, 0.6f, 2480, 2470, 0.15f, 8, 0);
        break;
    case SFX_DEATH4: tone(b, n, 0, 0.66f, 1400, 240, 0.45f, 0.5f, 0, 0.03f); tone(b, n, 0.68f, 0.25f, 330, 190, 0.8f, 12, 0); break;
    case SFX_DEATH5:
        hiss(b, n, 0, 0.02f, 0.5f, 40, 0.5f, 0.5f);
        tone(b, n, 0, 0.98f, 98, 97, 0.7f, 1.4f, 0); tone(b, n, 0, 0.9f, 271, 269, 0.35f, 2.2f, 0);
        tone(b, n, 0, 0.8f, 529, 526, 0.2f, 3.0f, 0); tone(b, n, 0, 0.6f, 873, 870, 0.12f, 4.5f, 0);
        break;
    case SFX_DEATH6:
        tone(b, n, 0, 0.22f, 2400, 260, 0.45f, 2, 2); tone(b, n, 0.2f, 0.22f, 2000, 200, 0.4f, 2, 2);
        tone(b, n, 0.4f, 0.22f, 1600, 140, 0.35f, 3, 2);
        break;
    case SFX_DEATH7:
        hiss(b, n, 0, 0.035f, 1.0f, 30, 0.95f, 0.7f); tone(b, n, 0, 0.06f, 900, 300, 0.6f, 20, 0);
        tone(b, n, 0.08f, 0.4f, 700, 1500, 0.25f, 5, 0, 0.05f);
        break;
    case SFX_WIN:
        tone(b, n, 0.00f, 0.10f, 523, 523, 0.3f, 2, 2); tone(b, n, 0.09f, 0.10f, 659, 659, 0.3f, 2, 2);
        tone(b, n, 0.18f, 0.10f, 784, 784, 0.3f, 2, 2); tone(b, n, 0.27f, 0.5f, 1047, 1047, 0.4f, 4, 0);
        tone(b, n, 0.27f, 0.5f, 1319, 1319, 0.3f, 4, 0);
        break;
    case SFX_FLAG: tone(b, n, 0, 0.05f, 1500, 1300, 0.6f, 60, 0); peak = 0.35f; break;
    case SFX_PARRY0:
        hiss(b, n, 0, 0.02f, 0.8f, 40, 0.9f, 0.9f);
        tone(b, n, 0, 0.65f, 523, 520, 0.4f, 4, 0); tone(b, n, 0, 0.6f, 1307, 1300, 0.3f, 6, 0);
        tone(b, n, 0, 0.5f, 2389, 2380, 0.25f, 8, 0); tone(b, n, 0, 0.4f, 3711, 3700, 0.15f, 11, 0);
        break;
    case SFX_PARRY1:
        tone(b, n, 0, 0.85f, 1760, 1760, 0.3f, 3.5f, 0); tone(b, n, 0.03f, 0.8f, 2637, 2637, 0.25f, 4.5f, 0);
        tone(b, n, 0.06f, 0.75f, 3520, 3520, 0.2f, 5.5f, 0); tone(b, n, 0.09f, 0.7f, 5274, 5274, 0.12f, 7, 0);
        break;
    case SFX_PARRY2: tone(b, n, 0, 0.07f, 988, 988, 0.35f, 0, 3); tone(b, n, 0.07f, 0.43f, 1319, 1319, 0.35f, 6, 3); break;
    case SFX_PARRY3: hiss(b, n, 0, 0.65f, 0.9f, 5, 0.7f, 0.2f, true); tone(b, n, 0, 0.5f, 1300, 140, 0.35f, 4, 1); break;
    case SFX_PARRY4:
        hiss(b, n, 0, 0.7f, 0.9f, 5, 0.25f, 0.04f); tone(b, n, 0, 0.5f, 220, 520, 0.35f, 5, 2);
        tone(b, n, 0, 0.4f, 1046, 1040, 0.25f, 7, 0);
        break;
    case SFX_PARRY5:
        for (int k = 0; k < 6; ++k) tone(b, n, k * 0.07f, 0.12f, 300.f + k * 90, 520.f + k * 120, 0.32f, 14, 0);
        hiss(b, n, 0, 0.03f, 0.5f, 40, 0.8f, 0.8f);
        break;
    case SFX_ALERT: tone(b, n, 0, 0.055f, 1760, 1760, 0.35f, 0, 2); tone(b, n, 0.075f, 0.055f, 2093, 2093, 0.35f, 0, 2); peak = 0.6f; break;
    case SFX_LEVELUP: {
        const float f[6] = { 523, 659, 784, 1047, 1319, 1568 };
        for (int k = 0; k < 6; ++k) tone(b, n, k * 0.07f, 0.45f, f[k], f[k], 0.35f, 5, 2);
        break;
    }
    case SFX_TICK: tone(b, n, 0, 0.035f, 2600, 2400, 0.6f, 90, 0); peak = 0.45f; break;
    case SFX_ESCAPE: for (int k = 0; k < 8; ++k) tone(b, n, k * 0.11f, 0.11f, k & 1 ? 988 : 740, k & 1 ? 988 : 740, 0.3f, 0, 1); peak = 0.7f; break;
    case SFX_COIN: tone(b, n, 0, 0.06f, 988, 988, 0.3f, 0, 2); tone(b, n, 0.06f, 0.32f, 1319, 1319, 0.3f, 8, 2); peak = 0.6f; break;
    case SFX_WHIFF: hiss(b, n, 0, 0.16f, 0.8f, 18, 0.35f, 0.75f); peak = 0.45f; break;
    case SFX_BLAST:
        tone(b, n, 0, 0.5f, 120, 38, 1.0f, 5, 0); hiss(b, n, 0, 0.7f, 0.8f, 6, 0.5f, 0.05f);
        tone(b, n, 0, 0.05f, 1800, 600, 0.3f, 30, 0);
        peak = 0.85f;
        break;
    case SFX_PUNCH:
        tone(b, n, 0, 0.24f, 170, 42, 1.0f, 12, 0);
        tone(b, n, 0, 0.3f, 64, 46, 0.5f, 8, 0);
        tone(b, n, 0, 0.09f, 96, 58, 0.22f, 22, 1);
        hiss(b, n, 0, 0.05f, 1.0f, 45, 0.95f, 0.7f);
        hiss(b, n, 0.012f, 0.2f, 0.25f, 16, 0.3f, 0.08f);
        tone(b, n, 0.004f, 0.44f, 812, 806, 0.15f, 7, 0); tone(b, n, 0.004f, 0.4f, 1355, 1349, 0.12f, 9, 0);
        tone(b, n, 0.004f, 0.32f, 2190, 2180, 0.09f, 12, 0); tone(b, n, 0.004f, 0.26f, 3420, 3400, 0.06f, 16, 0);
        peak = 0.95f;
        break;
    }
    sfx[id].data = toPcm(b, n, peak);
    sfx[id].n = sfx[id].data ? n : 0;
}

struct SongDef { int bpm, root; bool minor; const char* prog; int drums, lead, arp, pad, swing; uint32_t seed; float rain; };
static const SongDef SONGS[NSONGS] = {
    { 96, 62, false, "1564", 1, 1, 1, 1, 0, 11, 0 },
    { 72, 57, true, "1637", 0, 2, 2, 2, 0, 23, 0 },
    { 148, 52, true, "1167", 3, 3, 3, 0, 0, 37, 0 },
    { 118, 64, false, "1465", 2, 3, 1, 1, 0, 41, 0 },
    { 78, 60, false, "2516", 4, 1, 2, 1, 1, 53, 0.05f },
    { 64, 65, false, "1344", 0, 2, 2, 2, 0, 67, 0 },
};
static int16_t* songPcm[NSONGS];
static int songLen[NSONGS];

static float midiHz(int n) {
    static const float semi[12] = { 1.0f, 1.059463f, 1.122462f, 1.189207f, 1.259921f, 1.334840f, 1.414214f, 1.498307f, 1.587401f, 1.681793f, 1.781797f, 1.887749f };
    return 8.1757989f * semi[n % 12] * (float)(1 << (n / 12));
}

enum { NK_PLUCK, NK_BELL, NK_PAD, NK_BASS, NK_LEAD, NK_SQUARE };
static void note(float* b, int len, int at, int dur, int midi, float amp, int kind) {
    const float f = midiHz(midi);
    const float att = kind == NK_PAD ? 0.35f : kind == NK_LEAD ? 0.03f : 0.004f;
    const float dec = kind == NK_PLUCK ? 5.0f : kind == NK_BELL ? 2.4f : kind == NK_BASS ? 2.2f : kind == NK_LEAD ? 0.9f : kind == NK_SQUARE ? 2.6f : 0;
    const int tail = kind == NK_PAD ? (int)(0.5f * SR) : kind == NK_BELL ? (int)(1.2f * SR) : (int)(0.25f * SR);
    const int n = dur + tail;
    float ph = 0, ph2 = 0, ph3 = 0, lp = 0;
    for (int i = 0; i < n && at + i < len; ++i) {
        if (at + i < 0) continue;
        const float t = (float)i / SR;
        float env = t < att ? t / att : 1.0f;
        if (dec > 0) env *= edecay((t - att > 0 ? t - att : 0) * dec);
        else env *= 0.8f;
        if (i > dur) { const float r = 1.0f - (float)(i - dur) / tail; env *= r * r; }
        float v;
        switch (kind) {
        case NK_PLUCK:
            ph += f / SR; ph2 += 2 * f / SR;
            v = sin01(ph) + 0.25f * sin01(ph2) * edecay(t * 9);
            break;
        case NK_BELL:
            ph += f / SR; ph2 += 2.76f * f / SR; ph3 += 5.4f * f / SR;
            v = sin01(ph) + 0.3f * sin01(ph2) * edecay(t * 4) + 0.1f * sin01(ph3) * edecay(t * 9);
            break;
        case NK_PAD:
            ph += f / SR; ph2 += f * 1.004f / SR; ph3 += f * 0.996f / SR;
            v = (wave(2, ph) + wave(2, ph2) + wave(0, ph3)) * 0.33f;
            lp += 0.18f * (v - lp); v = lp;
            break;
        case NK_BASS:
            ph += f / SR;
            v = 0.8f * sin01(ph) + 0.25f * wave(2, ph);
            break;
        case NK_LEAD:
            ph += f * (1.0f + 0.006f * sin01(t * 5.5f) * (t > 0.15f ? 1.f : t / 0.15f)) / SR;
            v = 0.7f * wave(2, ph) + 0.3f * sin01(ph);
            break;
        default:
            ph += f / SR;
            v = ph - (float)(int)ph < 0.5f ? 0.6f : -0.6f;
            lp += 0.22f * (v - lp); v = lp;
            break;
        }
        b[at + i] += v * env * amp;
    }
}

static uint32_t mrng;
static int mrand(int n) { mrng = mrng * 1664525u + 1013904223u; return (int)((mrng >> 8) % (uint32_t)n); }

static void drumHit(float* b, int len, int at, int kind, float amp) {
    const float a = (float)at / SR;
    switch (kind) {
    case 'k': tone(b, len, a, 0.22f, 110, 44, amp * 1.2f, 11, 0); break;
    case 's': hiss(b, len, a, 0.16f, amp * 0.45f, 16, 0.45f, 0.25f); tone(b, len, a, 0.08f, 190, 160, amp * 0.3f, 25, 0); break;
    case 'h': hiss(b, len, a, 0.035f, amp * 0.13f, 60, 0.9f, 0.9f); break;
    }
}

static void makeSong(int id) {
    const SongDef& sg = SONGS[id];
    const int step = SR * 60 / sg.bpm / 4, bar = step * 16, bars = 16, n = bar * bars;
    if (n > MAXSONG) return;
    float* b = synth;
    __builtin_memset(b, 0, sizeof(float) * n);
    static const int MAJ[7] = { 0, 2, 4, 5, 7, 9, 11 }, MIN[7] = { 0, 2, 3, 5, 7, 8, 10 };
    static const int PMAJ[5] = { 0, 2, 4, 7, 9 }, PMIN[5] = { 0, 3, 5, 7, 10 };
    const int* sc = sg.minor ? MIN : MAJ;
    const int* pen = sg.minor ? PMIN : PMAJ;
    auto deg = [&](int d) { return sc[d % 7] + 12 * (d / 7); };
    auto chordNote = [&](int br, int k) { return sg.root + deg(sg.prog[br % 4] - '1' + 2 * k); };
    auto at = [&](int br, int s) { return br * bar + s * step + ((sg.swing && (s & 1)) ? step / 3 : 0); };
    mrng = sg.seed * 2654435761u + 7;
    int pidx[3][16], pdur[3][16];
    for (int ph = 0; ph < 3; ++ph) {
        int idx = 4 + mrand(3);
        for (int s = 0; s < 16;) {
            const int e = s % 8, on = e % 4 == 0 ? 85 : e % 2 == 0 ? 55 : 28;
            if (mrand(100) >= on) { pidx[ph][s] = -1; pdur[ph][s] = 0; ++s; continue; }
            int d = 1 + mrand(2);
            if (e % 4 == 0 && mrand(3) == 0) d = 3;
            if (s == 14 || s == 6) d = 2;
            if (s + d > 16) d = 16 - s;
            int mv = mrand(5) - 2;
            if (!mv) mv = mrand(2) ? 1 : -1;
            idx = iclamp(idx + mv, 0, 9);
            pidx[ph][s] = idx; pdur[ph][s] = d;
            for (int q = 1; q < d; ++q) { pidx[ph][s + q] = -1; pdur[ph][s + q] = 0; }
            s += d;
        }
    }
    for (int s = 8; s < 16; ++s) { pidx[2][s] = pidx[0][s]; pdur[2][s] = pdur[0][s]; }
    for (int s = 0; s < 8; ++s) if (mrand(3) == 0 && pidx[0][s] >= 0) { pidx[2][s] = iclamp(pidx[0][s] + mrand(3) - 1, 0, 9); pdur[2][s] = pdur[0][s]; } else { pidx[2][s] = pidx[0][s]; pdur[2][s] = pdur[0][s]; }
    static const char* DK[5] = { "", "k.......k.k.....", "k...k...k...k...", "k...k...k...k.k.", "k......k..k....." };
    static const char* DS[5] = { "", "....s.......s...", "....s.......s...", "....s..s....s.s.", "....s.......s..." };
    static const char* DH[5] = { "", "h.h.h.h.h.h.h.h.", "hhhhhhhhhhhhhhhh", "hhhhhhhhhhhhhhhh", "h.h.h.hhh.h.h.h." };
    static const float DA[5] = { 0, 0.5f, 0.42f, 0.55f, 0.4f };
    const int leadKind = sg.lead == 2 ? NK_BELL : sg.lead == 3 ? NK_SQUARE : NK_LEAD;
    for (int br = 0; br < bars; ++br) {
        const int sec = br / 4;
        const bool intro = sec == 0 && sg.drums != 3;
        if (sg.pad) for (int k = 0; k < 3; ++k) note(b, n, br * bar, bar, chordNote(br, k) - 12, sg.pad == 2 ? 0.15f : 0.10f, NK_PAD);
        if (sg.arp) {
            static const int UP[8] = { 0, 1, 2, 3, 4, 3, 2, 1 };
            const int every = sg.arp == 2 ? 4 : sg.arp == 3 ? 1 : (sec == 2 ? 1 : 2);
            for (int s = 0; s < 16; s += every) {
                if (sg.arp == 2 && mrand(4) == 0) continue;
                if (intro && sg.arp == 1 && (s & 2)) continue;
                const int k = UP[(s / every) % 8];
                const int m = chordNote(br, k % 3) + 12 * (k / 3) + (sg.arp == 2 ? 24 : 12);
                note(b, n, at(br, s), step * every, m, sg.arp == 2 ? 0.07f : sg.arp == 3 ? 0.08f : 0.10f, sg.arp == 2 ? NK_BELL : NK_PLUCK);
            }
        }
        if (!intro) {
            const int r = chordNote(br, 0) - 24, f5 = chordNote(br, 2) - 24;
            switch (sg.drums) {
            case 0: note(b, n, br * bar, bar - step, r, 0.30f, NK_BASS); break;
            case 1:
                note(b, n, at(br, 0), step * 3, r, 0.34f, NK_BASS); note(b, n, at(br, 6), step * 2, r + 12, 0.24f, NK_BASS);
                note(b, n, at(br, 8), step * 4, f5, 0.30f, NK_BASS); note(b, n, at(br, 14), step * 2, r, 0.26f, NK_BASS);
                break;
            case 2: for (int s = 0; s < 16; s += 2) note(b, n, at(br, s), step * 2, s == 8 ? f5 : r, 0.26f, NK_BASS); break;
            case 3: for (int s = 0; s < 16; s += 2) note(b, n, at(br, s), step * 2, (s & 4) ? r + 12 : r, 0.26f, NK_BASS); break;
            default: note(b, n, at(br, 0), step * 6, r, 0.32f, NK_BASS); note(b, n, at(br, 10), step * 4, f5, 0.26f, NK_BASS); break;
            }
            if (sg.drums) {
                const float da = DA[sg.drums];
                for (int s = 0; s < 16; ++s) {
                    const bool fill = br == bars - 1 && s >= 12;
                    if (DK[sg.drums][s] == 'k') drumHit(b, n, at(br, s), 'k', da);
                    if (DS[sg.drums][s] == 's' || (fill && sg.drums != 4)) drumHit(b, n, at(br, s), 's', fill ? da * 0.7f : da);
                    if (DH[sg.drums][s] == 'h') drumHit(b, n, at(br, s), 'h', da * (s & 1 ? 0.7f : 1.f));
                }
            }
            if (sg.lead) {
                const int ph = sec == 2 ? 1 : (br % 4 >= 2 ? 2 : 0), half = (br % 2) * 8, reg = sec == 2 ? 17 : 12;
                for (int s = 0; s < 8; ++s) {
                    const int ix = pidx[ph][half + s];
                    if (ix < 0) continue;
                    int m = sg.root + reg + pen[ix % 5] + 12 * (ix / 5);
                    if (s % 4 == 0) {
                        int best = m, bd = 99;
                        for (int k = 0; k < 3; ++k)
                            for (int o = 0; o < 5; ++o) {
                                const int c = chordNote(br, k) + 12 * o - 12, dd = c > m ? c - m : m - c;
                                if (dd < bd) { bd = dd; best = c; }
                            }
                        m = best;
                    }
                    int d = pdur[ph][half + s];
                    if (br == bars - 1 && s + d >= 7) { m = chordNote(br, 0) + 12; d = 8 - s; }
                    note(b, n, at(br, s * 2), step * 2 * d - step / 3, m, leadKind == NK_SQUARE ? 0.13f : 0.2f, leadKind);
                }
            }
        }
    }
    if (sg.rain > 0) {
        float y = 0;
        for (int i = 0; i < n; ++i) {
            y += 0.3f * (noise() - y);
            b[i] += y * sg.rain * (0.8f + 0.2f * sin01((float)i / SR * 0.13f));
            if (mrand(9000) == 0) for (int q = 0; q < 40 && i + q < n; ++q) b[i + q] += noise() * sg.rain * 1.5f * (1 - q / 40.f);
        }
    }
    const int dl = step * 3;
    for (int i = 0; i < n; ++i) { const int j = i >= dl ? i - dl : i - dl + n; b[i] += 0.26f * b[j]; }
    float lp = 0;
    for (int pass = 0; pass < 2; ++pass)
        for (int i = 0; i < n; ++i) { lp += 0.72f * (b[i] - lp); if (pass) b[i] = lp; }
    songPcm[id] = toPcm(b, n, 0.8f);
    songLen[id] = songPcm[id] ? n : 0;
}

static WAVEFORMATEX pcmFormat() {
    WAVEFORMATEX f = {};
    f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 1; f.nSamplesPerSec = SR;
    f.nAvgBytesPerSec = SR * 2; f.nBlockAlign = 2; f.wBitsPerSample = 16;
    return f;
}

struct Voice { HWAVEOUT h; WAVEHDR hdr; int16_t buf[SR]; bool prepared; };
static Voice voices[NVOICES];
static int nextVoice;
static float sfxGain = 0.65f;

static HWAVEOUT musOut;
static WAVEHDR musHdr[2];
static int16_t* musBuf;
static int musSong = -1, musPlaysLeft, musInFlight;
static bool musActive, mciOpen;
static int musVolA = 6;
static HWND mciWnd;

static void playSfx(int id) {
    if (id < 0 || id >= NSFX || !sfx[id].n || sfxGain <= 0) return;
    Voice* v = nullptr;
    for (int k = 0; k < NVOICES; ++k) {
        Voice& c = voices[NVOICES > 0 ? (nextVoice + k) % NVOICES : 0];
        if (c.h && (!c.prepared || (c.hdr.dwFlags & WHDR_DONE))) { v = &c; break; }
    }
    if (!v) { v = &voices[nextVoice % NVOICES]; if (v->h) waveOutReset(v->h); }
    nextVoice = (int)(v - voices + 1) % NVOICES;
    if (!v->h) return;
    if (v->prepared) { waveOutUnprepareHeader(v->h, &v->hdr, sizeof v->hdr); v->prepared = false; }
    const int n = imin(sfx[id].n, SR);
    for (int i = 0; i < n; ++i) v->buf[i] = (int16_t)(sfx[id].data[i] * sfxGain);
    __builtin_memset(&v->hdr, 0, sizeof v->hdr);
    v->hdr.lpData = (LPSTR)v->buf;
    v->hdr.dwBufferLength = (DWORD)n * 2;
    if (waveOutPrepareHeader(v->h, &v->hdr, sizeof v->hdr) == MMSYSERR_NOERROR) {
        v->prepared = true;
        waveOutWrite(v->h, &v->hdr, sizeof v->hdr);
    }
}

static void musFill() {
    if (musSong < 0 || !songPcm[musSong] || !musBuf) return;
    const float g = musVolA / 10.0f;
    const int16_t* s = songPcm[musSong];
    for (int i = 0; i < songLen[musSong]; ++i) musBuf[i] = (int16_t)(s[i] * g);
}
static void musStopWave() {
    musActive = false;
    if (!musOut) return;
    waveOutReset(musOut);
    for (WAVEHDR& h : musHdr) if (h.dwFlags & WHDR_PREPARED) waveOutUnprepareHeader(musOut, &h, sizeof h);
    MSG m;
    while (PeekMessageW(&m, NULL, MM_WOM_DONE, MM_WOM_DONE, PM_REMOVE)) {}
}
static void mciClose() {
    if (mciOpen) { mciSendStringW(L"close fmmus", NULL, 0, NULL); mciOpen = false; }
}
static void mciVolume() {
    if (!mciOpen) return;
    wchar_t c[64];
    wsprintfW(c, L"setaudio fmmus volume to %d", musVolA * 100);
    mciSendStringW(c, NULL, 0, NULL);
}

static ADec* strm;
static HWAVEOUT strmOut;
static int strmRate, strmCh, strmInFlight;
static WAVEHDR strmHdr[STRM_BUFS];
static int16_t* strmBuf;
static bool strmActive;

static void strmClose() {
    strmActive = false;
    if (strmOut) {
        waveOutReset(strmOut);
        for (WAVEHDR& h : strmHdr) if (h.dwFlags & WHDR_PREPARED) waveOutUnprepareHeader(strmOut, &h, sizeof h);
        MSG m;
        while (PeekMessageW(&m, NULL, MM_WOM_DONE, MM_WOM_DONE, PM_REMOVE)) {}
    }
    if (strm) { adClose(strm); strm = nullptr; }
}
static bool strmFill(WAVEHDR& h, int idx) {
    if (!strm) return false;
    int16_t* b = strmBuf + (size_t)idx * STRM_FRAMES * 2;
    const int got = adRead(strm, b, STRM_FRAMES);
    if (got <= 0) return false;
    if (musVolA < 10)
        for (int i = 0; i < got * strmCh; ++i) b[i] = (int16_t)(b[i] * musVolA / 10);
    if (h.dwFlags & WHDR_PREPARED) waveOutUnprepareHeader(strmOut, &h, sizeof h);
    __builtin_memset(&h, 0, sizeof h);
    h.lpData = (LPSTR)b;
    h.dwBufferLength = (DWORD)(got * strmCh * 2);
    if (waveOutPrepareHeader(strmOut, &h, sizeof h) != MMSYSERR_NOERROR) return false;
    return waveOutWrite(strmOut, &h, sizeof h) == MMSYSERR_NOERROR;
}
static bool strmStart(const wchar_t* path) {
    ADec* d = adOpen(path);
    if (!d) return false;
    if (strmOut && (strmRate != d->rate || strmCh != d->ch)) { waveOutClose(strmOut); strmOut = NULL; }
    if (!strmOut) {
        WAVEFORMATEX f = {};
        f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = (WORD)d->ch; f.nSamplesPerSec = (DWORD)d->rate;
        f.nBlockAlign = (WORD)(d->ch * 2); f.nAvgBytesPerSec = (DWORD)d->rate * f.nBlockAlign; f.wBitsPerSample = 16;
        if (waveOutOpen(&strmOut, WAVE_MAPPER, &f, (DWORD_PTR)GetCurrentThreadId(), 0, CALLBACK_THREAD) != MMSYSERR_NOERROR) {
            strmOut = NULL;
            adClose(d);
            return false;
        }
        strmRate = d->rate;
        strmCh = d->ch;
        __builtin_memset(strmHdr, 0, sizeof strmHdr);
    }
    if (!strmBuf) strmBuf = (int16_t*)HeapAlloc(GetProcessHeap(), 0, (size_t)STRM_BUFS * STRM_FRAMES * 2 * 2);
    if (!strmBuf) { adClose(d); return false; }
    strm = d;
    strmActive = true;
    strmInFlight = 0;
    waveOutRestart(strmOut);
    for (int k = 0; k < STRM_BUFS; ++k)
        if (strmFill(strmHdr[k], k)) ++strmInFlight;
    if (!strmInFlight) { strmClose(); return false; }
    return true;
}

struct Slot { PcmClip c; HWAVEOUT h; WAVEHDR hdr; int16_t* play; bool prepared; };
static Slot slots[NSLOT];
static void slotFree(Slot& s) {
    if (s.h) {
        waveOutReset(s.h);
        if (s.prepared) waveOutUnprepareHeader(s.h, &s.hdr, sizeof s.hdr);
        waveOutClose(s.h);
    }
    if (s.c.pcm) HeapFree(GetProcessHeap(), 0, s.c.pcm);
    if (s.play) HeapFree(GetProcessHeap(), 0, s.play);
    __builtin_memset(&s, 0, sizeof s);
}
static void slotSet(int k, const wchar_t* path) {
    if (k < 0 || k >= NSLOT) return;
    Slot& s = slots[k];
    slotFree(s);
    if (!path || !*path || !adDecodeAll(path, 12, &s.c)) return;
    WAVEFORMATEX f = {};
    f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = (WORD)s.c.ch; f.nSamplesPerSec = (DWORD)s.c.rate;
    f.nBlockAlign = (WORD)(s.c.ch * 2); f.nAvgBytesPerSec = (DWORD)s.c.rate * f.nBlockAlign; f.wBitsPerSample = 16;
    s.play = (int16_t*)HeapAlloc(GetProcessHeap(), 0, (size_t)s.c.frames * s.c.ch * 2);
    if (!s.play || waveOutOpen(&s.h, WAVE_MAPPER, &f, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) { s.h = NULL; slotFree(s); }
}
static void playSfx(int id);
static void slotPlay(int k, int fallback) {
    if (k < 0 || k >= NSLOT) return;
    Slot& s = slots[k];
    if (!s.h || !s.c.frames) { playSfx(fallback); return; }
    if (sfxGain <= 0) return;
    waveOutReset(s.h);
    if (s.prepared) { waveOutUnprepareHeader(s.h, &s.hdr, sizeof s.hdr); s.prepared = false; }
    const int n = s.c.frames * s.c.ch, g = (int)(sfxGain * 256);
    for (int i = 0; i < n; ++i) s.play[i] = (int16_t)(s.c.pcm[i] * g / 256);
    __builtin_memset(&s.hdr, 0, sizeof s.hdr);
    s.hdr.lpData = (LPSTR)s.play;
    s.hdr.dwBufferLength = (DWORD)n * 2;
    if (waveOutPrepareHeader(s.h, &s.hdr, sizeof s.hdr) == MMSYSERR_NOERROR) {
        s.prepared = true;
        waveOutWrite(s.h, &s.hdr, sizeof s.hdr);
    }
}

static void playSong(int id, bool finite) {
    mciClose();
    musStopWave();
    strmClose();
    if (id < 0 || id >= NSONGS) return;
    if (!songPcm[id]) makeSong(id);
    if (!songPcm[id]) return;
    if (!musBuf) musBuf = (int16_t*)HeapAlloc(GetProcessHeap(), 0, (size_t)MAXSONG * 2);
    if (!musBuf) return;
    if (!musOut) {
        WAVEFORMATEX f = pcmFormat();
        if (waveOutOpen(&musOut, WAVE_MAPPER, &f, (DWORD_PTR)GetCurrentThreadId(), 0, CALLBACK_THREAD) != MMSYSERR_NOERROR) { musOut = NULL; return; }
    }
    musSong = id;
    musFill();
    musPlaysLeft = finite ? imax(1, (SR * 70 + songLen[id] / 2) / songLen[id]) : -1;
    musInFlight = 0;
    for (WAVEHDR& h : musHdr) {
        __builtin_memset(&h, 0, sizeof h);
        h.lpData = (LPSTR)musBuf;
        h.dwBufferLength = (DWORD)songLen[id] * 2;
        waveOutPrepareHeader(musOut, &h, sizeof h);
    }
    musActive = true;
    waveOutRestart(musOut);
    for (WAVEHDR& h : musHdr) {
        if (!musPlaysLeft) break;
        if (musPlaysLeft > 0) --musPlaysLeft;
        waveOutWrite(musOut, &h, sizeof h);
        ++musInFlight;
    }
}

static void playFile(const wchar_t* path) {
    mciClose();
    musStopWave();
    strmClose();
    wchar_t c[MAX_PATH + 96];
    const bool midi = wends(path, L".mid") || wends(path, L".midi");
    if (!midi && strmStart(path)) return;
    wsprintfW(c, L"open \"%s\" type %s alias fmmus", path, midi ? L"sequencer" : L"mpegvideo");
    if (mciSendStringW(c, NULL, 0, NULL) != 0) { PostMessageW(audioNotify, WM_APP_TRACKEND, 1, 0); return; }
    mciOpen = true;
    mciVolume();
    if (mciSendStringW(L"play fmmus notify", NULL, 0, mciWnd) != 0) { mciClose(); PostMessageW(audioNotify, WM_APP_TRACKEND, 1, 0); }
}

static LRESULT CALLBACK AudioWndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == MM_MCINOTIFY) {
        if (wp == MCI_NOTIFY_SUCCESSFUL && mciOpen) { mciClose(); PostMessageW(audioNotify, WM_APP_TRACKEND, 0, 0); }
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

static DWORD WINAPI audioMain(LPVOID) {
    MSG m;
    PeekMessageW(&m, NULL, WM_USER, WM_USER, PM_NOREMOVE);
    SetEvent(audioReady);
    CoInitializeEx(NULL, COINIT_MULTITHREADED);
    WNDCLASSW wc = {};
    wc.lpfnWndProc = AudioWndProc;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.lpszClassName = L"FastMinesAudio";
    RegisterClassW(&wc);
    mciWnd = CreateWindowExW(0, wc.lpszClassName, NULL, 0, 0, 0, 0, 0, HWND_MESSAGE, NULL, wc.hInstance, NULL);
    for (int i = 0; i < NSFX; ++i) makeSfx(i);
    WAVEFORMATEX f = pcmFormat();
    for (Voice& v : voices)
        if (waveOutOpen(&v.h, WAVE_MAPPER, &f, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) v.h = NULL;
    while (GetMessageW(&m, NULL, 0, 0) > 0) {
        if (m.hwnd) { DispatchMessageW(&m); continue; }
        switch (m.message) {
        case AC_SFX: playSfx((int)m.wParam); break;
        case AC_BUILTIN: playSong((int)m.wParam, m.lParam != 0); break;
        case AC_FILE: {
            wchar_t* p = (wchar_t*)m.lParam;
            if (p) { playFile(p); HeapFree(GetProcessHeap(), 0, p); }
            break;
        }
        case AC_STOP: mciClose(); musStopWave(); strmClose(); break;
        case AC_SETSND: {
            wchar_t* p = (wchar_t*)m.lParam;
            slotSet((int)m.wParam, p);
            if (p) HeapFree(GetProcessHeap(), 0, p);
            break;
        }
        case AC_PLAYSND: slotPlay((int)m.wParam, (int)m.lParam); break;
        case AC_PAUSE:
            if (strmActive && strmOut) waveOutPause(strmOut);
            else if (mciOpen) mciSendStringW(L"pause fmmus", NULL, 0, NULL);
            else if (musOut && musActive) waveOutPause(musOut);
            break;
        case AC_RESUME:
            if (strmActive && strmOut) waveOutRestart(strmOut);
            else if (mciOpen) mciSendStringW(L"resume fmmus", NULL, 0, NULL);
            else if (musOut && musActive) waveOutRestart(musOut);
            break;
        case AC_MVOL: musVolA = (int)m.wParam; musFill(); mciVolume(); break;
        case AC_SVOL: sfxGain = (float)(int)m.wParam / 100.0f; break;
        case AC_FINITE:
            if (musActive && musSong >= 0) musPlaysLeft = m.wParam ? imax(0, imin(musPlaysLeft, 1)) : -1;
            break;
        case MM_WOM_DONE:
            if ((WAVEHDR*)m.lParam >= strmHdr && (WAVEHDR*)m.lParam < strmHdr + STRM_BUFS) {
                if (!strmActive) break;
                WAVEHDR* h = (WAVEHDR*)m.lParam;
                if (strmFill(*h, (int)(h - strmHdr))) break;
                if (--strmInFlight <= 0) {
                    strmClose();
                    PostMessageW(audioNotify, WM_APP_TRACKEND, 0, 0);
                }
                break;
            }
            if (musActive && musOut) {
                WAVEHDR* h = (WAVEHDR*)m.lParam;
                if (h != &musHdr[0] && h != &musHdr[1]) break;
                if (musPlaysLeft) {
                    if (musPlaysLeft > 0) --musPlaysLeft;
                    waveOutWrite(musOut, h, sizeof *h);
                } else if (--musInFlight <= 0) {
                    musActive = false;
                    PostMessageW(audioNotify, WM_APP_TRACKEND, 0, 0);
                }
            }
            break;
        case AC_QUIT:
            mciClose();
            musStopWave();
            strmClose();
            if (strmOut) waveOutClose(strmOut);
            for (Slot& s : slots) slotFree(s);
            if (musOut) waveOutClose(musOut);
            for (Voice& v : voices) if (v.h) { waveOutReset(v.h); if (v.prepared) waveOutUnprepareHeader(v.h, &v.hdr, sizeof v.hdr); waveOutClose(v.h); }
            return 0;
        }
    }
    return 0;
}

static void audioStart(HWND notify, int sfxPct, int mvol) {
    audioNotify = notify;
    sfxGain = sfxPct / 100.0f;
    musVolA = mvol;
    audioReady = CreateEventW(NULL, TRUE, FALSE, NULL);
    audioThread = CreateThread(NULL, 0, audioMain, NULL, 0, &audioTid);
    if (audioThread) WaitForSingleObject(audioReady, 1000);
    else audioTid = 0;
}
static void audioPost(UINT msg, WPARAM wp = 0, LPARAM lp = 0) {
    if (!audioTid || !PostThreadMessageW(audioTid, msg, wp, lp)) {
        if ((msg == AC_FILE || msg == AC_SETSND) && lp) HeapFree(GetProcessHeap(), 0, (void*)lp);
    }
}
static void audioStop() {
    if (!audioThread) return;
    audioPost(AC_QUIT);
    WaitForSingleObject(audioThread, 800);
}
