#pragma once

static void switchProfile(const wchar_t* name);
static void setLevel(int l);
static void setTitle();

enum { IDC_W = 201, IDC_H, IDC_M, IDC_HINT };
enum { IDC_PLIST = 301, IDC_PNAME, IDC_PSEL, IDC_PNEW, IDC_PREN, IDC_PDEL, IDC_PINFO, IDC_PHINT, IDC_MSG = 400 };

struct DlgTemplate {
    DWORD mem[1024];
    WORD* p = (WORD*)mem;
    void w(int v) { *p++ = (WORD)v; }
    void d(DWORD v) { w(LOWORD(v)); w(HIWORD(v)); }
    void s(const wchar_t* t) { do w(*t); while (*t++); }
    void header(const wchar_t* title, int items, int cx, int cy) {
        d(DS_MODALFRAME | DS_SETFONT | DS_CENTER | WS_POPUP | WS_CAPTION | WS_SYSMENU); d(0);
        w(items); w(0); w(0); w(cx); w(cy);
        w(0); w(0); s(title);
        w(9); s(L"Segoe UI");
    }
    void item(DWORD style, int x, int y, int cx, int cy, int id, int cls, const wchar_t* text) {
        if ((uintptr_t)p & 2) w(0);
        d(style | WS_CHILD | WS_VISIBLE); d(0);
        w(x); w(y); w(cx); w(cy); w(id);
        w(0xFFFF); w(cls); s(text); w(0);
    }
};

static HBRUSH brDlg, brField;
static COLORREF brDlgC = 1, brFieldC = 1;
static WNDPROC btnProc0;
static HWND hotBtn;

static void dlgBrushes() {
    if (brDlgC != C_BG) { if (brDlg) DeleteObject(brDlg); brDlg = CreateSolidBrush(brDlgC = C_BG); }
    if (brFieldC != C_PANEL) { if (brField) DeleteObject(brField); brField = CreateSolidBrush(brFieldC = C_PANEL); }
}

static LRESULT CALLBACK BtnHook(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_ERASEBKGND: return 1;
    case WM_LBUTTONDBLCLK: m = WM_LBUTTONDOWN; break;
    case WM_MOUSEMOVE:
        if (hotBtn != h) {
            if (hotBtn) InvalidateRect(hotBtn, NULL, FALSE);
            hotBtn = h;
            InvalidateRect(h, NULL, FALSE);
            TRACKMOUSEEVENT t = { sizeof t, TME_LEAVE, h, 0 };
            TrackMouseEvent(&t);
        }
        break;
    case WM_MOUSELEAVE:
        if (hotBtn == h) { hotBtn = NULL; InvalidateRect(h, NULL, FALSE); }
        break;
    }
    return CallWindowProcW(btnProc0, h, m, w, l);
}

template <class F> static void offscreen(HDC target, const RECT& at, F draw) {
    const int w = at.right - at.left, h = at.bottom - at.top;
    if (w <= 0 || h <= 0) return;
    HDC md = CreateCompatibleDC(target);
    uint32_t* px = NULL;
    HBITMAP bm = makeDib(md, w, h, &px);
    HGDIOBJ old = SelectObject(md, bm);
    const Canvas keep = cv;
    cv = { px, w, h };
    SetBkMode(md, TRANSPARENT);
    draw(md, w, h);
    GdiFlush();
    cv = keep;
    BitBlt(target, at.left, at.top, w, h, md, 0, 0, SRCCOPY);
    SelectObject(md, old);
    DeleteObject(bm);
    DeleteDC(md);
}

static bool isClass(HWND c, const wchar_t* name) {
    wchar_t b[32];
    GetClassNameW(c, b, 32);
    return CompareStringW(LOCALE_INVARIANT, NORM_IGNORECASE, b, -1, name, -1) == CSTR_EQUAL;
}

