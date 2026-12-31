// Pasek Zadan by Paker - podglad okien pod Alt+Tab
// Trzymajac Alt, mozna wpisac kawalek tytulu albo wybrac okno cyfra 1-9.
// Skrot przejmuje hak klawiatury w osobnym watku. Reaguje tylko na Alt+Tab, Win+V i Win+E (gdy sa wlaczone w ustawieniach) i na kilka klawiszy, gdy okno przelaczania jest otwarte; niczego nie zapisuje.
// Gdy program stoi, gra zajmuje caly ekran albo na wierzchu jest okno administratora, dziala zwykle Alt+Tab z Windows.
#pragma once
enum { S_NEXT, S_PREV, S_LEFT, S_RIGHT, S_UP, S_DOWN, S_CLOSE, S_GO, S_ESC, S_CLEAR, S_KEY = 0x10000 }; static const UINT WM_SWITCH = WM_APP + 9;
static std::atomic<bool> g_swUse{ false }, g_swAct{ false }; static std::atomic<int> g_swWait{ 0 }; static DWORD g_swTid;
static void swSend(int c) { g_swWait++; if (!PostMessageW(g_main, WM_SWITCH, c, 0)) g_swWait--; }
static int swCmd(DWORD v, bool shift) { // -1: nie dla nas
    return v == VK_TAB ? shift ? S_PREV : S_NEXT : v == VK_LEFT ? S_LEFT : v == VK_RIGHT ? S_RIGHT : v == VK_UP ? S_UP : v == VK_DOWN ? S_DOWN : v == VK_DELETE ? S_CLOSE : v == VK_RETURN || v == VK_SPACE ? S_GO : v == VK_ESCAPE ? S_ESC : v == VK_BACK ? S_CLEAR : -1; }
static bool swType(DWORD v) { return (v >= '1' && v <= '9') || (v >= 'A' && v <= 'Z') || (v >= 0xBA && v <= 0xC0) || (v >= 0xDB && v <= 0xDF) || v == 0xE2; } // klawisze, z ktorych sklada sie szukany tytul; litery rozpoznaje dopiero glowny watek, wedlug ukladu klawiatury
static void swBlank() { INPUT i[2] = {}; for (auto& x : i) { x.type = INPUT_KEYBOARD; x.ki.wVk = 0xE8; } i[1].ki.dwFlags = KEYEVENTF_KEYUP; SendInput(2, i, sizeof(INPUT)); } // pusty klawisz: po samym Alt programy otwieralyby swoje menu, a po samym Win otwieraloby sie menu Start
static LRESULT CALLBACK swKey(int code, WPARAM w, LPARAM l) {
    static bool ate[256]; if (code != HC_ACTION) return CallNextHookEx(0, code, w, l);
    auto& k = *(KBDLLHOOKSTRUCT*)l; bool up = k.flags & LLKHF_UP; DWORD v = k.vkCode & 255; auto held = [](int c) { return GetAsyncKeyState(c) < 0; };
    if (up && ate[v]) { ate[v] = false; return 1; } // puszczenie klawisza, ktorego nacisniecie zatrzymalismy
    if (g_swAct) {
        if (v == VK_MENU || v == VK_LMENU || v == VK_RMENU) { if (!up) return 1; g_swAct = false; swSend(S_GO); }
        else if (!up) { int c = swCmd(v, held(VK_SHIFT)); if (c < 0 && swType(v) && !held(VK_LWIN) && !held(VK_RWIN)) c = S_KEY | (int)v | (int)(k.scanCode & 255) << 8; if (c >= 0) { ate[v] = true; if (c == S_ESC || c == S_GO) g_swAct = false; swSend(c); return 1; } }
    } else if (!up && v == VK_TAB && (k.flags & LLKHF_ALTDOWN) && g_swUse && g_swWait < 8 && !held(VK_CONTROL) && !held(VK_LWIN) && !held(VK_RWIN)) {
        ate[v] = g_swAct = true; swBlank();
        swSend(held(VK_SHIFT) ? S_PREV : S_NEXT); return 1;
    } else if (!up && v == 'V' && g_clUse && (held(VK_LWIN) || held(VK_RWIN)) && !held(VK_CONTROL) && !held(VK_SHIFT) && !held(VK_MENU)) { // trzymany klawisz powtarza sie, ale okienko otwieramy raz
        if (!ate[v]) { ate[v] = true; swBlank(); PostMessageW(g_main, WM_REMOTE, 7, 0); } return 1;
    } else if (!up && v == 'E' && g_plUse && (held(VK_LWIN) || held(VK_RWIN)) && !held(VK_CONTROL) && !held(VK_SHIFT) && !held(VK_MENU)) {
        if (!ate[v]) { ate[v] = true; swBlank(); PostMessageW(g_main, WM_REMOTE, 8, 0); } return 1;
    }
    return CallNextHookEx(0, code, w, l);
}
static DWORD WINAPI swThread(void*) {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST); HHOOK h = SetWindowsHookExW(WH_KEYBOARD_LL, swKey, g_inst, 0); SetTimer(0, 0, 300000, 0); MSG m;
    while (GetMessageW(&m, 0, 0, 0) > 0) if (m.message == WM_TIMER && !g_swAct) { if (h) UnhookWindowsHookEx(h); h = SetWindowsHookExW(WH_KEYBOARD_LL, swKey, g_inst, 0); } // Windows potrafi po cichu odlaczyc hak, np. po uspieniu
    if (h) UnhookWindowsHookEx(h);
    return 0;
}
static void swSetup() { // wlacza albo wylacza zgodnie z ustawieniem
    g_swUse = g_s.alttab && !g_fgFull; g_plUse = g_s.pliki && !g_fgFull && !plExe().empty(); bool need = g_s.alttab || g_s.clip || g_s.pliki; if (need && !g_swTid) { if (HANDLE t = CreateThread(0, 0, swThread, 0, 0, &g_swTid)) CloseHandle(t); else g_swTid = 0; } else if (!need && g_swTid) { PostThreadMessageW(g_swTid, WM_QUIT, 0, 0); g_swTid = 0; }
}

