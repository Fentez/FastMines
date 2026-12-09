#pragma once
#include <commdlg.h>

enum { ID_NEW = 100, ID_L0 = 101, ID_L1, ID_L2, ID_L3, ID_STATS = 110, ID_HELP, ID_SHOP, ID_PROFILE, ID_EXIT = 199 };
enum { ID_SCALE_INFO = 120, ID_ZOOM_IN, ID_ZOOM_OUT, ID_ZOOM_RESET, ID_FULLSCREEN, ID_HINTS, ID_MUSICBOX, ID_SUMMARY, ID_SCALE_P0 = 130 };
enum { ID_MODE0 = 140, ID_SFX0 = 150, ID_MUS_PLAY = 160, ID_MUS_NEXT, ID_MUS_STOP, ID_SETTINGS = 170, ID_NEWWORLD, ID_BUYPARRY, ID_HOME, ID_LANG };
enum { TIMER_ID = 1, TOAST_ID = 3, WM_APP_SAVE = WM_APP + 21, WM_APP_SOLVE = WM_APP + 22 };
static const int SCALE_STEPS[] = { 50, 60, 70, 80, 90, 100, 110, 125, 150, 175, 200, 250, 300 };
static const int SCALE_PRESETS[] = { 75, 100, 125, 150, 200 };
enum { NSTEPS = sizeof SCALE_STEPS / sizeof *SCALE_STEPS, NPRESETS = sizeof SCALE_PRESETS / sizeof *SCALE_PRESETS };
static const wchar_t* SFX_NAMES_[2][4] = {
    {L"Звуки: вимкнено", L"Звуки: тихо", L"Звуки: середньо", L"Звуки: голосно"},
    {L"Sounds: off", L"Sounds: quiet", L"Sounds: medium", L"Sounds: loud"},
};
#define SFX_NAMES (SFX_NAMES_[langEn])

static HMENU mainMenu, gameMenu, viewMenu, soundMenu, modeMenu;
static bool savePosted, solvePosted;
static int64_t lastTickSec = -1, overlayAt;
static int timerMs;
enum { OVERLAY_DELAY = 200 };

static void gameTimer(int ms) {
    if (ms == timerMs) return;
    timerMs = ms;
    if (ms) SetTimer(hwnd, TIMER_ID, (UINT)ms, NULL);
    else KillTimer(hwnd, TIMER_ID);
}

static void scheduleSave() {
    if (savePosted || !hwnd) return;
    savePosted = true;
    PostMessageW(hwnd, WM_APP_SAVE, 0, 0);
}
static void requestSolve() {
    if (!hintsOn || state != PLAYING || solvePosted || mode == ENDLESS) return;
    solvePosted = true;
    PostMessageW(hwnd, WM_APP_SOLVE, 0, 0);
}

static void setTitle() {
    wchar_t t[96];
    wsprintfW(t, T(L"Сапер — %s · %s", L"FastMines — %s · %s"), MODE_NAMES[mode], profName);
    SetWindowTextW(hwnd, t);
}