static void dlgInit(HWND d, int defId) {
    dlgBrushes();
    styleWindow(d);
    if (defId) SendMessageW(d, DM_SETDEFID, (WPARAM)defId, 0);
    for (HWND c = GetWindow(d, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) {
        if (isClass(c, L"Button")) {
            WNDPROC p = (WNDPROC)SetWindowLongPtrW(c, GWLP_WNDPROC, (LONG_PTR)BtnHook);
            if (!btnProc0) btnProc0 = p;
        } else if (isClass(c, L"ListBox")) darkControl(c);
    }
}

static void dlgPaint(HWND d) {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(d, &ps);
    RECT cr;
    GetClientRect(d, &cr);
    offscreen(dc, cr, [&](HDC md, int, int) {
        fill(md, cr, C_BG);
        for (HWND c = GetWindow(d, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) {
            if (!IsWindowVisible(c) || !(isClass(c, L"Edit") || isClass(c, L"ListBox"))) continue;
            RECT r;
            GetWindowRect(c, &r);
            MapWindowPoints(NULL, d, (POINT*)&r, 2);
            const bool foc = GetFocus() == c;
            InflateRect(&r, D(7), isClass(c, L"Edit") ? D(7) : D(5));
            rrect(r, (float)D(8), C_PANEL);
            rrectLine(r, (float)D(8), foc ? 1.6f * D(1) : 1.f * D(1), foc ? C_ACCENT : blend(C_PANEL, C_TEXT, 40));
        }
    });
    EndPaint(d, &ps);
}

static void drawButton(const DRAWITEMSTRUCT* di) {
    const LRESULT def = SendMessageW(GetParent(di->hwndItem), DM_GETDEFID, 0, 0);
    const bool isDef = HIWORD(def) == DC_HASDEFID && LOWORD(def) == di->CtlID;
    const bool danger = GetWindowLongPtrW(di->hwndItem, GWLP_USERDATA) == 2;
    const bool down = (di->itemState & ODS_SELECTED) != 0, focus = (di->itemState & ODS_FOCUS) != 0;
    const bool hot = hotBtn == di->hwndItem, dis = (di->itemState & ODS_DISABLED) != 0;
    wchar_t t[64];
    GetWindowTextW(di->hwndItem, t, 64);
    HFONT f = (HFONT)SendMessageW(di->hwndItem, WM_GETFONT, 0, 0);
    offscreen(di->hDC, di->rcItem, [&](HDC md, int w, int h) {
        const RECT all = { 0, 0, w, h };
        fill(md, all, C_BG);
        COLORREF bg = danger ? C_BOOM : isDef ? C_ACCENT : C_BTN;
        if (hot) bg = blend(bg, isDef || danger ? RGB(255, 255, 255) : C_HOVER, isDef || danger ? 40 : 200);
        if (down) bg = blend(bg, RGB(0, 0, 0), 50);
        const RECT b = { 1, 1, w - 1, h - 1 };
        rrect(b, (float)D(7), bg);
        if (focus && !isDef && !danger) rrectLine(b, (float)D(7), 1.5f * D(1), C_ACCENT);
        textBox(md, f, all, t, dis ? C_SUB : isDef ? C_BG : danger ? RGB(255, 255, 255) : C_TEXT, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    });
}

static void drawListItem(const DRAWITEMSTRUCT* di) {
    HFONT f = (HFONT)SendMessageW(di->hwndItem, WM_GETFONT, 0, 0);
    wchar_t t[64] = L"";
    if ((int)di->itemID >= 0) SendMessageW(di->hwndItem, LB_GETTEXT, di->itemID, (LPARAM)t);
    const bool sel = (di->itemState & ODS_SELECTED) != 0 && (int)di->itemID >= 0, cur = t[0] && !wcmp(t, profName);
    offscreen(di->hDC, di->rcItem, [&](HDC md, int w, int h) {
        const RECT all = { 0, 0, w, h };
        fill(md, all, C_PANEL);
        if (sel) rrect(all, (float)D(6), blend(C_PANEL, C_ACCENT, 70));
        if (cur) circleF((float)D(9), h * 0.5f, D(3) * 1.f, C_ACCENT);
        RECT tr = { D(18), 0, w - D(6), h };
        textBox(md, f, tr, t, C_TEXT, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    });
}

static bool dlgTheme(HWND d, UINT msg, WPARAM wp, LPARAM lp, INT_PTR* res) {
    switch (msg) {
    case WM_CTLCOLORDLG: *res = (INT_PTR)brDlg; return true;
    case WM_CTLCOLORSTATIC: {
        const int id = GetDlgCtrlID((HWND)lp);
        SetTextColor((HDC)wp, id == IDC_HINT || id == IDC_PINFO || id == IDC_PHINT ? C_SUB : C_TEXT);
        SetBkColor((HDC)wp, C_BG);
        *res = (INT_PTR)brDlg;
        return true;
    }
    case WM_CTLCOLOREDIT: case WM_CTLCOLORLISTBOX:
        SetTextColor((HDC)wp, C_TEXT);
        SetBkColor((HDC)wp, C_PANEL);
        *res = (INT_PTR)brField;
        return true;
    case WM_ERASEBKGND: *res = TRUE; return true;
    case WM_PAINT: dlgPaint(d); *res = TRUE; return true;
    case WM_MEASUREITEM: ((MEASUREITEMSTRUCT*)lp)->itemHeight = D(26); *res = TRUE; return true;
    case WM_DRAWITEM: {
        const DRAWITEMSTRUCT* di = (const DRAWITEMSTRUCT*)lp;
        if (di->CtlType == ODT_BUTTON) drawButton(di);
        else if (di->CtlType == ODT_LISTBOX) drawListItem(di);
        *res = TRUE;
        return true;
    }
    case WM_COMMAND:
        if (HIWORD(wp) == EN_SETFOCUS || HIWORD(wp) == EN_KILLFOCUS || HIWORD(wp) == LBN_SETFOCUS || HIWORD(wp) == LBN_KILLFOCUS)
            InvalidateRect(d, NULL, FALSE);
        return false;
    }
    return false;
}

struct MsgArgs { const wchar_t* text; const wchar_t* cancel; bool danger; };
static INT_PTR CALLBACK MsgProc(HWND d, UINT msg, WPARAM wp, LPARAM lp) {
    INT_PTR res;
    if (dlgTheme(d, msg, wp, lp, &res)) return res;
    switch (msg) {
    case WM_INITDIALOG: {
        const MsgArgs* a = (const MsgArgs*)lp;
        dlgInit(d, a->cancel ? IDCANCEL : IDOK);
        HWND st = GetDlgItem(d, IDC_MSG);
        SetWindowTextW(st, a->text);
        RECT sr;
        GetWindowRect(st, &sr);
        MapWindowPoints(NULL, d, (POINT*)&sr, 2);
        HDC dc = GetDC(st);
        SelectObject(dc, (HFONT)SendMessageW(st, WM_GETFONT, 0, 0));
        RECT tr = { 0, 0, sr.right - sr.left, 0 };
        DrawTextW(dc, a->text, -1, &tr, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
        ReleaseDC(st, dc);
        const int dy = tr.bottom - (sr.bottom - sr.top);
        MoveWindow(st, sr.left, sr.top, sr.right - sr.left, tr.bottom, FALSE);
        HWND ok = GetDlgItem(d, IDOK), no = GetDlgItem(d, IDCANCEL);
        RECT okr, nor;
        GetWindowRect(ok, &okr); MapWindowPoints(NULL, d, (POINT*)&okr, 2);
        GetWindowRect(no, &nor); MapWindowPoints(NULL, d, (POINT*)&nor, 2);
        if (!a->cancel) { ShowWindow(no, SW_HIDE); okr = { nor.left, nor.top, nor.right, nor.bottom }; }
        MoveWindow(ok, okr.left, okr.top + dy, okr.right - okr.left, okr.bottom - okr.top, FALSE);
        MoveWindow(no, nor.left, nor.top + dy, nor.right - nor.left, nor.bottom - nor.top, FALSE);
        if (a->danger) SetWindowLongPtrW(ok, GWLP_USERDATA, 2);
        RECT wr;
        GetWindowRect(d, &wr);
        SetWindowPos(d, NULL, 0, 0, wr.right - wr.left, wr.bottom - wr.top + dy, SWP_NOMOVE | SWP_NOZORDER);
        SetFocus(a->cancel ? no : ok);
        return FALSE;
    }
    case WM_COMMAND:
        if (LOWORD(wp) == IDOK || LOWORD(wp) == IDCANCEL) { EndDialog(d, LOWORD(wp)); return TRUE; }
        break;
    }
    return FALSE;
}

static bool msgDialog(HWND owner, const wchar_t* title, const wchar_t* text, const wchar_t* ok, const wchar_t* cancel = NULL, bool danger = false) {
    DlgTemplate t;
    t.header(title, 3, 230, 64);
    t.item(SS_LEFT | SS_NOPREFIX, 14, 14, 202, 9, IDC_MSG, 0x0082, L"");
    t.item(BS_OWNERDRAW | WS_TABSTOP, 104, 38, 54, 15, IDOK, 0x0080, ok);
    t.item(BS_OWNERDRAW | WS_TABSTOP, 162, 38, 54, 15, IDCANCEL, 0x0080, cancel ? cancel : L"");
    MsgArgs a = { text, cancel, danger };
    return DialogBoxIndirectParamW(hInst, (LPCDLGTEMPLATEW)t.mem, owner, MsgProc, (LPARAM)&a) == IDOK;
}

static void clampCustom(int& w, int& h, int& m) {
    w = imax(MINW, imin(MAXW, w));
    h = imax(MINH, imin(MAXH, h));
    m = imax(1, imin(w * h - 1, m));
}
static int readInt(HWND d, int id) {
    BOOL ok = FALSE;
    const UINT v = GetDlgItemInt(d, id, &ok, FALSE);
    return ok ? (int)imin((int)v, 1000000) : 0;
}
static void updateHint(HWND d) {
    int w = readInt(d, IDC_W), h = readInt(d, IDC_H), m = readInt(d, IDC_M);
    clampCustom(w, h, m);
    wchar_t t[96];
    wsprintfW(t, T(L"Буде: %d×%d, %d мін (%d%%), макс. %d", L"Result: %d×%d, %d mines (%d%%), max %d"), w, h, m, m * 100 / (w * h), w * h - 1);
    SetDlgItemTextW(d, IDC_HINT, t);
}

static INT_PTR CALLBACK CustomProc(HWND d, UINT msg, WPARAM wp, LPARAM lp) {
    INT_PTR res;
    if (dlgTheme(d, msg, wp, lp, &res)) return res;
    switch (msg) {
    case WM_INITDIALOG:
        dlgInit(d, IDOK);
        for (int id = IDC_W; id <= IDC_M; ++id) SendDlgItemMessageW(d, id, EM_LIMITTEXT, 4, 0);
        SetDlgItemInt(d, IDC_W, (UINT)customW, FALSE);
        SetDlgItemInt(d, IDC_H, (UINT)customH, FALSE);
        SetDlgItemInt(d, IDC_M, (UINT)customM, FALSE);
        updateHint(d);
        SetFocus(GetDlgItem(d, IDC_W));
        SendDlgItemMessageW(d, IDC_W, EM_SETSEL, 0, -1);
        return FALSE;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDOK: {
            int w = readInt(d, IDC_W), h = readInt(d, IDC_H), m = readInt(d, IDC_M);
            clampCustom(w, h, m);
            customW = w; customH = h; customM = m;
            kvSetInt(profKv, L"customW", w); kvSetInt(profKv, L"customH", h); kvSetInt(profKv, L"customM", m);
            saveProfPending = true;
            EndDialog(d, 1);
            return TRUE;
        }
        case IDCANCEL: EndDialog(d, 0); return TRUE;
        case IDC_W: case IDC_H: case IDC_M:
            if (HIWORD(wp) == EN_CHANGE) updateHint(d);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static void customDialog() {
    static wchar_t lw[32], lh[32];
    wsprintfW(lw, T(L"Ширина (%d–%d):", L"Width (%d–%d):"), (int)MINW, (int)MAXW);
    wsprintfW(lh, T(L"Висота (%d–%d):", L"Height (%d–%d):"), (int)MINH, (int)MAXH);
    const DWORD EDIT = WS_TABSTOP | ES_NUMBER | ES_AUTOHSCROLL;
    DlgTemplate t;
    t.header(T(L"Свій розмір поля", L"Custom board"), 9, 184, 110);
    t.item(SS_LEFT, 14, 14, 84, 9, 0xFFFF, 0x0082, lw);
    t.item(EDIT, 110, 14, 58, 9, IDC_W, 0x0081, L"");
    t.item(SS_LEFT, 14, 34, 84, 9, 0xFFFF, 0x0082, lh);
    t.item(EDIT, 110, 34, 58, 9, IDC_H, 0x0081, L"");
    t.item(SS_LEFT, 14, 54, 84, 9, 0xFFFF, 0x0082, T(L"Мін:", L"Mines:"));
    t.item(EDIT, 110, 54, 58, 9, IDC_M, 0x0081, L"");
    t.item(SS_LEFT, 14, 72, 160, 9, IDC_HINT, 0x0082, L"");
    t.item(BS_OWNERDRAW | WS_TABSTOP, 62, 88, 54, 15, IDOK, 0x0080, L"OK");
    t.item(BS_OWNERDRAW | WS_TABSTOP, 120, 88, 54, 15, IDCANCEL, 0x0080, T(L"Скасувати", L"Cancel"));
    if (DialogBoxIndirectParamW(hInst, (LPCDLGTEMPLATEW)t.mem, hwnd, CustomProc, 0) == 1) setLevel(3);
}

static void fillProfiles(HWND d) {
    static wchar_t names[64][32];
    const int n = listProfiles(names, 64);
    SendDlgItemMessageW(d, IDC_PLIST, LB_RESETCONTENT, 0, 0);
    bool haveCur = false;
    for (int i = 0; i < n; ++i) { SendDlgItemMessageW(d, IDC_PLIST, LB_ADDSTRING, 0, (LPARAM)names[i]); if (!wcmp(names[i], profName)) haveCur = true; }
    if (!haveCur) SendDlgItemMessageW(d, IDC_PLIST, LB_ADDSTRING, 0, (LPARAM)profName);
    const LRESULT k = SendDlgItemMessageW(d, IDC_PLIST, LB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)profName);
    SendDlgItemMessageW(d, IDC_PLIST, LB_SETCURSEL, k == LB_ERR ? 0 : k, 0);
    wchar_t info[160];
    wsprintfW(info, T(L"Зараз: %s (рівень %d, ◎ %I64d)", L"Current: %s (level %d, ◎ %I64d)"), profName, playerLevel(), coins());
    SetDlgItemTextW(d, IDC_PINFO, info);
}
static bool selectedProfile(HWND d, wchar_t* out) {
    const LRESULT k = SendDlgItemMessageW(d, IDC_PLIST, LB_GETCURSEL, 0, 0);
    if (k == LB_ERR || SendDlgItemMessageW(d, IDC_PLIST, LB_GETTEXTLEN, k, 0) >= 32) return false;
    SendDlgItemMessageW(d, IDC_PLIST, LB_GETTEXT, k, (LPARAM)out);
    return true;
}
static bool readName(HWND d, wchar_t* out) {
    GetDlgItemTextW(d, IDC_PNAME, out, 32);
    if (validName(out)) return true;
    msgDialog(d, T(L"Профіль", L"Profile"), T(L"Ім'я: 1–24 символи, без \\ / : * ? \" < > | і без крапки чи пробілу в кінці.", L"Name: 1–24 characters, no \\ / : * ? \" < > | and no dot or space at the end."), T(L"Зрозуміло", L"Got it"));
    return false;
}

static INT_PTR CALLBACK ProfileProc(HWND d, UINT msg, WPARAM wp, LPARAM lp) {
    wchar_t a[32], b[32], pa[MAX_PATH + 40], pb[MAX_PATH + 40];
    INT_PTR res;
    if (dlgTheme(d, msg, wp, lp, &res)) return res;
    switch (msg) {
    case WM_INITDIALOG:
        dlgInit(d, IDC_PSEL);
        SendDlgItemMessageW(d, IDC_PNAME, EM_LIMITTEXT, 24, 0);
        fillProfiles(d);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDC_PLIST:
            if (HIWORD(wp) != LBN_DBLCLK) return TRUE;
            [[fallthrough]];
        case IDC_PSEL:
            if (selectedProfile(d, a) && wcmp(a, profName)) switchProfile(a);
            EndDialog(d, 1);
            return TRUE;
        case IDC_PNEW:
            if (!readName(d, a)) return TRUE;
            if (profileExists(a) || sameName(a, profName)) { msgDialog(d, T(L"Профіль", L"Profile"), T(L"Такий профіль уже є.", L"This profile already exists."), T(L"Зрозуміло", L"Got it")); return TRUE; }
            worldPathOf(pa, a);
            DeleteFileW(pa);
            switchProfile(a);
            saveProfNow();
            fillProfiles(d);
            SetDlgItemTextW(d, IDC_PNAME, L"");
            return TRUE;
        case IDC_PREN: {
            if (!selectedProfile(d, a) || !readName(d, b)) return TRUE;
            if (profileExists(b)) { msgDialog(d, T(L"Профіль", L"Profile"), T(L"Такий профіль уже є.", L"This profile already exists."), T(L"Зрозуміло", L"Got it")); return TRUE; }
            const bool cur = sameName(a, profName);
            if (cur) saveProfNow();
            profPath(pa, a); profPath(pb, b);
            if (!MoveFileW(pa, pb)) { msgDialog(d, T(L"Профіль", L"Profile"), T(L"Не вдалося перейменувати файл профілю.", L"Couldn't rename the profile file."), T(L"Зрозуміло", L"Got it")); return TRUE; }
            worldPathOf(pa, a); worldPathOf(pb, b);
            if (GetFileAttributesW(pa) != INVALID_FILE_ATTRIBUTES) MoveFileExW(pa, pb, MOVEFILE_REPLACE_EXISTING);
            else DeleteFileW(pb);
            if (cur) { wcpy(profName, b); saveAppPending = true; setTitle(); refreshAll(); }
            fillProfiles(d);
            SetDlgItemTextW(d, IDC_PNAME, L"");
            return TRUE;
        }
        case IDC_PDEL: {
            if (!selectedProfile(d, a)) return TRUE;
            wchar_t q[200];
            wsprintfW(q, T(L"Видалити профіль «%s» назавжди?\nЙого рівень, монети, покупки й статистика зникнуть.", L"Delete profile “%s” forever?\nIts level, coins, purchases and stats will be gone."), a);
            if (!msgDialog(d, T(L"Видалити профіль", L"Delete profile"), q, T(L"Видалити", L"Delete"), T(L"Скасувати", L"Cancel"), true)) return TRUE;
            if (sameName(a, profName)) {
                static wchar_t names[64][32];
                const int n = listProfiles(names, 64);
                const wchar_t* next = nullptr;
                for (int i = 0; i < n && !next; ++i) if (!sameName(names[i], a)) next = names[i];
                if (!next) {
                    next = sameName(a, T(L"Гравець", L"Player")) ? T(L"Гравець 2", L"Player 2") : T(L"Гравець", L"Player");
                    worldPathOf(pb, next);
                    DeleteFileW(pb);
                }
                switchProfile(next);
                saveProfNow();
            }
            profPath(pa, a);
            DeleteFileW(pa);
            worldPathOf(pa, a);
            DeleteFileW(pa);
            fillProfiles(d);
            return TRUE;
        }
        case IDCANCEL: EndDialog(d, 0); return TRUE;
        }
        break;
    }
    return FALSE;
}

static void profileDialog() {
    const DWORD BTN = BS_OWNERDRAW | WS_TABSTOP;
    DlgTemplate t;
    t.header(T(L"Профілі", L"Profiles"), 11, 256, 196);
    t.item(SS_LEFT, 14, 10, 228, 9, 0xFFFF, 0x0082, T(L"Кожен профіль має свій рівень, монети й статистику:", L"Each profile has its own level, coins and stats:"));
    t.item(LBS_NOTIFY | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS | LBS_NOINTEGRALHEIGHT | WS_VSCROLL | WS_TABSTOP, 18, 30, 132, 98, IDC_PLIST, 0x0083, L"");
    t.item(BTN, 162, 26, 80, 15, IDC_PSEL, 0x0080, T(L"Вибрати", L"Select"));
    t.item(BTN, 162, 45, 80, 15, IDC_PREN, 0x0080, T(L"Перейменувати", L"Rename"));
    t.item(BTN, 162, 64, 80, 15, IDC_PDEL, 0x0080, T(L"Видалити…", L"Delete…"));
    t.item(SS_LEFT, 162, 88, 80, 40, IDC_PHINT, 0x0082, T(L"Щоб перейменувати: виділи профіль і впиши нове ім'я.", L"To rename: select a profile and type a new name."));
    t.item(SS_LEFT, 14, 140, 136, 9, 0xFFFF, 0x0082, T(L"Нове ім'я:", L"New name:"));
    t.item(WS_TABSTOP | ES_AUTOHSCROLL, 18, 156, 128, 9, IDC_PNAME, 0x0081, L"");
    t.item(BTN, 162, 153, 80, 15, IDC_PNEW, 0x0080, T(L"Створити", L"Create"));
    t.item(SS_LEFT, 14, 180, 150, 9, IDC_PINFO, 0x0082, L"");
    t.item(BTN, 188, 176, 54, 15, IDCANCEL, 0x0080, T(L"Закрити", L"Close"));
    DialogBoxIndirectParamW(hInst, (LPCDLGTEMPLATEW)t.mem, hwnd, ProfileProc, 0);
}

enum { IDC_INPUT = 410 };
struct InputArgs { wchar_t* buf; int cap; };
static INT_PTR CALLBACK InputProc(HWND d, UINT msg, WPARAM wp, LPARAM lp) {
    INT_PTR res;
    if (dlgTheme(d, msg, wp, lp, &res)) return res;
    switch (msg) {
    case WM_INITDIALOG: {
        const InputArgs* a = (const InputArgs*)lp;
        SetWindowLongPtrW(d, DWLP_USER, lp);
        dlgInit(d, IDOK);
        SendDlgItemMessageW(d, IDC_INPUT, EM_LIMITTEXT, (WPARAM)(a->cap - 1), 0);
        SetDlgItemTextW(d, IDC_INPUT, a->buf);
        SetFocus(GetDlgItem(d, IDC_INPUT));
        SendDlgItemMessageW(d, IDC_INPUT, EM_SETSEL, 0, -1);
        return FALSE;
    }
    case WM_COMMAND:
        if (LOWORD(wp) == IDOK) {
            const InputArgs* a = (const InputArgs*)GetWindowLongPtrW(d, DWLP_USER);
            wchar_t t[64];
            GetDlgItemTextW(d, IDC_INPUT, t, 64);
            const wchar_t* s = t;
            while (*s == ' ') ++s;
            int n = wlen(s);
            while (n > 0 && s[n - 1] == ' ') --n;
            if (!n) { MessageBeep(MB_ICONWARNING); return TRUE; }
            for (int k = 0; k < n && k < a->cap - 1; ++k) a->buf[k] = s[k] == '[' || s[k] == ']' ? '-' : s[k];
            a->buf[imin(n, a->cap - 1)] = 0;
            EndDialog(d, IDOK);
            return TRUE;
        }
        if (LOWORD(wp) == IDCANCEL) { EndDialog(d, IDCANCEL); return TRUE; }
        break;
    }
    return FALSE;
}

static bool inputDialog(HWND owner, const wchar_t* title, const wchar_t* prompt, wchar_t* buf, int cap) {
    DlgTemplate t;
    t.header(title, 4, 210, 78);
    t.item(SS_LEFT | SS_NOPREFIX, 14, 12, 182, 9, 0xFFFF, 0x0082, prompt);
    t.item(WS_TABSTOP | ES_AUTOHSCROLL, 14, 28, 182, 11, IDC_INPUT, 0x0081, L"");
    t.item(BS_OWNERDRAW | WS_TABSTOP, 84, 52, 54, 15, IDOK, 0x0080, L"OK");
    t.item(BS_OWNERDRAW | WS_TABSTOP, 142, 52, 54, 15, IDCANCEL, 0x0080, T(L"Скасувати", L"Cancel"));
    InputArgs a = { buf, cap };
    return DialogBoxIndirectParamW(hInst, (LPCDLGTEMPLATEW)t.mem, owner, InputProc, (LPARAM)&a) == IDOK;
}
