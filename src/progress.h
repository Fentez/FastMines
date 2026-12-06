#pragma once

enum Cat { CAT_THEME, CAT_DEATH, CAT_MUSIC, CAT_FX, CAT_EXTRA, NCATS };
enum { X_ULTRA, X_MUSIC, X_EDITOR, X_SOUNDS, X_GIFS, NEXTRA };
struct Item { uint8_t cat, idx; int price, lvl; bool grant; const wchar_t* name; const wchar_t* en; };
static const wchar_t* iname(const Item& it) { return langEn ? it.en : it.name; }
static const Item ITEMS[] = {
    { CAT_THEME, 0, 0, 1, false, L"Графіт", L"Graphite" },
    { CAT_THEME, 1, 100, 1, false, L"Світлий", L"Light" },
    { CAT_THEME, 2, 0, 3, true, L"Ліс", L"Forest" },
    { CAT_THEME, 3, 250, 5, false, L"Океан", L"Ocean" },
    { CAT_THEME, 4, 400, 7, false, L"Неон", L"Neon" },
    { CAT_THEME, 5, 0, 8, true, L"Захід сонця", L"Sunset" },
    { CAT_THEME, 6, 1000, 10, false, L"Золото", L"Gold" },
    { CAT_THEME, 8, 350, 4, false, L"Арктика", L"Arctic" },
    { CAT_THEME, 7, 600, 9, false, L"Лава", L"Lava" },
    { CAT_THEME, 9, 0, 12, true, L"Цукерка", L"Candy" },
    { CAT_THEME, 10, 0, 1, false, L"Своя тема", L"Custom theme" },
    { CAT_DEATH, 0, 0, 1, false, L"Бабах", L"Kaboom" },
    { CAT_DEATH, 1, 80, 1, false, L"Глухий удар", L"Thud" },
    { CAT_DEATH, 2, 150, 3, false, L"8-біт", L"8-bit" },
    { CAT_DEATH, 3, 200, 4, false, L"Скло", L"Glass" },
    { CAT_DEATH, 4, 0, 6, true, L"Мультяшний", L"Cartoon" },
    { CAT_DEATH, 5, 250, 5, false, L"Ґонг", L"Gong" },
    { CAT_DEATH, 6, 300, 7, false, L"Лазер", L"Laser" },
    { CAT_DEATH, 7, 0, 11, true, L"Кулька", L"Balloon" },
    { CAT_MUSIC, 0, 0, 1, false, L"Сапер-фанк", L"Mine Funk" },
    { CAT_MUSIC, 1, 150, 2, false, L"Нічний ліс", L"Night Forest" },
    { CAT_MUSIC, 2, 0, 4, true, L"Паніка", L"Panic" },
    { CAT_MUSIC, 3, 300, 6, false, L"Пікселі", L"Pixels" },
    { CAT_MUSIC, 4, 200, 3, false, L"Лоу-фай дощ", L"Lo-fi Rain" },
    { CAT_MUSIC, 5, 0, 5, true, L"Зорі", L"Stars" },
    { CAT_FX, 0, 0, 1, false, L"Сталь", L"Steel" },
    { CAT_FX, 1, 120, 3, false, L"Кришталь", L"Crystal" },
    { CAT_FX, 2, 350, 6, false, L"Золото", L"Gold" },
    { CAT_FX, 3, 0, 9, true, L"Блискавка", L"Lightning" },
    { CAT_FX, 4, 500, 8, false, L"Полум'я", L"Flame" },
    { CAT_FX, 5, 800, 12, false, L"Отрута", L"Poison" },
    { CAT_EXTRA, X_ULTRA, 5000, 2, false, L"Ultrakill mode", L"Ultrakill mode" },
    { CAT_EXTRA, X_MUSIC, 400, 1, false, L"Свої треки", L"Own tracks" },
    { CAT_EXTRA, X_EDITOR, 800, 3, false, L"Редактор тем", L"Theme editor" },
    { CAT_EXTRA, X_SOUNDS, 500, 2, false, L"Свої звуки", L"Own sounds" },
    { CAT_EXTRA, X_GIFS, 700, 3, false, L"Свої гіфки", L"Own GIFs" },
};
enum { NITEMS = sizeof ITEMS / sizeof *ITEMS };
static const wchar_t* CAT_KEYS[NCATS] = { L"theme", L"death", L"music", L"fx", L"extra" };
static const wchar_t* CAT_NAMES_[2][NCATS] = {
    {L"Теми", L"Звуки смерті", L"Музика", L"Парирування", L"Особливе"},
    {L"Themes", L"Death sounds", L"Music", L"Parry", L"Special"},
};
#define CAT_NAMES (CAT_NAMES_[langEn])
static const int MODE_LEVEL[NMODES] = { 1, 2, 4, 2, 1 };