static void updateMenus() {
    if (!gameMenu) return;
    CheckMenuRadioItem(gameMenu, ID_L0, ID_L3, ID_L0 + diff, MF_BYCOMMAND);
    for (int m = 0; m < NMODES; ++m) {
        wchar_t t[64];
        if (modeUnlocked(m)) wsprintfW(t, L"%s\tF%d", MODE_NAMES[m], 5 + m);
        else if (m == ULTRAKILL && playerLevel() >= MODE_LEVEL[m]) wsprintfW(t, T(L"%s (магазин)\tF%d", L"%s (shop)\tF%d"), MODE_NAMES[m], 5 + m);
        else wsprintfW(t, T(L"%s (з рівня %d)\tF%d", L"%s (from level %d)\tF%d"), MODE_NAMES[m], MODE_LEVEL[m], 5 + m);
        ModifyMenuW(modeMenu, ID_MODE0 + m, MF_BYCOMMAND | MF_STRING | (modeUnlocked(m) ? 0 : MF_GRAYED), ID_MODE0 + m, t);
    }
    CheckMenuRadioItem(modeMenu, ID_MODE0, ID_MODE0 + NMODES - 1, ID_MODE0 + mode, MF_BYCOMMAND);
    const UINT inf = mode == ENDLESS ? MF_ENABLED : MF_GRAYED;
    EnableMenuItem(gameMenu, ID_NEWWORLD, MF_BYCOMMAND | inf);
    EnableMenuItem(gameMenu, ID_BUYPARRY, MF_BYCOMMAND | inf);
    EnableMenuItem(gameMenu, ID_HOME, MF_BYCOMMAND | inf);
    for (int k = ID_L0; k <= ID_L3; ++k) EnableMenuItem(gameMenu, k, MF_BYCOMMAND | (mode == ENDLESS ? MF_GRAYED : MF_ENABLED));
    CheckMenuRadioItem(soundMenu, ID_SFX0, ID_SFX0 + 3, ID_SFX0 + sfxLevel, MF_BYCOMMAND);
    ModifyMenuW(soundMenu, ID_MUS_PLAY, MF_BYCOMMAND | MF_STRING, ID_MUS_PLAY, musPlaying && !musPaused ? T(L"Музика: пауза\tCtrl+M", L"Music: pause\tCtrl+M") : T(L"Музика: грати\tCtrl+M", L"Music: play\tCtrl+M"));
    CheckMenuItem(viewMenu, ID_HINTS, MF_BYCOMMAND | (hintsOn ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(viewMenu, ID_MUSICBOX, MF_BYCOMMAND | (musicOpen ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(viewMenu, ID_SUMMARY, MF_BYCOMMAND | (kvInt(profKv, L"summary", 1) ? MF_CHECKED : MF_UNCHECKED));
    wchar_t t[48];
    wsprintfW(t, T(L"Масштаб: %d%%", L"Zoom: %d%%"), scalePct);
    ModifyMenuW(viewMenu, ID_SCALE_INFO, MF_BYCOMMAND | MF_STRING | MF_GRAYED, ID_SCALE_INFO, t);
    for (int k = 0; k < NPRESETS; ++k)
        CheckMenuItem(viewMenu, ID_SCALE_P0 + k, MF_BYCOMMAND | (SCALE_PRESETS[k] == scalePct ? MF_CHECKED : MF_UNCHECKED));
}

static void refreshAll() {
    sideDirty = true;
    refresh();
    if (panelWnd) InvalidateRect(panelWnd, NULL, FALSE);
    updateMenus();
    scheduleSave();
}

static void abandonIfPlaying() {
    if ((state == PLAYING || state == PARRY) && clicksL + clicksR + clicksC > 0) {
        recordAbandon(mode, diff);
        saveProfPending = true;
        scheduleSave();
    }
}

static void newGame() {
    abandonIfPlaying();
    gameTimer(0);
    blastAt = whiffAt = -1;
    panicEnd();
    resetBoard();
    assisted = false;
    if (overlayOn) needFull = true;
    overlayOn = false;
    fxCell = -1;
    animClear();
    animReset = true;
    animOrigin = -1;
    gifAt[GIF_PARRY] = -1;
    if (mode == ENDLESS) { state = PLAYING; ivDirty = true; }
    lastTickSec = -1;
    for (int i = 0; i < N; ++i) probP[i] = 255;
    probApprox = probGeo = false;
    refresh();
}

static bool endlessBlock() {
    if (mode != ENDLESS) return false;
    toast(T(L"У нескінченному режимі поле без меж\nІнші режими — F5–F8", L"Endless mode has no board size\nOther modes — F5–F8"), 5);
    return true;
}
static void setLevel(int l) {
    if (endlessBlock()) return;
    abandonIfPlaying();
    diff = l;
    if (l < 3) setBoard(LEVELS[l].w, LEVELS[l].h, LEVELS[l].m);
    else setBoard(customW, customH, customM);
    kvSetInt(profKv, L"diff", l);
    saveProfPending = true;
    scheduleSave();
    hover = -1;
    state = READY;
    applyLayout(NULL);
    newGame();
    updateMenus();
}

static void toast(const wchar_t* t, int icon = 0) {
    wcpyn(toastMsg, t, 128);
    toastIcon = icon;
    toastOn = true;
    SetTimer(hwnd, TOAST_ID, 2600, NULL);
    sync();
}

static void setMode(int m) {
    if (!modeUnlocked(m)) {
        wchar_t t[128];
        if (m == ULTRAKILL && playerLevel() >= MODE_LEVEL[m])
            wsprintfW(t, T(L"Ultrakill mode продається в магазині\nВкладка «Особливе» · ◎ %d", L"Ultrakill mode is sold in the shop\n“Special” tab · ◎ %d"), findItem(CAT_EXTRA, X_ULTRA)->price);
        else wsprintfW(t, T(L"«%s» ще закрито\nВідкриється на рівні %d", L"“%s” is still locked\nUnlocks at level %d"), MODE_NAMES[m], MODE_LEVEL[m]);
        toast(t);
        return;
    }
    if (m == mode) return;
    abandonIfPlaying();
    const bool wasInf = mode == ENDLESS;
    if (wasInf) ivLeave();
    if (toastOn) { KillTimer(hwnd, TOAST_ID); toastOn = false; }
    state = READY;
    mode = (Mode)m;
    kvSetInt(profKv, L"mode", m);
    saveProfPending = true;
    setTitle();
    if (m == ENDLESS) {
        ivEnter();
        newGame();
        toast(T(L"Нескінченний режим\nКолесо — зум · WASD — камера · ⚔ у шапці — купити парирування", L"Endless mode\nWheel — zoom · WASD — camera · ⚔ in the header — buy a parry"), 5);
    } else if (wasInf) {
        setLevel(diff);
        return;
    } else newGame();
    updateMenus();
}

static void applyTheme() {
    loadCustomTheme();
    th = &THEMES[equipped(CAT_THEME)];
    applyAppMode();
    styleWindow(hwnd);
    styleWindow(panelWnd);
    fxKind = equipped(CAT_FX);
    hover = -1;
    applyLayout(NULL);
    needFull = true;
    sideDirty = true;
    refresh();
    if (panelWnd) InvalidateRect(panelWnd, NULL, FALSE);
}

static void applyProfile() {
    customW = (int)kvInt(profKv, L"customW", 20);
    customH = (int)kvInt(profKv, L"customH", 20);
    customM = (int)kvInt(profKv, L"customM", 60);
    clampCustom(customW, customH, customM);
    int m = (int)kvInt(profKv, L"mode", 0);
    if (m < 0 || m >= NMODES || !modeUnlocked(m)) m = CLASSIC;
    mode = (Mode)m;
    loadCustomTheme();
    th = &THEMES[equipped(CAT_THEME)];
    fxKind = equipped(CAT_FX);
    applyAppMode();
    styleWindow(hwnd);
    setTitle();
    mediaApply();
    const int d = iclamp((int)kvInt(profKv, L"diff", 0), 0, 3);
    if (mode == ENDLESS) {
        diff = d;
        ivEnter();
        newGame();
        updateMenus();
    } else setLevel(d);
    sideDirty = true;
}

static void switchProfile(const wchar_t* name) {
    abandonIfPlaying();
    if (mode == ENDLESS) ivLeave();
    gameTimer(0);
    resetBoard();
    saveProfNow();
    loadProfile(name);
    saveAppNow();
    hintsOn = false;
    applyProfile();
    if (panelWnd) InvalidateRect(panelWnd, NULL, FALSE);
}

static void setScale(int pct) {
    pct = iclamp(pct, SCALE_STEPS[0], SCALE_STEPS[NSTEPS - 1]);
    if (pct == scalePct) return;
    scalePct = pct;
    kvSetInt(appKv, L"scale", pct);
    saveAppPending = true;
    scheduleSave();
    hover = -1;
    applyLayout(NULL);
    updateMenus();
    refresh();
}
static void zoom(int dir) {
    if (dir > 0) { for (int k = 0; k < NSTEPS; ++k) if (SCALE_STEPS[k] > scalePct) { setScale(SCALE_STEPS[k]); return; } }
    else for (int k = NSTEPS - 1; k >= 0; --k) if (SCALE_STEPS[k] < scalePct) { setScale(SCALE_STEPS[k]); return; }
}

static void setFullscreen(bool on) {
    if (on == fullscreen) return;
    const LONG_PTR vis = GetWindowLongPtrW(hwnd, GWL_STYLE) & WS_VISIBLE;
    if (on) {
        prevPlace.length = sizeof prevPlace;
        GetWindowPlacement(hwnd, &prevPlace);
        fullscreen = true;
        SetWindowLongPtrW(hwnd, GWL_STYLE, WS_POPUP | vis);
    } else {
        fullscreen = false;
        SetWindowLongPtrW(hwnd, GWL_STYLE, STYLE | vis);
    }
    SetWindowPos(hwnd, NULL, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    if (!on) SetWindowPlacement(hwnd, &prevPlace);
    kvSetInt(appKv, L"fullscreen", on);
    saveAppPending = true;
    scheduleSave();
    hover = -1;
    applyLayout(NULL);
    refresh();
}

static void toggleHints() {
    hintsOn = !hintsOn;
    if (hintsOn && state == PLAYING) assisted = true;
    buildTiles();
    if (hintsOn) {
        if (state == PLAYING) { solveProbs(30); }
    }
    refresh();
    updateMenus();
}

static void toggleMusicPanel() {
    musicOpen = !musicOpen;
    if (musicOpen) scanMusic();
    sideScroll = 0;
    hoverSide = -1;
    kvSetInt(appKv, L"musicbox", musicOpen);
    saveAppPending = true;
    scheduleSave();
    hover = -1;
    applyLayout(NULL);
    sideDirty = true;
    refresh();
    updateMenus();
}

static void onGameEnd() {
    gameTimer(0);
    panicEnd();
    blastAt = whiffAt = -1;
    recordGame(mode, diff, state == WON, assisted);
    if (state == WON) sound(SFX_WIN);
    else {
        playDeathSound();
        gifStart(GIF_DEATH);
        if (boomCell >= 0) animOrigin = boomCell;
    }
    if (sum.levelUp) sound(SFX_LEVELUP);
    overlayOn = sum.show;
    overlayAt = tick();
    needFull = true;
    saveProfPending = true;
    scheduleSave();
    updateMenus();
    if (panelWnd) InvalidateRect(panelWnd, NULL, FALSE);
}

static void handleEvents() {
    if (events & EV_FLAG) sound(SFX_FLAG);
    if (events & EV_PARRY_START) { sound(SFX_ALERT); whiffAt = -1; gameTimer(15); }
    if (events & EV_PARRY_WHIFF) { whiffAt = nowMs(); sound(SFX_WHIFF); }
    if (events & EV_PARRY_HIT) {
        float q;
        parryPose(parryHitAt - parryAt, &hitX, &hitY, &hitR, &q);
        whiffAt = -1;
        playParrySound();
        gifStart(GIF_PARRY);
    }
    if (events & EV_PARRY_OK) {
        blastAt = nowMs();
        blastCell = lastParryCell;
        sound(SFX_BLAST);
        if (mode != ENDLESS) {
            fxCell = lastParryCell;
            fxUntil = tick() + 450;
            animOrigin = lastParryCell;
        }
    }
    if (events & EV_ESCAPE) { sound(SFX_ESCAPE); panicStart(); }
    events = 0;
}

template <class F> static void act(F f) {
    const GameState before = state;
    events = 0;
    f();
    if (hintsOn && before == PLAYING) assisted = true;
    if (before == READY && state != READY) gameTimer(33);
    handleEvents();
    if ((state == WON || state == LOST) && before != WON && before != LOST) onGameEnd();
    refresh();
    requestSolve();
}

template <class F> static void ivAct(int32_t ox, int32_t oy, F f) {
    events = 0;
    iEvN = 0;
    iLogN = 0;
    iLogOn = smoothPct > 0;
    f();
    iLogOn = false;
    ivFeedAnims(ox, oy);
    handleEvents();
    ivEvents();
    ivDirty = true;
    refresh();
}

static void ivBuyParry() {
    const int64_t now = animNow();
    if (infParries >= 9) { toast(T(L"Максимум 9 парирувань у запасі", L"Max 9 parries in stock"), 3); return; }
    if (ivBuyAt >= 0 && now - ivBuyAt < 3000) {
        ivBuyAt = -1;
        if (coins() < IPARRY_PRICE) {
            wchar_t t[96];
            wsprintfW(t, T(L"Не вистачає монет\nПарирування коштує ◎ %d", L"Not enough coins\nA parry costs ◎ %d"), (int)IPARRY_PRICE);
            toast(t, 2);
            return;
        }
        kvAdd(profKv, L"coins", -IPARRY_PRICE);
        ++infParries;
        kvSetInt(profKv, L"inf.par", infParries);
        saveProfPending = true;
        scheduleSave();
        sound(SFX_COIN);
        wchar_t t[96];
        wsprintfW(t, T(L"Куплено парирування!\nУ запасі: %d", L"Parry bought!\nIn stock: %d"), infParries);
        toast(t, 3);
        return;
    }
    ivBuyAt = now;
    wchar_t t[96];
    wsprintfW(t, T(L"Купити парирування за ◎ %d?\nКлікни ⚔ ще раз", L"Buy a parry for ◎ %d?\nClick ⚔ again"), (int)IPARRY_PRICE);
    toast(t, 3);
}
static void ivTryUnlock(int32_t sx, int32_t sy) {
    const int64_t now = animNow();
    if (ivPendAt >= 0 && ivPendSX == sx && ivPendSY == sy && now - ivPendAt < 3000) {
        ivPendAt = -1;
        if (coins() < IUNLOCK) {
            wchar_t t[96];
            wsprintfW(t, T(L"Не вистачає монет\nРозблокування коштує ◎ %d", L"Not enough coins\nUnlocking costs ◎ %d"), (int)IUNLOCK);
            toast(t, 2);
            ivDirty = true;
            sync();
            return;
        }
        kvAdd(profKv, L"coins", -IUNLOCK);
        saveProfPending = true;
        ivAct(sx * 8 + 4, sy * 8 + 4, [&] { iUnlock(sx, sy); });
        return;
    }
    ivPendSX = sx;
    ivPendSY = sy;
    ivPendAt = now;
    wchar_t t[96];
    wsprintfW(t, T(L"Розблокувати сектор за ◎ %d?\nКлікни по ньому ще раз", L"Unlock this sector for ◎ %d?\nClick it again"), (int)IUNLOCK);
    toast(t, 0);
    ivDirty = true;
    sync();
}
static void ivNewWorld() {
    if (mode != ENDLESS) return;
    if (!msgDialog(hwnd, T(L"Новий світ", L"New world"), T(L"Почати новий нескінченний світ? Поточний світ буде стерто (монети й досвід залишаться).", L"Start a new endless world? The current world will be erased (coins and XP stay)."), T(L"Новий світ", L"New world"), T(L"Скасувати", L"Cancel"), true)) return;
    iNewWorld(ivSeed());
    ivResetView();
    iaClear();
    ivFlN = 0;
    ivSave();
    scheduleSave();
    ivDirty = true;
    needFull = true;
    refresh();
}

static void buildMenu() {
    mainMenu = gameMenu = CreatePopupMenu();
    modeMenu = CreatePopupMenu();
    for (int m = 0; m < NMODES; ++m) AppendMenuW(modeMenu, MF_STRING, ID_MODE0 + m, MODE_NAMES[m]);
    viewMenu = CreatePopupMenu();
    AppendMenuW(viewMenu, MF_STRING | MF_GRAYED, ID_SCALE_INFO, T(L"Масштаб: 100%", L"Zoom: 100%"));
    AppendMenuW(viewMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(viewMenu, MF_STRING, ID_ZOOM_IN, T(L"Збільшити\tCtrl + колесо, +", L"Zoom in\tCtrl + wheel, +"));
    AppendMenuW(viewMenu, MF_STRING, ID_ZOOM_OUT, T(L"Зменшити\tCtrl + колесо, −", L"Zoom out\tCtrl + wheel, −"));
    AppendMenuW(viewMenu, MF_STRING, ID_ZOOM_RESET, T(L"Скинути\tCtrl+0", L"Reset\tCtrl+0"));
    AppendMenuW(viewMenu, MF_SEPARATOR, 0, NULL);
    for (int k = 0; k < NPRESETS; ++k) {
        wchar_t t[16];
        wsprintfW(t, L"%d%%", SCALE_PRESETS[k]);
        AppendMenuW(viewMenu, MF_STRING, ID_SCALE_P0 + k, t);
    }
    AppendMenuW(viewMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(viewMenu, MF_STRING, ID_FULLSCREEN, T(L"На весь екран\tF11", L"Fullscreen\tF11"));
    AppendMenuW(viewMenu, MF_STRING, ID_HINTS, T(L"Ймовірності мін\tH", L"Mine probabilities\tH"));
    AppendMenuW(viewMenu, MF_STRING, ID_MUSICBOX, T(L"Музик бокс\tM", L"Music box\tM"));
    AppendMenuW(viewMenu, MF_STRING, ID_SUMMARY, T(L"Підсумок після гри", L"Summary after a game"));
    soundMenu = CreatePopupMenu();
    for (int k = 0; k < 4; ++k) AppendMenuW(soundMenu, MF_STRING, ID_SFX0 + k, SFX_NAMES[k]);
    AppendMenuW(soundMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(soundMenu, MF_STRING, ID_MUS_PLAY, T(L"Музика: грати\tCtrl+M", L"Music: play\tCtrl+M"));
    AppendMenuW(soundMenu, MF_STRING, ID_MUS_NEXT, T(L"Наступний трек", L"Next track"));
    AppendMenuW(soundMenu, MF_STRING, ID_MUS_STOP, T(L"Зупинити музику", L"Stop music"));

    AppendMenuW(mainMenu, MF_STRING, ID_NEW, T(L"Нова гра\tF2", L"New game\tF2"));
    AppendMenuW(mainMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(mainMenu, MF_STRING, ID_L0, T(L"Легко — 9×9, 10 мін\t1", L"Easy — 9×9, 10 mines\t1"));
    AppendMenuW(mainMenu, MF_STRING, ID_L1, T(L"Середньо — 16×16, 40 мін\t2", L"Medium — 16×16, 40 mines\t2"));
    AppendMenuW(mainMenu, MF_STRING, ID_L2, T(L"Складно — 30×16, 99 мін\t3", L"Hard — 30×16, 99 mines\t3"));
    AppendMenuW(mainMenu, MF_STRING, ID_L3, T(L"Свій розмір поля…\t4", L"Custom board…\t4"));
    AppendMenuW(mainMenu, MF_POPUP, (UINT_PTR)modeMenu, T(L"Режим", L"Mode"));
    AppendMenuW(mainMenu, MF_STRING, ID_HOME, T(L"Нескінченний: додому\tF2", L"Endless: go home\tF2"));
    AppendMenuW(mainMenu, MF_STRING, ID_BUYPARRY, T(L"Нескінченний: купити парирування (◎ 40)", L"Endless: buy a parry (◎ 40)"));
    AppendMenuW(mainMenu, MF_STRING, ID_NEWWORLD, T(L"Нескінченний: новий світ…", L"Endless: new world…"));
    AppendMenuW(mainMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(mainMenu, MF_POPUP, (UINT_PTR)viewMenu, T(L"Вигляд", L"View"));
    AppendMenuW(mainMenu, MF_POPUP, (UINT_PTR)soundMenu, T(L"Звук", L"Sound"));
    AppendMenuW(mainMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(mainMenu, MF_STRING, ID_PROFILE, T(L"Профілі…\tP", L"Profiles…\tP"));
    AppendMenuW(mainMenu, MF_STRING, ID_STATS, T(L"Статистика і рекорди…\tT", L"Stats and records…\tT"));
    AppendMenuW(mainMenu, MF_STRING, ID_SHOP, T(L"Магазин…\tB", L"Shop…\tB"));
    AppendMenuW(mainMenu, MF_STRING, ID_SETTINGS, T(L"Налаштування…\tO", L"Settings…\tO"));
    AppendMenuW(mainMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(mainMenu, MF_STRING, ID_HELP, T(L"Керування…\tF1", L"Controls…\tF1"));
    AppendMenuW(mainMenu, MF_STRING, ID_LANG, T(L"English (switch language)", L"Українська (змінити мову)"));
    AppendMenuW(mainMenu, MF_STRING, ID_EXIT, T(L"Вихід\tAlt+F4", L"Exit\tAlt+F4"));
}

static void setLang(bool en) {
    if (en == langEn) return;
    langEn = en;
    kvSetStr(appKv, L"lang", en ? L"en" : L"uk");
    saveAppPending = true;
    if (mainMenu) DestroyMenu(mainMenu);
    buildMenu();
    setTitle();
    if (panelWnd) SetWindowTextW(panelWnd, panelTitle(panelKind));
    needFull = true;
    refreshAll();
}

static void showMenu(int x, int y, bool screen) {
    POINT p = { x, y };
    if (!screen) ClientToScreen(hwnd, &p);
    updateMenus();
    hoverHdr = 0;
    sync();
    TrackPopupMenu(mainMenu, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RIGHTBUTTON, p.x, p.y, 0, hwnd, NULL);
    POINT c;
    GetCursorPos(&c);
    ScreenToClient(hwnd, &c);
    hoverHdr = hdrHit(c.x, c.y);
    sync();
}

static HICON makeIcon(int s) {
    s = imax(16, imin(256, s));
    uint32_t* px;
    HDC dc = CreateCompatibleDC(NULL);
    HBITMAP bmp = makeDib(dc, s, s, &px);
    HGDIOBJ old = SelectObject(dc, bmp);
    const Canvas keep = cv;
    cv = { px, s, s };
    const float f = (float)s;
    const RECT all = { 0, 0, s, s };
    rrectV(all, f * 0.24f, RGB(238, 92, 88), RGB(196, 46, 50));
    icMine(f * 0.5f, f * 0.5f, f * 1.08f, RGB(246, 246, 250), false);
    cv = keep;
    for (int k = 0; k < s * s; ++k) {
        const uint32_t a = px[k] >> 24;
        if (a && a < 255) {
            const uint32_t r = ((px[k] >> 16) & 255) * 255 / a, g = ((px[k] >> 8) & 255) * 255 / a, b = (px[k] & 255) * 255 / a;
            px[k] = (a << 24) | (imin(255, (int)r) << 16) | (imin(255, (int)g) << 8) | imin(255, (int)b);
        }
    }
    SelectObject(dc, old);
    static const uint8_t zeros[256 * 256 / 8] = {};
    HBITMAP mask = CreateBitmap(s, s, 1, 1, zeros);
    ICONINFO ii = { TRUE, 0, 0, mask, bmp };
    HICON ic = CreateIconIndirect(&ii);
    DeleteObject(mask); DeleteObject(bmp); DeleteDC(dc);
    return ic;
}

static void sideChanged() {
    sideDirty = true;
    updateMenus();
    scheduleSave();
    sync();
}

static int askNewPlaylist(int withTrack) {
    if (nPls >= MAXPL) { toast(T(L"Максимум 8 плейлистів", L"Max 8 playlists"), 1); return -1; }
    wchar_t name[32];
    wsprintfW(name, T(L"Плейлист %d", L"Playlist %d"), nPls + 1);
    if (!inputDialog(hwnd, T(L"Новий плейлист", L"New playlist"), T(L"Назва плейлиста:", L"Playlist name:"), name, 32)) return -1;
    const int p = plNew(name);
    if (p >= 0 && withTrack >= 0) plAdd(p, withTrack);
    return p;
}

static void addTracks() {
    if (!ownTracks()) {
        wchar_t t[128];
        wsprintfW(t, T(L"Свої треки — у магазині\nВкладка «Особливе» · ◎ %d", L"Own tracks are in the shop\n“Special” tab · ◎ %d"), findItem(CAT_EXTRA, X_MUSIC)->price);
        toast(t);
        shopTab = CAT_EXTRA;
        openPanel(PK_SHOP);
        return;
    }
    typedef BOOL(WINAPI * OpenFn)(LPOPENFILENAMEW);
    static OpenFn open;
    if (!open) {
        HMODULE m = LoadLibraryW(L"comdlg32.dll");
        if (m) open = (OpenFn)(void*)GetProcAddress(m, "GetOpenFileNameW");
        if (!open) return;
    }
    const int cap = 32768;
    wchar_t* buf = (wchar_t*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, cap * sizeof(wchar_t));
    if (!buf) return;
    OPENFILENAMEW o = {};
    o.lStructSize = sizeof o;
    o.hwndOwner = hwnd;
    o.lpstrFilter = T(L"Музика (mp3, ogg, wav, flac, m4a, wma, mid)\0*.mp3;*.ogg;*.oga;*.wav;*.flac;*.m4a;*.aac;*.wma;*.mid;*.midi\0", L"Music (mp3, ogg, wav, flac, m4a, wma, mid)\0*.mp3;*.ogg;*.oga;*.wav;*.flac;*.m4a;*.aac;*.wma;*.mid;*.midi\0");
    o.lpstrFile = buf;
    o.nMaxFile = cap;
    o.lpstrTitle = T(L"Додати свої треки", L"Add your tracks");
    o.Flags = OFN_EXPLORER | OFN_ALLOWMULTISELECT | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
    if (!open(&o)) { HeapFree(GetProcessHeap(), 0, buf); return; }
    CreateDirectoryW(musicDir, NULL);
    static wchar_t added[64][96];
    int nAdd = 0;
    const wchar_t* dir = buf;
    const wchar_t* f = buf + wlen(buf) + 1;
    const bool multi = *f != 0;
    auto copyOne = [&](const wchar_t* full, const wchar_t* name) {
        if (!musExt(name) || wlen(name) >= 96 || nAdd >= 64) return;
        wchar_t dst[MAX_PATH + 100];
        wcpy(dst, musicDir); wcat(dst, name);
        if (lstrcmpiW(full, dst)) CopyFileW(full, dst, FALSE);
        wcpy(added[nAdd++], name);
    };
    if (multi) {
        for (; *f; f += wlen(f) + 1) {
            wchar_t full[MAX_PATH * 2];
            wcpyn(full, dir, MAX_PATH);
            if (full[wlen(full) - 1] != '\\') wcat(full, L"\\");
            wcat(full, f);
            copyOne(full, f);
        }
    } else {
        const wchar_t* name = buf + wlen(buf);
        while (name > buf && name[-1] != '\\' && name[-1] != '/') --name;
        copyOne(buf, name);
    }
    HeapFree(GetProcessHeap(), 0, buf);
    scanMusic();
    int first = -1;
    for (int k = 0; k < nAdd; ++k)
        for (int j = 0; j < nMusFiles; ++j)
            if (!lstrcmpiW(musFiles[j], added[k])) {
                if (first < 0) first = 100 + j;
                if (viewPl >= 0) plAdd(viewPl, 100 + j);
            }
    wchar_t t[96];
    if (nAdd) wsprintfW(t, viewPl >= 0 ? T(L"Додано треків: %d\nу «%s»", L"Tracks added: %d\nto “%s”") : T(L"Додано треків: %d", L"Tracks added: %d"), nAdd, viewPl >= 0 ? pls[viewPl].name : L"");
    else wcpy(t, T(L"Нічого не додано", L"Nothing added"));
    toast(t, 1);
    if (first >= 0 && !musPlaying) { playPl = viewPl; panicOn = false; musStart(first); }
}

static void playlistMenu() {
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING | (viewPl < 0 ? MF_CHECKED : 0), 1, T(L"Усі треки", L"All tracks"));
    for (int i = 0; i < nPls; ++i) {
        wchar_t t[48];
        wsprintfW(t, L"%s  (%d)", pls[i].name, listCount(i));
        AppendMenuW(m, MF_STRING | (viewPl == i ? MF_CHECKED : 0), 10 + i, t);
    }
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING | (nPls >= MAXPL ? MF_GRAYED : 0), 2, T(L"Новий плейлист…", L"New playlist…"));
    if (viewPl >= 0) {
        AppendMenuW(m, MF_STRING, 3, T(L"Перейменувати…", L"Rename…"));
        AppendMenuW(m, MF_STRING, 4, T(L"Видалити плейлист", L"Delete playlist"));
    }
    POINT pt = { rcPlName.left, rcPlName.bottom };
    ClientToScreen(hwnd, &pt);
    const int id = (int)TrackPopupMenu(m, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, NULL);
    DestroyMenu(m);
    if (id == 1) viewPl = -1;
    else if (id >= 10) viewPl = id - 10;
    else if (id == 2) { const int p = askNewPlaylist(-1); if (p >= 0) viewPl = p; }
    else if (id == 3 && viewPl >= 0) {
        wchar_t name[32];
        wcpy(name, pls[viewPl].name);
        if (inputDialog(hwnd, T(L"Перейменувати", L"Rename"), T(L"Нова назва плейлиста:", L"New playlist name:"), name, 32)) { wcpy(pls[viewPl].name, name); savePlaylists(); }
    } else if (id == 4 && viewPl >= 0) {
        wchar_t q[128];
        wsprintfW(q, T(L"Видалити плейлист «%s»? Самі треки залишаться.", L"Delete playlist “%s”? The tracks themselves stay."), pls[viewPl].name);
        if (msgDialog(hwnd, T(L"Плейлист", L"Playlist"), q, T(L"Видалити", L"Delete"), T(L"Скасувати", L"Cancel"), true)) plDelete(viewPl);
    }
    sideScroll = 0;
    persistMusic();
    sideChanged();
}

static void rowMenu(int k, int x, int y) {
    int item = -1;
    const int t = listTrack(viewPl, k, &item);
    if (t < 0) return;
    HMENU m = CreatePopupMenu(), sub = CreatePopupMenu();
    AppendMenuW(m, MF_STRING | (trackPlayable(t) ? 0 : MF_GRAYED), 1, T(L"Грати", L"Play"));
    for (int i = 0; i < nPls; ++i) AppendMenuW(sub, MF_STRING | (plHas(i, t) ? MF_GRAYED | MF_CHECKED : 0), 10 + i, pls[i].name);
    if (nPls) AppendMenuW(sub, MF_SEPARATOR, 0, NULL);
    AppendMenuW(sub, MF_STRING | (nPls >= MAXPL ? MF_GRAYED : 0), 2, T(L"Новий плейлист…", L"New playlist…"));
    AppendMenuW(m, MF_POPUP, (UINT_PTR)sub, T(L"Додати до плейлиста", L"Add to playlist"));
    if (viewPl >= 0) {
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        AppendMenuW(m, MF_STRING | (item > 0 ? 0 : MF_GRAYED), 4, T(L"Вгору", L"Move up"));
        AppendMenuW(m, MF_STRING | (item + 1 < pls[viewPl].n ? 0 : MF_GRAYED), 5, T(L"Вниз", L"Move down"));
        AppendMenuW(m, MF_STRING, 3, T(L"Прибрати з плейлиста", L"Remove from playlist"));
    }
    POINT pt = { x, y };
    ClientToScreen(hwnd, &pt);
    const int id = (int)TrackPopupMenu(m, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, NULL);
    DestroyMenu(m);
    if (id == 1) { playPl = viewPl; panicOn = false; musStart(t); }
    else if (id >= 10) {
        plAdd(id - 10, t);
        wchar_t s2[96];
        wsprintfW(s2, T(L"Додано в «%s»", L"Added to “%s”"), pls[id - 10].name);
        toast(s2, 1);
    } else if (id == 2) { const int p = askNewPlaylist(t); if (p >= 0) { wchar_t s2[96]; wsprintfW(s2, T(L"Створено «%s»", L"Created “%s”"), pls[p].name); toast(s2, 1); } }
    else if (id == 3) plRemoveItem(viewPl, item);
    else if (id == 4 || id == 5) plMoveItem(viewPl, item, id == 4 ? -1 : 1);
    sideChanged();
}

static void sideClick(int code, int x) {
    switch (code) {
    case SH_CLOSE: toggleMusicPanel(); return;
    case SH_PREV: panicOn = false; musNext(-1); break;
    case SH_NEXT: panicOn = false; musNext(1); break;
    case SH_PLAY: musToggle(); break;
    case SH_VMINUS: setMusVol(musVol - 1); break;
    case SH_VPLUS: setMusVol(musVol + 1); break;
    case SH_VBAR: setMusVol(((x - rcVolBar.left) * 10 + (rcVolBar.right - rcVolBar.left) / 2) / imax(1, rcVolBar.right - rcVolBar.left)); break;
    case SH_FOLDER: CreateDirectoryW(musicDir, NULL); ShellExecuteW(hwnd, L"open", musicDir, NULL, NULL, SW_SHOWNORMAL); break;
    case SH_SHUF:
        musShuffle = !musShuffle;
        persistMusic();
        toast(musShuffle ? T(L"Перемішування: увімкнено", L"Shuffle: on") : T(L"Перемішування: вимкнено", L"Shuffle: off"), 1);
        break;
    case SH_REP: {
        const wchar_t* R[3] = { T(L"Повтор: вимкнено", L"Repeat: off"), T(L"Повтор: увесь список", L"Repeat: whole list"), T(L"Повтор: один трек", L"Repeat: one track") };
        musRepeat = (musRepeat + 1) % 3;
        if (musPlaying && musTrack < 100 && !panicOn) audioPost(AC_FINITE, musRepeat != 2);
        persistMusic();
        toast(R[musRepeat], 1);
        break;
    }
    case SH_PLPREV: case SH_PLNEXT:
        viewPl = (viewPl + 1 + (code == SH_PLNEXT ? 1 : nPls)) % (nPls + 1) - 1;
        sideScroll = 0;
        break;
    case SH_PLNAME: playlistMenu(); return;
    case SH_ADD: addTracks(); break;
    default:
        if (code >= SH_ROW0) {
            const int t = listTrack(viewPl, code - SH_ROW0);
            if (trackPlayable(t)) {
                if (t == musTrack && musPlaying && !panicOn && playPl == viewPl) musToggle();
                else { playPl = viewPl; panicOn = false; musStart(t); }
            } else if (t >= 100) addTracks();
            else if (t >= 0) { shopTab = CAT_MUSIC; openPanel(PK_SHOP); }
        }
    }
    sideChanged();
}

static void barClick(int k) {
    switch (k) {
    case 0: toggleHints(); break;
    case 1: toggleMusicPanel(); break;
    case 2: openPanel(PK_SHOP); break;
    case 3: openPanel(PK_STATS); break;
    }
}

static void showHelp() { openPanel(PK_HELP); }

static void parryNow() {
    if (mode == ENDLESS) ivAct(iFxX, iFxY, [] { tryParry(); });
    else act([] { tryParry(); });
}

static LRESULT CALLBACK WndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_PAINT: {
        if (!fxActive()) sync();
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        const RECT r = ps.rcPaint;
        BitBlt(dc, r.left, r.top, r.right - r.left, r.bottom - r.top, memDC, r.left, r.top, SRCCOPY);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;

    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
    case WM_MBUTTONDOWN: {
        const int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
        const POINT p = { x, y };
        if (state == PARRY && msg != WM_LBUTTONDOWN && x < gameW) { parryNow(); return 0; }
        const int sh = sideHit(x, y);
        if (sh != SH_NONE) {
            if (msg == WM_LBUTTONDOWN) sideClick(sh, x);
            else if (msg == WM_RBUTTONDOWN && sh >= SH_ROW0) rowMenu(sh - SH_ROW0, x, y);
            return 0;
        }
        if (msg == WM_LBUTTONDOWN && PtInRect(&rcButton, p)) {
            if (mode == ENDLESS) { ivHome(); sync(); }
            else newGame();
            return 0;
        }
        if (msg == WM_LBUTTONDOWN && PtInRect(&rcMenu, p)) { showMenu(rcMenu.left, rcMenu.bottom + S(4), false); return 0; }
        if (overlayOn && msg != WM_MBUTTONDOWN) {
            const WPARAM self = msg == WM_LBUTTONDOWN ? MK_LBUTTON : MK_RBUTTON;
            const bool others = (wp & (MK_LBUTTON | MK_RBUTTON | MK_MBUTTON) & ~self) != 0;
            if (!others && tick() - overlayAt >= OVERLAY_DELAY) { overlayOn = false; needFull = true; refresh(); }
            return 0;
        }
        if (msg == WM_LBUTTONDOWN) {
            if (PtInRect(&rcFull, p)) { setFullscreen(!fullscreen); return 0; }
            const int b = barHit(x, y);
            if (b >= 0) { barClick(b); return 0; }
        }
        if (mode == ENDLESS) {
            if (msg == WM_LBUTTONDOWN && PtInRect(&rcTimer, p)) { ivBuyParry(); return 0; }
            int32_t cx, cy;
            if (!ivCellAt(x, y, &cx, &cy)) {
                if (msg == WM_RBUTTONDOWN && x < gameW) showMenu(x, y, false);
                return 0;
            }
            if (msg == WM_MBUTTONDOWN) {
                ivPanning = true;
                ivPanMoved = false;
                ivPanX = x;
                ivPanY = y;
                ivPanCX = ivCX;
                ivPanCY = ivCY;
                SetCapture(h);
                return 0;
            }
            const ISector* sec = iFind(cx >> 3, cy >> 3);
            if (sec && sec->state == IS_LOCKED) {
                if (msg == WM_LBUTTONDOWN) ivTryUnlock(cx >> 3, cy >> 3);
                return 0;
            }
            const bool both2 = (wp & (MK_LBUTTON | MK_RBUTTON)) == (MK_LBUTTON | MK_RBUTTON);
            ivAct(cx, cy, [&] {
                if (both2) iChord(cx, cy);
                else if (msg == WM_LBUTTONDOWN) iLeft(cx, cy);
                else iRight(cx, cy);
            });
            return 0;
        }
        const int i = cellAt(x, y);
        if (i < 0) {
            if (msg == WM_RBUTTONDOWN && x < gameW) showMenu(x, y, false);
            return 0;
        }
        const bool both = (wp & (MK_LBUTTON | MK_RBUTTON)) == (MK_LBUTTON | MK_RBUTTON);
        animOrigin = i;
        act([&] {
            if (msg == WM_MBUTTONDOWN || both) chordClick(i);
            else if (msg == WM_LBUTTONDOWN) leftClick(i);
            else rightClick(i);
        });
        return 0;
    }
    case WM_MBUTTONUP:
        if (ivPanning) {
            ivPanning = false;
            ReleaseCapture();
            if (!ivPanMoved && mode == ENDLESS && state == PLAYING) {
                int32_t cx, cy;
                if (ivCellAt((short)LOWORD(lp), (short)HIWORD(lp), &cx, &cy)) ivAct(cx, cy, [&] { iChord(cx, cy); });
            }
        }
        return 0;
    case WM_CAPTURECHANGED:
        ivPanning = false;
        return 0;
    case WM_MOUSEMOVE: {
        const int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
        if (mode == ENDLESS) {
            if (ivPanning) {
                const int dx = x - ivPanX, dy = y - ivPanY;
                if (dx * dx + dy * dy > S(5) * S(5)) ivPanMoved = true;
                if (ivPanMoved) {
                    ivCX = ivPanCX - (double)dx / ivZ();
                    ivCY = ivPanCY - (double)dy / ivZ();
                    ivAnchored = false;
                    ivDirty = true;
                }
            }
            int32_t cx = 0, cy = 0;
            const bool on = ivCellAt(x, y, &cx, &cy);
            if (on != ivHover || (on && (cx != ivHoverX || cy != ivHoverY))) {
                ivHover = on;
                ivHoverX = cx;
                ivHoverY = cy;
                ivDirty = true;
            }
        }
        const int i = mode == ENDLESS ? -1 : cellAt(x, y), b = barHit(x, y), sh = sideHit(x, y), hh2 = hdrHit(x, y);
        bool ch2 = ivDirty && mode == ENDLESS;
        if (hh2 != hoverHdr) { hoverHdr = hh2; ch2 = true; }
        if (i != hover) { hover = i; ch2 = true; }
        if (b != hoverBtn) { hoverBtn = b; ch2 = true; }
        if (sh != hoverSide) { hoverSide = sh; sideDirty = true; ch2 = true; }
        if (ch2) sync();
        if (!tracking) {
            TRACKMOUSEEVENT t = { sizeof t, TME_LEAVE, h, 0 };
            tracking = TrackMouseEvent(&t) != 0;
        }
        return 0;
    }
    case WM_MOUSELEAVE:
        tracking = false;
        hover = hoverBtn = hoverHdr = -1;
        if (ivHover) { ivHover = false; ivDirty = true; }
        if (hoverSide != -1) { hoverSide = -1; sideDirty = true; }
        sync();
        return 0;

    case WM_MOUSEWHEEL:
        if (mode == ENDLESS && !(LOWORD(wp) & MK_CONTROL)) {
            POINT p = { (short)LOWORD(lp), (short)HIWORD(lp) };
            ScreenToClient(h, &p);
            const RECT vr = ivRect();
            if (PtInRect(&vr, p)) {
                ivZoomBy(fexpv((short)HIWORD(wp) / (float)WHEEL_DELTA * 0.2231f), p.x, p.y);
                ivLastStep = 0;
                ivDirty = true;
                sync();
                return 0;
            }
        }
        if (LOWORD(wp) & MK_CONTROL) {
            wheelAcc += (short)HIWORD(wp);
            while (wheelAcc >= WHEEL_DELTA) { wheelAcc -= WHEEL_DELTA; zoom(+1); }
            while (wheelAcc <= -WHEEL_DELTA) { wheelAcc += WHEEL_DELTA; zoom(-1); }
        } else if (musicOpen) {
            POINT p = { (short)LOWORD(lp), (short)HIWORD(lp) };
            ScreenToClient(h, &p);
            if (p.x >= rcSide.left) {
                const int mx = imax(0, listCount(viewPl) - sideRows);
                const int ns = iclamp(sideScroll - (short)HIWORD(wp) / WHEEL_DELTA * 2, 0, mx);
                if (ns != sideScroll) { sideScroll = ns; sideDirty = true; sync(); }
            }
        }
        return 0;

    case WM_KEYDOWN: {
        const bool ctrl = GetKeyState(VK_CONTROL) < 0;
        switch (wp) {
        case VK_OEM_PLUS: case VK_ADD: zoom(+1); return 0;
        case VK_OEM_MINUS: case VK_SUBTRACT: zoom(-1); return 0;
        case '0': case VK_NUMPAD0: setScale(100); return 0;
        }
        if (lp & (1 << 30)) return 0;
        if (state == PARRY && (wp == VK_SPACE || wp == 'F')) { parryNow(); return 0; }
        if (mode == ENDLESS && !ctrl) {
            switch (wp) {
            case 'W': case 'A': case 'S': case 'D': case 'Q': case 'E':
            case VK_UP: case VK_DOWN: case VK_LEFT: case VK_RIGHT:
                ivLastStep = 0;
                ivStep();
                sync();
                return 0;
            case VK_SPACE:
                if (ivHover && state == PLAYING) {
                    const int32_t cx = ivHoverX, cy = ivHoverY;
                    const ISector* sec = iFind(cx >> 3, cy >> 3);
                    if (!sec || sec->state != IS_LOCKED) ivAct(cx, cy, [&] { iRight(cx, cy); });
                }
                return 0;
            case VK_F2: case 'R': case 'N': ivHome(); sync(); return 0;
            case 'H': toast(T(L"Підказки ймовірностей — лише у звичайних режимах", L"Mine probabilities work only in regular modes"), 5); return 0;
            case '1': case '2': case '3': case '4': case VK_NUMPAD1: case VK_NUMPAD2: case VK_NUMPAD3: case VK_NUMPAD4: endlessBlock(); return 0;
            }
        }
        switch (wp) {
        case VK_F1: showHelp(); break;
        case VK_F2: case 'R': case 'N': newGame(); break;
        case VK_F5: case VK_F6: case VK_F7: case VK_F8: case VK_F9: setMode((int)wp - VK_F5); break;
        case 'O': openPanel(PK_SETTINGS); break;
        case VK_F11: setFullscreen(!fullscreen); break;
        case VK_ESCAPE:
            if (overlayOn) { overlayOn = false; needFull = true; refresh(); }
            else setFullscreen(false);
            break;
        case '1': case '2': case '3': setLevel((int)wp - '1'); break;
        case VK_NUMPAD1: case VK_NUMPAD2: case VK_NUMPAD3: setLevel((int)wp - VK_NUMPAD1); break;
        case '4': case VK_NUMPAD4: customDialog(); break;
        case 'H': toggleHints(); break;
        case 'M':
            if (ctrl) { musToggle(); updateMenus(); sync(); }
            else toggleMusicPanel();
            break;
        case 'B': openPanel(PK_SHOP); break;
        case 'T': openPanel(PK_STATS); break;
        case 'P': profileDialog(); break;
        case 'S': setSfxLevel((sfxLevel + 1) % 4); sound(SFX_FLAG); updateMenus(); scheduleSave(); break;
        case VK_SPACE:
            if (hover >= 0) { const int i = hover; animOrigin = i; act([&] { rightClick(i); }); }
            break;
        }
        return 0;
    }
    case WM_SYSKEYDOWN:
        if (wp == VK_RETURN) {
            if (!(lp & (1 << 30))) setFullscreen(!fullscreen);
            return 0;
        }
        break;
    case WM_SYSCHAR:
        if (wp == VK_RETURN) return 0;
        break;
    case WM_SYSCOMMAND:
        if ((wp & 0xFFF0) == SC_KEYMENU && lp == 0) { showMenu(rcMenu.left, rcMenu.bottom + S(4), false); return 0; }
        break;

    case WM_TIMER:
        if (wp == TOAST_ID) {
            KillTimer(h, TOAST_ID);
            toastOn = false;
            sync();
            return 0;
        }
        if (wp == ANIM_ID) {
            if (mode == ENDLESS) ivStep();
            sync();
            return 0;
        }
        if (wp == TIMER_ID) {
            if (state == PARRY || escape) {
                events = 0;
                if (mode == ENDLESS) {
                    iEvN = 0;
                    iLogN = 0;
                    iLogOn = smoothPct > 0;
                }
                const bool ended = checkTimeouts();
                if (mode == ENDLESS) {
                    iLogOn = false;
                    ivFeedAnims(iFxX, iFxY);
                    handleEvents();
                    ivEvents();
                    ivDirty = true;
                } else handleEvents();
                if (ended) { onGameEnd(); refresh(); return 0; }
            }
            if (mode == ENDLESS) gameTimer(state == PARRY || fxActive() ? 15 : 0);
            else if (state == PLAYING || state == PARRY) gameTimer(fxActive() ? 15 : 33);
            if (mode == RUSH && escape && state == PLAYING) {
                const int64_t left = escLeft();
                const int64_t sec = left / 1000;
                if (left < 5000 && sec != lastTickSec) { lastTickSec = sec; sound(SFX_TICK); }
            }
            sync();
        }
        return 0;

    case WM_APP_SAVE:
        savePosted = false;
        if (saveProfPending) saveProfNow();
        if (saveAppPending) saveAppNow();
        return 0;
    case WM_APP_DISCORD:
        if (panelWnd && panelKind == PK_SETTINGS) InvalidateRect(panelWnd, NULL, FALSE);
        return 0;
    case WM_APP_SOLVE:
        solvePosted = false;
        if (hintsOn && state == PLAYING) {
            solveProbs(30);
            sync();
        }
        return 0;
    case WM_APP_TRACKEND:
        onTrackEnd(wp != 0);
        updateMenus();
        sync();
        return 0;

    case WM_ACTIVATEAPP:
        if (wp && musicOpen) {
            const int before = nMusFiles;
            scanMusic();
            if (before != nMusFiles) { sideDirty = true; sync(); }
        }
        return 0;

    case WM_COMMAND: {
        const int id = LOWORD(wp);
        switch (id) {
        case ID_NEW: if (mode == ENDLESS) { ivHome(); sync(); } else newGame(); break;
        case ID_L0: case ID_L1: case ID_L2: setLevel(id - ID_L0); break;
        case ID_L3: if (!endlessBlock()) customDialog(); break;
        case ID_SETTINGS: openPanel(PK_SETTINGS); break;
        case ID_LANG: setLang(!langEn); break;
        case ID_HOME: ivHome(); sync(); break;
        case ID_BUYPARRY: ivBuyAt = animNow(); ivBuyParry(); break;
        case ID_NEWWORLD: ivNewWorld(); break;
        case ID_STATS: openPanel(PK_STATS); break;
        case ID_SHOP: openPanel(PK_SHOP); break;
        case ID_PROFILE: profileDialog(); break;
        case ID_HELP: showHelp(); break;
        case ID_EXIT: DestroyWindow(h); break;
        case ID_ZOOM_IN: zoom(+1); break;
        case ID_ZOOM_OUT: zoom(-1); break;
        case ID_ZOOM_RESET: setScale(100); break;
        case ID_FULLSCREEN: setFullscreen(!fullscreen); break;
        case ID_HINTS: toggleHints(); break;
        case ID_MUSICBOX: toggleMusicPanel(); break;
        case ID_SUMMARY:
            kvSetInt(profKv, L"summary", !kvInt(profKv, L"summary", 1));
            saveProfPending = true;
            scheduleSave();
            updateMenus();
            break;
        case ID_MUS_PLAY: musToggle(); updateMenus(); sync(); break;
        case ID_MUS_NEXT: panicOn = false; musNext(1); updateMenus(); sync(); break;
        case ID_MUS_STOP: panicOn = false; musStop(); updateMenus(); sync(); break;
        default:
            if (id >= ID_SCALE_P0 && id < ID_SCALE_P0 + NPRESETS) setScale(SCALE_PRESETS[id - ID_SCALE_P0]);
            else if (id >= ID_MODE0 && id < ID_MODE0 + NMODES) setMode(id - ID_MODE0);
            else if (id >= ID_SFX0 && id < ID_SFX0 + 4) { setSfxLevel(id - ID_SFX0); sound(SFX_FLAG); updateMenus(); scheduleSave(); }
        }
        return 0;
    }

    case WM_DPICHANGED:
        dpi = HIWORD(wp);
        applyLayout(fullscreen ? NULL : (const RECT*)lp);
        refresh();
        return 0;

    case WM_DESTROY:
        abandonIfPlaying();
        if (mode == ENDLESS) ivSave();
        if (panelWnd) DestroyWindow(panelWnd);
        saveProfNow();
        saveAppNow();
        audioStop();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, PWSTR, int show) {
    initDpi();
    QueryPerformanceFrequency(&qpf);
    LARGE_INTEGER s;
    QueryPerformanceCounter(&s);
    rng = (uint64_t)s.QuadPart ^ ((uint64_t)GetCurrentProcessId() << 32) ^ (uint64_t)(uintptr_t)&s;
    hInst = hi;
    initChrome();
    CreateMutexW(NULL, FALSE, L"Local\\FastMinesSingleInstance");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        if (HWND o = FindWindowW(L"FastMinesWnd", NULL)) {
            if (IsIconic(o)) ShowWindow(o, SW_RESTORE);
            SetForegroundWindow(o);
        }
        return 0;
    }
    initStore();
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    scalePct = iclamp((int)kvInt(appKv, L"scale", 100), SCALE_STEPS[0], SCALE_STEPS[NSTEPS - 1]);
    smoothPct = iclamp((int)kvInt(appKv, L"smooth", 50), 0, 100);
    fistOn = kvInt(appKv, L"fist", 1) != 0;
    discordOn = kvInt(appKv, L"discord", 1) != 0;
    dcStart();
    musicOpen = kvInt(appKv, L"musicbox", 0) != 0;

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof wc;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hi;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.lpszClassName = L"FastMinesWnd";
    wc.hIcon = makeIcon(GetSystemMetrics(SM_CXICON));
    wc.hIconSm = makeIcon(GetSystemMetrics(SM_CXSMICON));
    RegisterClassExW(&wc);

    buildMenu();
    hwnd = CreateWindowExW(0, wc.lpszClassName, T(L"Сапер", L"FastMines"), STYLE, CW_USEDEFAULT, CW_USEDEFAULT, 400, 400, NULL, NULL, hi, NULL);
    if (!hwnd) return 1;
    if (pGetDpiForWindow) dpi = pGetDpiForWindow(hwnd);
    else { HDC sdc = GetDC(NULL); dpi = (UINT)GetDeviceCaps(sdc, LOGPIXELSX); ReleaseDC(NULL, sdc); }

    const int sl = iclamp((int)kvInt(appKv, L"sfx", 2), 0, 3);
    audioStart(hwnd, SFX_PCT[sl], iclamp((int)kvInt(appKv, L"mvol", 6), 0, 10));
    initMusic();
    applyProfile();
    if (kvInt(appKv, L"fullscreen", 0)) setFullscreen(true);
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);
    saveAppPending = true;
    scheduleSave();

    MSG m;
    while (GetMessageW(&m, NULL, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    return 0;
}

extern "C" void fmEntry() { ExitProcess((UINT)wWinMain(GetModuleHandleW(NULL), NULL, NULL, SW_SHOWDEFAULT)); }