// ---------- kolejnosc okien: ostatnio uzywane pierwsze ----------
static std::vector<HWND> g_mru;
static void swSeen(HWND h) { if (!h) return; HWND r = GetAncestor(h, GA_ROOTOWNER); for (HWND x : { h, r }) if (x) { g_mru.erase(std::remove(g_mru.begin(), g_mru.end(), x), g_mru.end()); g_mru.insert(g_mru.begin(), x); } if (g_mru.size() > 200) g_mru.resize(200); }
static void swOrder(std::vector<HWND>& v, const std::vector<HWND>& mru) { std::map<HWND, size_t> m; for (size_t i = 0; i < mru.size(); i++) m.emplace(mru[i], i); auto at = [&](HWND h) { auto i = m.find(h); return i == m.end() ? mru.size() : i->second; }; std::stable_sort(v.begin(), v.end(), [&](HWND a, HWND b) { return at(a) < at(b); }); }

// ---------- uklad ----------
struct SwWin { HWND h = 0; ws title, icon, name; Bitmap* own = 0; HTHUMBNAIL th = 0; double ar = 1.6, x = 0, y = 0, w = 0; int row = 0, demo = 0, ord = 0; };
static std::vector<SwWin> g_sw, g_swOff; static ws g_swQ; static double g_swPad; static bool g_swHere; // g_swOff: okna, ktore nie pasuja do wpisanych liter g_swQ; g_swPad: miejsce na nie u gory; g_swHere: pierwsze okno jest tym, w ktorym ktos juz pracuje
static int g_swSel, g_swTop, g_swRows, g_swVis; static double g_swT, g_swW, g_swH; static bool g_swX, g_swShown; static Layer g_swL; static Bitmap* g_swBack; static RECT g_swAt; static POINT g_swMouse;
static const double SWP = 16, SWG = 8, SWB = 8, SWHEAD = 32; // brzeg okna, odstep kart, brzeg karty, naglowek karty
static double swCardH() { return SWB * 2 + SWHEAD + g_swT; }
static void swLayout(double maxW, double maxH) { // najwieksze podgladzy, ktore mieszcza sie na ekranie; gdy okien jest bardzo duzo, wiersze sie przewijaja
    maxH -= g_swPad; const double least = g_swPad > 0 ? min(300., maxW - 2 * SWP) : 0; double widest = 0; auto rows = [&](double t) {
        double x = 0; int r = 0; widest = least; for (auto& s : g_sw) { s.w = min(maxW - 2 * SWP, max(124., min(2.2, max(.6, s.ar)) * t) + 2 * SWB); if (x > 0 && x + s.w > maxW - 2 * SWP) { x = 0; r++; } s.x = x; s.row = r; x += s.w; widest = max(widest, x); x += SWG; } return r + 1; };
    for (g_swT = 170; ; g_swT -= 10) { g_swRows = rows(g_swT); if (g_swRows * (swCardH() + SWG) - SWG + 2 * SWP <= maxH || g_swT <= 80) break; }
    g_swVis = min(g_swRows, max(1, (int)((maxH - 2 * SWP + SWG) / (swCardH() + SWG)))); g_swW = widest + 2 * SWP; g_swH = g_swVis * (swCardH() + SWG) - SWG + 2 * SWP + g_swPad;
    for (size_t a = 0, b; a < g_sw.size(); a = b) { for (b = a; b < g_sw.size() && g_sw[b].row == g_sw[a].row; b++) {} double off = SWP + (widest - (g_sw[b - 1].x + g_sw[b - 1].w)) / 2; for (size_t i = a; i < b; i++) g_sw[i].x += off; } // wiersze na srodku
}
static void swScroll() { int n = (int)g_sw.size(); if (!n) return; g_swSel = max(0, min(n - 1, g_swSel)); int r = g_sw[g_swSel].row; g_swTop = max(0, min(g_swRows - g_swVis, min(r, max(g_swTop, r - g_swVis + 1)))); for (auto& s : g_sw) s.y = SWP + g_swPad + (s.row - g_swTop) * (swCardH() + SWG); }
static bool swSeenRow(const SwWin& s) { return s.row >= g_swTop && s.row < g_swTop + g_swVis; }
static int swMove(int c) { // ktore okno po strzalce albo Tab
    int n = (int)g_sw.size(), i = g_swSel; if (!n) return 0;
    if (c == S_NEXT || c == S_RIGHT) return (i + 1) % n;
    if (c == S_PREV || c == S_LEFT) return (i + n - 1) % n;
    int r = (g_sw[i].row + (c == S_DOWN ? 1 : g_swRows - 1)) % g_swRows; double cx = g_sw[i].x + g_sw[i].w / 2, best = 1e9; for (int k = 0; k < n; k++) if (g_sw[k].row == r) { double d = fabs(g_sw[k].x + g_sw[k].w / 2 - cx); if (d < best) { best = d; i = k; } } return i;
}