static const Item* findItem(int cat, int idx) {
    for (const Item& it : ITEMS) if (it.cat == cat && it.idx == idx) return &it;
    return nullptr;
}

static int64_t xpTotal() { return kvInt(profKv, L"xp", 0); }
static int64_t coins() { return kvInt(profKv, L"coins", 0); }
static int xpNeed(int lvl) { return 50 + 25 * lvl; }
static int levelOf(int64_t xp, int* into = nullptr, int* need = nullptr) {
    int l = 1;
    while (xp >= xpNeed(l) && l < 999) { xp -= xpNeed(l); ++l; }
    if (into) *into = (int)xp;
    if (need) *need = xpNeed(l);
    return l;
}
static int playerLevel() { return levelOf(xpTotal()); }

static bool owns(int cat, int idx) {
    const Item* it = findItem(cat, idx);
    if (!it) return false;
    if (cat == CAT_THEME && idx == CUSTOM_THEME) return owns(CAT_EXTRA, X_EDITOR);
    if (it->price == 0 && !it->grant) return true;
    if (it->grant) return playerLevel() >= it->lvl;
    wchar_t k[24];
    wsprintfW(k, L"own.%s", CAT_KEYS[cat]);
    return (kvInt(profKv, k, 0) >> idx) & 1;
}
static int equipped(int cat) {
    wchar_t k[24];
    wsprintfW(k, L"eq.%s", CAT_KEYS[cat]);
    const int v = (int)kvInt(profKv, k, 0);
    return owns(cat, v) ? v : 0;
}
static void setEquipped(int cat, int idx) {
    wchar_t k[24];
    wsprintfW(k, L"eq.%s", CAT_KEYS[cat]);
    kvSetInt(profKv, k, idx);
}
static bool buyItem(int cat, int idx) {
    const Item* it = findItem(cat, idx);
    if (!it || owns(cat, idx) || it->grant || playerLevel() < it->lvl || coins() < it->price) return false;
    kvAdd(profKv, L"coins", -it->price);
    wchar_t k[24];
    wsprintfW(k, L"own.%s", CAT_KEYS[cat]);
    kvSetInt(profKv, k, kvInt(profKv, k, 0) | (1ll << idx));
    return true;
}
static bool modeUnlocked(int m) { return playerLevel() >= MODE_LEVEL[m] && (m != ULTRAKILL || owns(CAT_EXTRA, X_ULTRA)); }

static void unlockText(int lvl, wchar_t* out) {
    out[0] = 0;
    for (int m = 1; m < NMODES; ++m)
        if (MODE_LEVEL[m] == lvl && m != ULTRAKILL) { wcat(out, T(L"режим «", L"mode “")); wcat(out, MODE_NAMES[m]); wcat(out, T(L"»; ", L"”; ")); }
    for (const Item& it : ITEMS) {
        if (it.lvl != lvl || (it.price == 0 && !it.grant)) continue;
        wcat(out, it.grant ? T(L"подарунок: ", L"gift: ") : T(L"у магазині: ", L"in shop: "));
        wcat(out, iname(it));
        wcat(out, L" ("); wcat(out, CAT_NAMES[it.cat]); wcat(out, L"); ");
    }
    const int n = wlen(out);
    if (n >= 2) out[n - 2] = 0;
}

static int levelCategory(int diff) { return diff < 3 ? diff : 3; }
static void bestKeyFor(wchar_t* b, int md, int diff, int w, int h, int m) {
    if (diff < 3) wsprintfW(b, L"best.%d.%d", md, diff);
    else wsprintfW(b, L"best.%d.%dx%dx%d", md, w, h, m);
}
static void statKey(wchar_t* b, int md, int cat, const wchar_t* f) { wsprintfW(b, L"s.%d.%d.%s", md, cat, f); }
static int64_t statGet(int md, int cat, const wchar_t* f) { wchar_t k[32]; statKey(k, md, cat, f); return kvInt(profKv, k, 0); }
static void statSet(int md, int cat, const wchar_t* f, int64_t v) { wchar_t k[32]; statKey(k, md, cat, f); kvSetInt(profKv, k, v); }
static void statAdd(int md, int cat, const wchar_t* f, int64_t d) { statSet(md, cat, f, statGet(md, cat, f) + d); }

