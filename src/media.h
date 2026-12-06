#pragma once
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>

typedef HRESULT(WINAPI* PfnMFStartup)(ULONG, DWORD);
typedef HRESULT(WINAPI* PfnMFCreateMediaType)(IMFMediaType**);
typedef HRESULT(WINAPI* PfnMFCreateReader)(LPCWSTR, IMFAttributes*, IMFSourceReader**);
static PfnMFCreateMediaType pMFCreateMediaType;
static PfnMFCreateReader pMFCreateReader;
static INIT_ONCE mfOnce = INIT_ONCE_STATIC_INIT;
static bool mfOk;

static BOOL CALLBACK mfInit(PINIT_ONCE, PVOID, PVOID*) {
    HMODULE p = LoadLibraryW(L"mfplat.dll"), r = LoadLibraryW(L"mfreadwrite.dll");
    if (!p || !r) return TRUE;
    PfnMFStartup st = (PfnMFStartup)(void*)GetProcAddress(p, "MFStartup");
    pMFCreateMediaType = (PfnMFCreateMediaType)(void*)GetProcAddress(p, "MFCreateMediaType");
    pMFCreateReader = (PfnMFCreateReader)(void*)GetProcAddress(r, "MFCreateSourceReaderFromURL");
    mfOk = st && pMFCreateMediaType && pMFCreateReader && SUCCEEDED(st(MF_VERSION, MFSTARTUP_LITE));
    return TRUE;
}
static bool mfReady() {
    InitOnceExecuteOnce(&mfOnce, mfInit, NULL, NULL);
    return mfOk;
}

static uint8_t* readWhole(const wchar_t* path, int* size, int cap) {
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return nullptr;
    LARGE_INTEGER sz;
    uint8_t* b = nullptr;
    if (GetFileSizeEx(f, &sz) && sz.QuadPart > 0 && sz.QuadPart <= cap) {
        b = (uint8_t*)HeapAlloc(GetProcessHeap(), 0, (size_t)sz.QuadPart);
        DWORD got = 0;
        if (b && (!ReadFile(f, b, (DWORD)sz.QuadPart, &got, NULL) || got != (DWORD)sz.QuadPart)) { HeapFree(GetProcessHeap(), 0, b); b = nullptr; }
        if (b) *size = (int)sz.QuadPart;
    }
    CloseHandle(f);
    return b;
}

struct ADec {
    Vorb* vb;
    uint8_t* file;
    IMFSourceReader* rd;
    int rate, ch, srcCh;
    int16_t* pend;
    int pendN, pendPos, pendCap;
    bool eof;
};

static void adClose(ADec* d) {
    if (!d) return;
    if (d->vb) vbClose(d->vb);
    if (d->file) HeapFree(GetProcessHeap(), 0, d->file);
    if (d->rd) d->rd->Release();
    if (d->pend) HeapFree(GetProcessHeap(), 0, d->pend);
    HeapFree(GetProcessHeap(), 0, d);
}

static bool adOpenMF(ADec* d, const wchar_t* path) {
    if (!mfReady()) return false;
    IMFSourceReader* rd = nullptr;
    if (FAILED(pMFCreateReader(path, NULL, &rd)) || !rd) return false;
    rd->SetStreamSelection((DWORD)MF_SOURCE_READER_ALL_STREAMS, FALSE);
    rd->SetStreamSelection((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, TRUE);
    IMFMediaType* mt = nullptr;
    bool ok = SUCCEEDED(pMFCreateMediaType(&mt)) && mt;
    if (ok) {
        mt->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
        mt->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
        mt->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
        ok = SUCCEEDED(rd->SetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, NULL, mt));
        mt->Release();
        mt = nullptr;
    }
    UINT32 rate = 0, ch = 0, bits = 0;
    if (ok && SUCCEEDED(rd->GetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, &mt)) && mt) {
        mt->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, &rate);
        mt->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS, &ch);
        mt->GetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, &bits);
        mt->Release();
    } else ok = false;
    if (!ok || rate < 4000 || rate > 384000 || ch < 1 || ch > 8 || bits != 16) { rd->Release(); return false; }
    d->rd = rd;
    d->rate = (int)rate;
    d->srcCh = (int)ch;
    d->ch = ch > 1 ? 2 : 1;
    return true;
}

static ADec* adOpen(const wchar_t* path) {
    ADec* d = (ADec*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(ADec));
    if (!d) return nullptr;
    int size = 0;
    uint8_t* head = nullptr;
    {
        HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (f == INVALID_HANDLE_VALUE) { adClose(d); return nullptr; }
        uint8_t sig[4] = {};
        DWORD got = 0;
        ReadFile(f, sig, 4, &got, NULL);
        CloseHandle(f);
        if (got == 4 && sig[0] == 'O' && sig[1] == 'g' && sig[2] == 'g' && sig[3] == 'S') head = sig;
    }
    if (head) {
        d->file = readWhole(path, &size, 512 << 20);
        if (d->file) d->vb = vbOpen(d->file, size);
        if (d->vb) {
            d->rate = d->vb->rate;
            d->ch = d->vb->outCh;
            return d;
        }
        if (d->file) { HeapFree(GetProcessHeap(), 0, d->file); d->file = nullptr; }
    }
    if (adOpenMF(d, path)) return d;
    adClose(d);
    return nullptr;
}

