#pragma once
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <stdint.h>
#ifdef MINES_TEST
#include <stdio.h>
#else
#include <mmsystem.h>
#include <shellapi.h>
#endif

static inline int imax(int a, int b) { return a > b ? a : b; }
static inline int imin(int a, int b) { return a < b ? a : b; }
static inline int iclamp(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static inline double dmin(double a, double b) { return a < b ? a : b; }
static inline double dmax(double a, double b) { return a > b ? a : b; }

static bool langEn;
static inline const wchar_t* T(const wchar_t* uk, const wchar_t* en) { return langEn ? en : uk; }

#ifndef MINES_TEST
extern "C" void* memset(void* d, int c, size_t n) {
    void* r = d;
    __asm__ volatile("rep stosb" : "+D"(d), "+c"(n) : "a"(c) : "memory");
    return r;
}
extern "C" void* memcpy(void* d, const void* s, size_t n) {
    void* r = d;
    __asm__ volatile("rep movsb" : "+D"(d), "+S"(s), "+c"(n) : : "memory");
    return r;
}
extern "C" void* memmove(void* d, const void* s, size_t n) {
    if (d <= s || (const char*)s + n <= (char*)d) return memcpy(d, s, n);
    void* r = d;
    char* dd = (char*)d + n - 1;
    const char* ss = (const char*)s + n - 1;
    __asm__ volatile("std\n\trep movsb\n\tcld" : "+D"(dd), "+S"(ss), "+c"(n) : : "memory");
    return r;
}
#endif

static int wcmp(const wchar_t* a, const wchar_t* b) {
    while (*a && *a == *b) ++a, ++b;
    return *a - *b;
}
static int wlen(const wchar_t* s) { int n = 0; while (s[n]) ++n; return n; }
static void wcpy(wchar_t* d, const wchar_t* s) { while ((*d++ = *s++)) {} }
static void wcpyn(wchar_t* d, const wchar_t* s, int cap) {
    int i = 0;
    for (; i < cap - 1 && s[i]; ++i) d[i] = s[i];
    d[i] = 0;
}
static void wcat(wchar_t* d, const wchar_t* s) { wcpy(d + wlen(d), s); }
static bool wends(const wchar_t* s, const wchar_t* e) {
    const int a = wlen(s), b = wlen(e);
    if (b > a) return false;
    for (int i = 0; i < b; ++i) {
        wchar_t x = s[a - b + i], y = e[i];
        if (x >= 'A' && x <= 'Z') x += 32;
        if (y >= 'A' && y <= 'Z') y += 32;
        if (x != y) return false;
    }
    return true;
}
static int64_t wtoi(const wchar_t* s) {
    while (*s == ' ') ++s;
    bool neg = *s == '-';
    if (neg || *s == '+') ++s;
    int64_t v = 0;
    while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0');
    return neg ? -v : v;
}

static float sin01(float p) {
    p -= (float)(int)p;
    if (p < 0) p += 1.0f;
    const float x = 2.0f * p - 1.0f;
    const float ax = x < 0 ? -x : x;
    float s = 4.0f * x * (1.0f - ax);
    const float as = s < 0 ? -s : s;
    s = 0.225f * (s * as - s) + s;
    return -s;
}