// ---------- wpisywanie tytulu ----------
static ws swFold(const ws& s) { // male litery bez ogonkow: "zol" znajduje "Żółw"
    ws a = lower(s), r; for (auto& c : a) if (c == L'\u0142') c = L'l'; else if (c == L'\u0131') c = L'i'; int n = a.empty() ? 0 : FoldStringW(MAP_COMPOSITE, a.c_str(), (int)a.size(), 0, 0); if (n <= 0) return a;
    ws b(n, 0); FoldStringW(MAP_COMPOSITE, a.c_str(), (int)a.size(), &b[0], n); for (wchar_t c : b) if (c < 0x300 || c > 0x36F) r += c; return r;
}
static bool swMatch(const SwWin& s, const ws& q) { return q.empty() || swFold(s.title + L" " + s.name).find(swFold(q)) != ws::npos; }
static bool swFilter(const ws& q) { // false: nic nie pasuje i zostaje poprzednia lista
    std::vector<SwWin> all = g_sw, on, off; all.insert(all.end(), g_swOff.begin(), g_swOff.end()); std::sort(all.begin(), all.end(), [](const SwWin& a, const SwWin& b) { return a.ord < b.ord; });
    for (auto& s : all) (swMatch(s, q) ? on : off).push_back(s);
    if (on.empty()) return false;
    g_sw.swap(on); g_swOff.swap(off); g_swQ = q; g_swPad = q.empty() ? 0 : 38; g_swTop = 0; g_swSel = g_swHere && g_sw.size() > 1 && g_sw[0].ord == 0 ? 1 : 0; return true;
}
static wchar_t swChar(int c) { // znak klawisza w ukladzie klawiatury okna na wierzchu, bez Alt i Shift
    BYTE st[256] = {}; wchar_t b[8] = L""; HWND f = GetForegroundWindow(); int n = ToUnicodeEx(c & 255, c >> 8 & 255, st, b, 8, 4, GetKeyboardLayout(f ? GetWindowThreadProcessId(f, 0) : 0)); return n == 1 && IsCharAlphaNumericW(b[0]) ? b[0] : 0;
}