static bool adPull(ADec* d) {
    while (!d->eof) {
        DWORD flags = 0;
        IMFSample* s = nullptr;
        if (FAILED(d->rd->ReadSample((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, NULL, &flags, NULL, &s))) { d->eof = true; break; }
        if (flags & MF_SOURCE_READERF_ENDOFSTREAM) d->eof = true;
        if (!s) continue;
        IMFMediaBuffer* mb = nullptr;
        bool any = false;
        if (SUCCEEDED(s->ConvertToContiguousBuffer(&mb)) && mb) {
            BYTE* p = nullptr;
            DWORD len = 0;
            if (SUCCEEDED(mb->Lock(&p, NULL, &len)) && p) {
                const int sc = d->srcCh, oc = d->ch, frames = (int)(len / 2 / (DWORD)sc);
                if (frames > d->pendCap) {
                    int16_t* n = (int16_t*)(d->pend ? HeapReAlloc(GetProcessHeap(), 0, d->pend, (size_t)frames * oc * 2) : HeapAlloc(GetProcessHeap(), 0, (size_t)frames * oc * 2));
                    if (n) { d->pend = n; d->pendCap = frames; }
                }
                const int16_t* src = (const int16_t*)p;
                const int fr = imin(frames, d->pendCap);
                for (int t = 0; t < fr; ++t) {
                    const int16_t* q = src + t * sc;
                    if (sc <= 2) {
                        d->pend[t * oc] = q[0];
                        if (oc == 2) d->pend[t * oc + 1] = q[1];
                    } else {
                        int l = q[0], r = q[1];
                        if (sc >= 3) { l += q[2] * 7 / 10; r += q[2] * 7 / 10; }
                        if (sc >= 5) { l += q[sc - 2] * 6 / 10; r += q[sc - 1] * 6 / 10; }
                        l = l * 6 / 10; r = r * 6 / 10;
                        d->pend[t * 2] = (int16_t)iclamp(l, -32768, 32767);
                        d->pend[t * 2 + 1] = (int16_t)iclamp(r, -32768, 32767);
                    }
                }
                d->pendN = fr;
                d->pendPos = 0;
                any = fr > 0;
                mb->Unlock();
            }
            mb->Release();
        }
        s->Release();
        if (any) return true;
    }
    return false;
}

static int adRead(ADec* d, int16_t* dst, int frames) {
    if (d->vb) return vbRead16(d->vb, dst, frames);
    int got = 0;
    const int oc = d->ch;
    while (got < frames) {
        if (d->pendPos < d->pendN) {
            const int k = imin(d->pendN - d->pendPos, frames - got);
            __builtin_memcpy(dst + got * oc, d->pend + d->pendPos * oc, (size_t)k * oc * 2);
            d->pendPos += k;
            got += k;
            continue;
        }
        if (!adPull(d)) break;
    }
    return got;
}

struct PcmClip { int16_t* pcm; int frames, rate, ch; };
static bool adDecodeAll(const wchar_t* path, int maxSec, PcmClip* out) {
    out->pcm = nullptr;
    out->frames = 0;
    ADec* d = adOpen(path);
    if (!d) return false;
    const int cap = d->rate * maxSec;
    int16_t* b = (int16_t*)HeapAlloc(GetProcessHeap(), 0, (size_t)cap * d->ch * 2);
    int n = 0;
    if (b) {
        while (n < cap) {
            const int k = adRead(d, b + n * d->ch, imin(8192, cap - n));
            if (k <= 0) break;
            n += k;
        }
        const int fade = imin(n, d->rate / 50);
        if (n >= cap)
            for (int t = 0; t < fade; ++t)
                for (int c = 0; c < d->ch; ++c) {
                    int16_t& v = b[(n - 1 - t) * d->ch + c];
                    v = (int16_t)(v * t / fade);
                }
    }
    out->rate = d->rate;
    out->ch = d->ch;
    adClose(d);
    if (!b || n <= 0) { if (b) HeapFree(GetProcessHeap(), 0, b); return false; }
    out->pcm = b;
    out->frames = n;
    return true;
}

static bool adProbe(const wchar_t* path) {
    ADec* d = adOpen(path);
    if (!d) return false;
    int16_t tmp[512 * 2];
    const bool ok = adRead(d, tmp, 512) > 0;
    adClose(d);
    return ok;
}