struct Summary {
    bool show, won, record, assisted, levelUp;
    int reason;
    int64_t ms;
    int bv, bvDone, clicks, coins, xp, lvlBefore, lvlAfter, escBonus, parries, parryXp;
    int64_t games, wins, streak, bestStreak;
    wchar_t unlock[256];
};
static Summary sum;

static void recordAbandon(int md, int diff) {
    const int c = levelCategory(diff);
    statAdd(md, c, L"g", 1);
    statAdd(md, c, L"cl", clicksL + clicksR + clicksC);
    statSet(md, c, L"cs", 0);
}

static void recordGame(int md, int diff, bool won, bool assisted) {
    const int c = levelCategory(diff);
    Summary& s = sum;
    __builtin_memset(&s, 0, sizeof s);
    s.won = won; s.reason = lossReason; s.ms = finalMs; s.assisted = assisted;
    s.bv = bbbv;
    s.bvDone = won ? bbbv : bbbv - calc3bv(true);
    s.clicks = clicksL + clicksR + clicksC;
    s.parries = parryUsed;
    s.lvlBefore = playerLevel();

    const double dens = (double)M / N;
    const double factor = dmin(2.0, 0.5 + 3.0 * dens);
    const double base = bbbv * factor;
    double cn, xp;
    if (won) {
        cn = base / 2 + 1;
        xp = base + 10;
        if (md == RUSH) { cn *= 1.5; xp *= 1.3; }
        if (md == PARRYMODE) { cn *= 1.15; xp *= 1.1; }
        if (md == ULTRAKILL) { cn *= 1.3; xp *= 1.25; }
        if (md == RUSH && escape) s.escBonus = (int)(escLeft() > 0 ? escLeft() / 1000 : 0);
    } else {
        const double frac = bbbv ? (double)s.bvDone / bbbv : 0;
        cn = base / 2 * frac * 0.3;
        xp = base * frac * 0.4;
    }
    if (assisted) { cn *= 0.3; xp *= 0.3; }
    s.coins = (int)(cn + 0.5) + s.escBonus;
    s.parryXp = parryUsed * (md == ULTRAKILL ? 4 : 6);
    s.xp = (int)(xp + 0.5) + s.parryXp;

    statAdd(md, c, L"g", 1);
    statAdd(md, c, L"cl", s.clicks);
    if (won) {
        statAdd(md, c, L"w", 1);
        statAdd(md, c, L"wt", finalMs);
        statAdd(md, c, L"wb", bbbv);
        const int64_t st = statGet(md, c, L"cs") + 1;
        statSet(md, c, L"cs", st);
        if (st > statGet(md, c, L"bs")) statSet(md, c, L"bs", st);
        if (!assisted) {
            wchar_t k[48];
            bestKeyFor(k, md, diff, W, H, M);
            const int64_t prev = kvInt(profKv, k, 0);
            if (!prev || finalMs < prev) { kvSetInt(profKv, k, finalMs); s.record = true; }
            if (finalMs > 0) {
                const int64_t bvs = (int64_t)bbbv * 100000 / finalMs;
                if (bvs > statGet(md, c, L"bv")) statSet(md, c, L"bv", bvs);
            }
        }
    } else statSet(md, c, L"cs", 0);
    s.games = statGet(md, c, L"g");
    s.wins = statGet(md, c, L"w");
    s.streak = statGet(md, c, L"cs");
    s.bestStreak = statGet(md, c, L"bs");

    kvAdd(profKv, L"coins", s.coins);
    kvAdd(profKv, L"earned", s.coins);
    kvAdd(profKv, L"xp", s.xp);
    s.lvlAfter = playerLevel();
    if (s.lvlAfter > s.lvlBefore) {
        s.levelUp = true;
        int bonus = 0;
        wchar_t part[256];
        for (int l = s.lvlBefore + 1; l <= s.lvlAfter; ++l) {
            bonus += 25 + 10 * l;
            unlockText(l, part);
            if (part[0] && wlen(s.unlock) + wlen(part) < 240) {
                if (s.unlock[0]) wcat(s.unlock, L"; ");
                wcat(s.unlock, part);
            }
        }
        kvAdd(profKv, L"coins", bonus);
        kvAdd(profKv, L"earned", bonus);
        s.coins += bonus;
    }
    s.show = kvInt(profKv, L"summary", 1) != 0;
}