// ---------- rysowanie ----------
static void swDemo(G& q, int n, double x, double y, double w, double h) { // zmyslone okno na obrazy do instrukcji
    q.rr(x, y, w, h, 3, Color(255, 250, 251, 253)); q.rr(x, y, w, h * .11, 3, Color(255, 226, 232, 241)); const Color c[] = { Color(255, 64, 134, 214), Color(255, 232, 140, 60), Color(255, 88, 168, 112), Color(255, 150, 110, 200) }; Color a = c[n % 4], g(255, 206, 213, 224);
    if (n % 4 == 1) for (int i = 0; i < 6; i++) q.rr(x + w * (.07 + i % 3 * .3), y + h * (.2 + i / 3 * .38), w * .25, h * .3, 4, i % 2 ? a : g);
    else if (n % 4 == 2) for (int i = 0; i < 6; i++) q.rr(x + w * .08, y + h * (.22 + i * .11), w * (i % 3 == 2 ? .5 : .82), h * .035, 1, g);
    else { q.rr(x, y + h * .11, w * .24, h * .89, 0, Color(255, 238, 242, 248)); for (int i = 0; i < 5; i++) { q.rr(x + w * .04, y + h * (.2 + i * .12), w * .15, h * .04, 1, g); q.rr(x + w * .3, y + h * (.2 + i * .14), h * .08, h * .08, 2, a); q.rr(x + w * .3 + h * .12, y + h * (.22 + i * .14), w * .45, h * .035, 1, g); } }
}
static RectF swXAt(const SwWin& s) { return RectF((REAL)(s.x + s.w - SWB - 24), (REAL)(s.y + SWB), 24, 24); }
static void swPaint(G& q) {
    if (g_swPad > 0) { double w = min(g_swW - 2 * SWP, q.tw(g_swQ, 15, true) + 58), x = (g_swW - w) / 2; q.rr(x, SWP - 4, w, 32, 16, g_t.tile); q.icon("M10.500 4a6.500 6.500 0 1 0 0 13a6.500 6.500 0 1 0 0 -13M15.500 15.500L20 20", x + 12, SWP + 3, 18, g_t.acc); q.text(g_swQ, x + 38, SWP - 4, w - 48, 32, 15, g_t.ink, true); }
    int is = (int)(22 * g_k + .5), big = (int)(56 * g_k + .5);
    for (size_t n = 0; n < g_sw.size(); n++) {
        auto& s = g_sw[n]; if (!swSeenRow(s)) continue; bool on = (int)n == g_swSel; double x = s.x, y = s.y, w = s.w, h = swCardH(), tx = x + SWB, ty = y + SWB + SWHEAD, tw = w - 2 * SWB;
        q.rr(x, y, w, h, 12, on ? g_t.hov : g_t.tile); if (on) q.ring(x, y, w, h, 12, g_t.acc, 3);
        Bitmap* b = s.own ? s.own : s.icon.empty() ? 0 : getIcon(s.icon, is); auto letter = [&](double X, double Y, double z) { q.rr(X, Y, z, z, z * .27, g_t.acc); q.text(cap((s.name.empty() ? s.title.empty() ? ws(L"?") : s.title : s.name).substr(0, 1)), X, Y, z, z, z * .55, g_t.onAcc, true, 1); };
        if (b) taskIcon(q, b, tx + 2, y + SWB + 1, 22, g_t.dark); else letter(tx + 2, y + SWB + 1, 22);
        q.text(s.title.empty() ? s.name : s.title, tx + 31, y + SWB, tw - 31 - (on ? 26 : n < 9 ? 18 : 0), 24, 13.5, g_t.ink, on); if (!on && n < 9) q.text(std::to_wstring(n + 1), tx + tw - 16, y + SWB, 14, 24, 12.5, g_t.dim, true, 2);
        if (on) { RectF r = swXAt(s); if (g_swX) q.rr(r.X, r.Y, r.Width, r.Height, 7, argb(255, 200, 48, 40)); q.icon("M6 6L18 18M18 6L6 18", r.X + 4, r.Y + 4, 16, g_swX ? Color(255, 255, 255) : g_t.ink, false, 2.6); }
        if (s.demo) { double dw = min(tw, g_swT * s.ar); swDemo(q, s.demo - 1, tx + (tw - dw) / 2, ty, dw, g_swT); continue; }
        if (s.th) continue; // podglad rysuje Windows
        q.rr(tx, ty, tw, g_swT, 8, g_t.tile); b = s.own ? s.own : s.icon.empty() ? 0 : getIcon(s.icon, big); double z = min(56., g_swT * .6); if (b) taskIcon(q, b, tx + (tw - z) / 2, ty + (g_swT - z) / 2, z, g_t.dark); else letter(tx + (tw - z) / 2, ty + (g_swT - z) / 2, z); // zwiniete okno: duza ikona
    }
}
static void swThumbs() {
    for (auto& s : g_swOff) if (s.th) { DWM_THUMBNAIL_PROPERTIES p = {}; p.dwFlags = DWM_TNP_VISIBLE; DwmUpdateThumbnailProperties(s.th, &p); }
    for (auto& s : g_sw) if (s.th) { // caly podglad w polu karty, z zachowaniem proporcji
        DWM_THUMBNAIL_PROPERTIES p = {}; double tw = s.w - 2 * SWB, w = min(tw, g_swT * s.ar), h = w / s.ar, x = s.x + SWB + (tw - w) / 2, y = s.y + SWB + SWHEAD + (g_swT - h) / 2;
        p.dwFlags = DWM_TNP_VISIBLE | DWM_TNP_RECTDESTINATION | DWM_TNP_OPACITY; p.opacity = 255; p.fVisible = swSeenRow(s); p.rcDestination = { (LONG)(x * g_k + .5), (LONG)(y * g_k + .5), (LONG)((x + w) * g_k + .5), (LONG)((y + h) * g_k + .5) }; DwmUpdateThumbnailProperties(s.th, &p); }
}
static void swDraw() {
    if (!g_swShown) return;
    int w = (int)ceil(g_swW * g_k), h = (int)ceil(g_swH * g_k), x = (g_work.left + g_work.right - w) / 2, y = (g_work.top + g_work.bottom - h) / 2; bool lite = !g_swBack; swScroll(); if (!g_swL.size(w, h)) return;
    g_swL.draw(g_k, [&](G& q) {
        double W = w / g_k + 1, H = h / g_k + 1; q.rr(0, 0, W, H, 0, g_t.solid);
        if (!lite) { GraphicsState st = q.g.Save(); q.g.ResetTransform(); q.g.DrawImage(g_swBack, Rect(0, 0, w, h), x - g_swAt.left, y - g_swAt.top, w, h, UnitPixel); q.g.Restore(st); Color c = g_t.glass; q.rr(0, 0, W, H, 0, argb(g_t.dark ? 175 : 192, c.GetR(), c.GetG(), c.GetB())); }
        swPaint(q); q.ring(0, 0, w / g_k, h / g_k, 14, lite ? argb(110, 110, 120, 140) : g_t.line, 1.2);
    });
    RECT r; GetWindowRect(g_swL.h, &r); if (r.left != x || r.top != y || r.right - r.left != w || r.bottom - r.top != h) { int c = (int)(28 * g_k); SetWindowRgn(g_swL.h, CreateRoundRectRgn(0, 0, w + 1, h + 1, c, c), FALSE); SetWindowPos(g_swL.h, HWND_TOPMOST, x, y, w, h, SWP_NOACTIVATE); }
    if (g_test) { std::string o; for (size_t i = 0; i < g_sw.size(); i++) { auto& s = g_sw[i]; o += std::to_string((int)i == g_swSel) + "|" + std::to_string((int)(x + (s.x + s.w / 2) * g_k)) + "|" + std::to_string((int)(y + (s.y + swCardH() / 2) * g_k)) + "|" + std::to_string((ULONG_PTR)s.h) + "|" + (s.th ? "podglad" : "ikona") + "|" + u8(s.title) + "|" + (s.own || getIcon(s.icon, (int)(22 * g_k + .5)) ? "1" : "0") + "\n"; } writeFile(dataDir() + L"\\alttab.txt", o); }
    swThumbs(); InvalidateRect(g_swL.h, 0, FALSE); UpdateWindow(g_swL.h);
}

// ---------- przebieg ----------
static bool g_swOn;
static void swEnd() { KillTimer(g_swL.h, 1); KillTimer(g_swL.h, 2); g_swOn = g_swShown = g_swX = false; ShowWindow(g_swL.h, SW_HIDE); for (auto* v : { &g_sw, &g_swOff }) { for (auto& s : *v) if (s.th) DwmUnregisterThumbnail(s.th); v->clear(); } g_swQ.clear(); g_swPad = 0; delete g_swBack; g_swBack = 0; }
static void swGo(HWND h) {
    if (!IsWindow(h)) return;
    INPUT i = {}; i.type = INPUT_MOUSE; SendInput(1, &i, sizeof i); // bez tego Windows nie pozwala wysunac okna innego programu
    if (IsIconic(h)) ShowWindowAsync(h, SW_RESTORE);
    HWND p = GetLastActivePopup(h); if (!p || !IsWindowVisible(p)) p = h; if (!SetForegroundWindow(p)) SwitchToThisWindow(p, TRUE);
}
static void swBegin() {
    if (g_menuOn) EndMenu();
    tipHide(); if (g_panel != P_SET) panelClose(); rescan(); HWND f = GetForegroundWindow(), root = f ? GetAncestor(f, GA_ROOTOWNER) : 0; swSeen(f); std::vector<HWND> v; EnumWindows(enumTask, (LPARAM)&v); swOrder(v, g_mru); g_sw.clear();
    for (HWND h : v) { SwWin s; s.h = h; s.ord = (int)g_sw.size(); s.title = titleOf(h); for (auto& t : g_tasks) if (std::find(t.w.begin(), t.w.end(), h) != t.w.end()) { s.icon = t.icon; s.own = t.own; s.name = t.name; } if (!s.own && !s.icon.empty()) for (int z : { 22, 56 }) getIcon(s.icon, (int)(z * g_k + .5)); g_sw.push_back(s); } // ikony zamowione od razu, zanim okno sie pokaze
    g_swHere = !v.empty() && (v[0] == f || v[0] == root); g_swSel = g_swHere ? 0 : -1; g_swTop = 0; g_swOn = true; g_swShown = g_swX = false; GetCursorPos(&g_swMouse); SetTimer(g_swL.h, 1, 90, 0); SetTimer(g_swL.h, 2, 150, 0); // krotkie Alt+Tab przelacza od razu, bez migania oknem
}
static void swFit() { double w = (g_work.right - g_work.left) / g_k, h = (g_work.bottom - g_work.top) / g_k; swLayout(min(w - 24, max(700., w * .82)), min(h - 24, h * .86)); }
static void swShow() {
    if (g_sw.empty() || g_swShown) return;
    setTheme(); for (auto& s : g_sw) { SIZE z = {}; if (IsIconic(s.h)) continue; if (SUCCEEDED(DwmRegisterThumbnail(g_swL.h, s.h, &s.th)) && s.th && SUCCEEDED(DwmQueryThumbnailSourceSize(s.th, &z)) && z.cx > 0 && z.cy > 0) s.ar = max(.2, min(5., (double)z.cx / z.cy)); else { if (s.th) DwmUnregisterThumbnail(s.th); s.th = 0; } }
    if (g_s.style != ST_LITE && !highContrast()) { Bitmap* b = g_back; RECT at = g_backAt; g_back = 0; snapBack(g_work); g_swBack = g_back; g_swAt = g_backAt; g_back = b; g_backAt = at; }
    swFit(); g_swShown = true; swDraw(); SetWindowPos(g_swL.h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW); UpdateWindow(g_swL.h);
}
static void swClose() { if (g_swSel >= 0 && g_swSel < (int)g_sw.size()) PostMessageW(g_sw[g_swSel].h, WM_SYSCOMMAND, SC_CLOSE, 0); }
static void swDo(int c) {
    if (!g_swOn) { if (c != S_NEXT && c != S_PREV) return; swBegin(); if (c == S_PREV && g_swSel < 0) g_swSel = 0; }
    if (c == S_ESC) { swEnd(); return; }
    if (c == S_GO) { HWND h = g_swSel >= 0 && g_swSel < (int)g_sw.size() ? g_sw[g_swSel].h : 0; swEnd(); swGo(h); return; }
    if (c == S_CLOSE) { swShow(); swClose(); return; }
    if ((c == S_UP || c == S_DOWN) && !g_swShown) swShow();
    if (c >= S_KEY) {
        int v = c & 255; if (v >= '1' && v <= '9') { if (v - '1' < (int)g_sw.size()) { g_swSel = v - '1'; g_swAct = false; swDo(S_GO); } return; }
        wchar_t t = swChar(c); if (!t || g_swQ.size() >= 40) return;
        swShow(); if (swFilter(g_swQ + t)) { g_swX = false; swFit(); swDraw(); } return;
    }
    if (c == S_CLEAR) { if (!g_swQ.empty()) { swFilter(g_swQ.substr(0, g_swQ.size() - 1)); g_swX = false; swFit(); swDraw(); } return; }
    g_swX = false; g_swSel = swMove(c); swDraw();
}
static void swTick() { // co 150 ms: puszczony Alt, zamkniete okna
    if (GetAsyncKeyState(VK_MENU) >= 0) { g_swAct = false; swDo(S_GO); return; }
    HWND sel = g_swSel >= 0 && g_swSel < (int)g_sw.size() ? g_sw[g_swSel].h : 0; bool gone = false; for (size_t i = 0; i < g_sw.size();) if (!isTask(g_sw[i].h)) { if (g_sw[i].th) DwmUnregisterThumbnail(g_sw[i].th); g_sw.erase(g_sw.begin() + i); gone = true; } else i++;
    for (size_t i = 0; i < g_swOff.size();) if (!isTask(g_swOff[i].h)) { if (g_swOff[i].th) DwmUnregisterThumbnail(g_swOff[i].th); g_swOff.erase(g_swOff.begin() + i); } else i++;
    if (!gone) return;
    if (g_sw.empty() && !g_swOff.empty()) swFilter(L"");
    if (g_sw.empty()) { g_swAct = false; swEnd(); return; }
    for (size_t i = 0; i < g_sw.size(); i++) if (g_sw[i].h == sel) g_swSel = (int)i;
    g_swSel = min(g_swSel, (int)g_sw.size() - 1); if (g_swShown) { swFit(); swDraw(); }
}
static LRESULT CALLBACK swProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    Na na(0);
    switch (m) {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE; case WM_ERASEBKGND: return 1; case WM_CLOSE: return 0;
    case WM_PAINT: { PAINTSTRUCT p; HDC dc = BeginPaint(h, &p); if (g_swL.dc) BitBlt(dc, 0, 0, g_swL.w, g_swL.ht, g_swL.dc, 0, 0, SRCCOPY); EndPaint(h, &p); return 0; }
    case WM_TIMER: if (w == 1) { KillTimer(h, 1); if (g_swOn) swShow(); } else if (g_swOn) swTick(); return 0;
    case WM_MOUSEMOVE: case WM_LBUTTONUP: case WM_MBUTTONUP: {
        if (!g_swShown) return 0;
        POINT c; GetCursorPos(&c); if (m == WM_MOUSEMOVE && c.x == g_swMouse.x && c.y == g_swMouse.y) return 0; // okno pokazalo sie pod nieruchoma mysza
        g_swMouse = { -1, -1 }; double x = GET_X_LPARAM(l) / g_k, y = GET_Y_LPARAM(l) / g_k; int at = -1; for (size_t i = 0; i < g_sw.size(); i++) { auto& s = g_sw[i]; if (swSeenRow(s) && x >= s.x && x < s.x + s.w && y >= s.y && y < s.y + swCardH()) at = (int)i; } if (at < 0) return 0;
        bool cross = swXAt(g_sw[at]).Contains((REAL)x, (REAL)y); if (at != g_swSel || cross != g_swX) { g_swSel = at; g_swX = cross; swDraw(); }
        if (m == WM_MBUTTONUP || (m == WM_LBUTTONUP && cross)) swClose(); else if (m == WM_LBUTTONUP) { g_swAct = false; swDo(S_GO); }
        return 0; }
    } return DefWindowProcW(h, m, w, l);
}
