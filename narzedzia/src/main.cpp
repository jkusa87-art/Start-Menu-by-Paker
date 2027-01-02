// Narzedzia by Paker - strefy okien, okno na wierzchu, tekst z ekranu, pipeta, mikrofon, nie usypiaj, glosnik, rogi ekranu (pakersoft.com)
// Trzecia czesc programu Menu Start i Pasek Zadan. Osobny proces; niczego nie wstrzykuje do innych programow i nic nie wysyla.
#define I18N_INC "../../narzedzia/src/i18n.inc"
#define FOLDER_DANYCH L"\\Paker\\Tools"
#include "../../pasek/src/base.h"
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include "../../pasek/src/reklama.h"
#define APPNAME T(L"Narzędzia by Paker")

enum { N_STREFY, N_WIERZCH, N_TEKST, N_PIPETA, N_MIKROFON, N_CZUWAJ, N_GLOSNIK, NNARZ };
enum { R_NIC, R_PULPIT, R_MENU, R_OKNA, R_BLOKADA, NROG }; // co robi rog ekranu
enum { WM_TACKA = WM_APP + 80, WM_TEKST, WM_UZYJ, WM_UKLADAJ };
struct Ust { int wl[NNARZ] = { 1, 1, 1, 1, 1, 1, 1 }; int lit[NNARZ] = { 'Z', 'W', 'G', 'K', 'X', 0, 'H' }; int rog[4] = {}; int uklad = 0, ad = 0, autoSet = 0; } g_u; // wl: wlaczone, lit: litera w skrocie Win + Ctrl + litera
static bool g_zajete[NNARZ], g_czuwa, g_wycisz; static std::set<HWND> g_wierzch; static Layer g_pan, g_dym, g_str, g_lupa; static HWND g_snap;

// ---------- ustawienia ----------
static ws plikUst() { return dataDir() + L"\\narzedzia.txt"; }
static void zapisz() {
    std::string o = "uklad=" + std::to_string(g_u.uklad) + "\nad=" + std::to_string(g_u.ad) + "\nauto=" + std::to_string(g_u.autoSet) + "\n";
    for (int i = 0; i < NNARZ; i++) o += "wl" + std::to_string(i) + "=" + std::to_string(g_u.wl[i]) + "\nlit" + std::to_string(i) + "=" + std::to_string(g_u.lit[i]) + "\n";
    for (int i = 0; i < 4; i++) o += "rog" + std::to_string(i) + "=" + std::to_string(g_u.rog[i]) + "\n";
    writeFile(plikUst(), o);
}
static const int NUKL = 6; static bool g_bezGlosnika; // ustawienia sprzed wersji ze zmiana glosnika: jego litera mogla juz byc zajeta przez inne narzedzie
static void wczytaj() {
    std::string d; if (!readFile(plikUst(), d)) return;
    d = "\n" + d; auto v = [&](const std::string& k, int& z) { size_t i = d.find("\n" + k + "="); if (i != std::string::npos) z = atoi(d.c_str() + i + k.size() + 2); };
    v("uklad", g_u.uklad); g_u.uklad = max(0, min(NUKL - 1, g_u.uklad)); v("ad", g_u.ad); g_u.ad = max(0, g_u.ad); v("auto", g_u.autoSet);
    for (int i = 0; i < NNARZ; i++) { v("wl" + std::to_string(i), g_u.wl[i]); g_u.wl[i] = g_u.wl[i] != 0; int l = g_u.lit[i]; v("lit" + std::to_string(i), l); if (!l || (l >= 'A' && l <= 'Z')) g_u.lit[i] = l; }
    for (int i = 0; i < 4; i++) { v("rog" + std::to_string(i), g_u.rog[i]); if (g_u.rog[i] < 0 || g_u.rog[i] >= NROG) g_u.rog[i] = R_NIC; }
    g_bezGlosnika = d.find("\nlit" + std::to_string(N_GLOSNIK) + "=") == std::string::npos;
}
static void wspolneWez() { auto w = moduly::wspolne(); g_s.theme = w.tryb; g_s.lang = w.jezyk; g_lang = g_s.lang ? g_s.lang - 1 : sysLang(); g_s.skin = w.motyw; g_s.color = w.kolor; g_s.own = w.wlasny; }
static void wspolneDaj() { moduly::Wspolne w; w.tryb = g_s.theme; w.jezyk = g_s.lang; w.motyw = g_s.skin; w.kolor = g_s.color; w.wlasny = g_s.own; moduly::oglos(moduly::NARZ, w); }
static void skroty(bool on) { for (int i = 0; i < NNARZ; i++) { UnregisterHotKey(g_main, 10 + i); g_zajete[i] = false; if (on && g_u.wl[i] && g_u.lit[i]) g_zajete[i] = !RegisterHotKey(g_main, 10 + i, MOD_WIN | MOD_CONTROL | MOD_NOREPEAT, g_u.lit[i]); } }
static void wolneSkroty(int od = 0) { // pierwsze uruchomienie: litera zajeta przez Windows albo inny program zmienia sie na wolna
    for (int i = od; i < NNARZ; i++) if (g_zajete[i]) for (const char* c = "GHJLRUYAIB"; *c; c++) { bool moja = false; for (int l : g_u.lit) moja |= l == *c; if (moja || !RegisterHotKey(g_main, 10 + i, MOD_WIN | MOD_CONTROL | MOD_NOREPEAT, *c)) continue; g_u.lit[i] = *c; g_zajete[i] = false; break; }
}
static ws skrot(int i) { return g_u.lit[i] ? ws(L"Win + Ctrl + ") + (wchar_t)g_u.lit[i] : L""; }

static bool autostartNarz() { return RegGetValueW(HKEY_CURRENT_USER, RUNKEY, moduly::wpis(moduly::NARZ), RRF_RT_REG_SZ, 0, 0, 0) == 0; }

// ---------- rysunki ----------
static const char *I_STREFY = "M4 5h16v14h-16zM10.500 5v14M10.500 12h9.500", *I_WIERZCH = "M9 3.500h6l-1 6l3.500 3.500h-11l3.500 -3.500zM12 13v7.500", *I_TEKST = "M4 8v-4h4M16 4h4v4M20 16v4h-4M8 20h-4v-4M8.500 9h7M12 9v7",
    *I_PIPETA = "M4.500 19.500l1 -3.500l8 -8l2.500 2.500l-8 8zM12 6.500l5.500 5.500M14.800 9.200l2.700 -2.700a1.900 1.900 0 0 0 -2.700 -2.700l-2.700 2.700", *I_MIK = "M9 6a3 3 0 0 1 6 0v5a3 3 0 0 1 -6 0zM5.500 11.500a6.500 6.500 0 0 0 13 0M12 18v3", *I_KAWA = "M5 9h11v6a4 4 0 0 1 -4 4h-3a4 4 0 0 1 -4 -4zM16 10.500h1.500a2.200 2.200 0 0 1 0 4.500h-1.500M8.500 3.500v2.500M12.500 3.500v2.500",
    *I_MIKOFF = "M9 6a3 3 0 0 1 6 0v5a3 3 0 0 1 -6 0zM5.500 11.500a6.500 6.500 0 0 0 13 0M12 18v3M4 4l16 16";
static const char* ikona(int i) { const char* t[] = { I_STREFY, I_WIERZCH, I_TEKST, I_PIPETA, I_MIK, I_KAWA, I_VOL }; return t[i]; }
static const wchar_t* nazwa(int i) { const wchar_t* t[] = { T(L"Strefy okien"), T(L"Okno na wierzchu"), T(L"Tekst z ekranu"), T(L"Pipeta"), T(L"Wycisz mikrofon"), T(L"Nie usypiaj"), T(L"Zmień głośnik") }; return t[i]; }
static const wchar_t* opis(int i) { const wchar_t* t[] = { T(L"Układa okna obok siebie. Możesz też przeciągnąć okno z klawiszem Shift."), T(L"Przypina okno nad innymi."), T(L"Zaznacz fragment ekranu, a skopiuje z niego tekst."), T(L"Kopiuje kolor spod kursora."), T(L"Wycisza wszystkie mikrofony naraz."), T(L"Komputer i ekran nie zasną."), T(L"Przełącza dźwięk na następny głośnik albo słuchawki.") }; return t[i]; }
static const wchar_t* nazwaRogu(int i) { const wchar_t* t[] = { T(L"Nic nie rób"), T(L"Pokaż pulpit"), T(L"Otwórz menu Start"), T(L"Pokaż wszystkie okna"), T(L"Zablokuj komputer") }; return t[i]; }
static Bitmap* resBmp(int id) { static std::map<int, Bitmap*> m; auto i = m.find(id); if (i != m.end()) return i->second; Bitmap* b = 0; if (HRSRC q = FindResourceW(g_inst, MAKEINTRESOURCEW(id), RT_RCDATA)) if (IStream* s = SHCreateMemStream((const BYTE*)LockResource(LoadResource(g_inst, q)), SizeofResource(g_inst, q))) { b = new Bitmap(s); s->Release(); } return m[id] = b; }
static double skala(POINT p) { HMONITOR m = MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST); typedef HRESULT(WINAPI* F)(HMONITOR, int, UINT*, UINT*); static F f = (F)(void*)GetProcAddress(LoadLibraryW(L"shcore.dll"), "GetDpiForMonitor"); UINT x = 96, y = 96; if (f) f(m, 0, &x, &y); return x / 96.; }
static RECT miejsce(HMONITOR m) { MONITORINFO i = { sizeof i }; GetMonitorInfoW(m, &i); return i.rcWork; }
static POINT mysz() { POINT p = {}; GetCursorPos(&p); return p; }

// ---------- dymek z wynikiem ----------
static void dym(const char* ik, const ws& s, const ws& pod = L"", int kolor = -1, UINT ms = 2400) {
    POINT p = mysz(); double k = skala(p), w = 0; RECT r = miejsce(MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST)); double most = min(560., (r.right - r.left) / k - 40); ws q2 = pod; for (auto& c : q2) if (c == '\r' || c == '\n' || c == '\t') c = ' ';
    { Bitmap t(4, 4, PixelFormat32bppPARGB); Graphics g(&t); G q(g); w = min(most, max(q.tw(s, 15, true), q2.empty() ? 0 : q.tw(q2, 13)) + 74); } double h = q2.empty() ? 52 : 68;
    if (!g_dym.size((int)(w * k), (int)(h * k))) return;
    g_dym.draw(k, [&](G& q) { q.rr(0, 0, w, h, 16, g_t.solid); q.ring(0, 0, w, h, 16, g_t.line, 1.2); if (kolor >= 0) { q.rr(16, h / 2 - 15, 30, 30, 8, Color((BYTE)(kolor >> 16), (BYTE)(kolor >> 8), (BYTE)kolor)); q.ring(16, h / 2 - 15, 30, 30, 8, g_t.dim); } else q.icon(ik, 18, h / 2 - 13, 26, g_t.acc); if (q2.empty()) q.text(s, 58, 0, w - 70, h, q.fit(s, w - 72, 15, true), g_t.ink, true); else { q.text(s, 58, 12, w - 70, 22, 15, g_t.ink, true); q.text(q2, 58, 35, w - 70, 20, 13, g_t.dim); } });
    g_dym.show((r.left + r.right - g_dym.w) / 2, r.bottom - g_dym.ht - (int)(28 * k)); SetWindowPos(g_dym.h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW); SetTimer(g_main, 2, ms, 0);
}
static bool schowek(const ws& s) {
    for (int i = 0; i < 20; i++) { if (OpenClipboard(g_main)) { EmptyClipboard(); HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, (s.size() + 1) * 2); bool ok = false; if (h) { memcpy(GlobalLock(h), s.c_str(), (s.size() + 1) * 2); GlobalUnlock(h); ok = SetClipboardData(CF_UNICODETEXT, h) != 0; if (!ok) GlobalFree(h); } CloseClipboard(); return ok; } Sleep(25); } return false;
}

// ---------- okna innych programow ----------
static ws klasa(HWND h) { wchar_t b[128] = L""; GetClassNameW(h, b, 128); return b; }
static ws tytul(HWND h) { wchar_t b[200] = L""; InternalGetWindowText(h, b, 200); return b; }
static bool dobre(HWND h) { // zwykle okno, ktore da sie ukladac
    if (!h || !IsWindow(h) || !IsWindowVisible(h) || GetAncestor(h, GA_ROOT) != h) return false;
    DWORD p = 0; GetWindowThreadProcessId(h, &p); if (p == GetCurrentProcessId()) return false; DWORD cl = 0; if (SUCCEEDED(DwmGetWindowAttribute(h, 14, &cl, 4)) && cl) return false;
    LONG_PTR s = GetWindowLongPtrW(h, GWL_STYLE), e = GetWindowLongPtrW(h, GWL_EXSTYLE); if ((e & WS_EX_TOOLWINDOW) || (e & WS_EX_NOACTIVATE) || tytul(h).empty()) return false;
    ws c = klasa(h); for (auto x : { L"Progman", L"WorkerW", L"Shell_TrayWnd", L"Shell_SecondaryTrayWnd", L"Windows.UI.Core.CoreWindow", L"XamlExplorerHostIslandWindow" }) if (c == x) return false;
    if (c.compare(0, 9, L"PakerMenu") == 0 || c.compare(0, 12, L"PakerTaskbar") == 0) return false;
    return (s & WS_CAPTION) || (s & WS_THICKFRAME) || !(s & WS_CHILD);
}
static HWND przednie() { HWND h = GetAncestor(GetForegroundWindow(), GA_ROOT); if (dobre(h)) return h; for (h = GetTopWindow(0); h; h = GetWindow(h, GW_HWNDNEXT)) if (dobre(h) && !IsIconic(h)) return h; return 0; }
static void nieMozna() { dym(I_LOCK, T(L"Tego okna nie można zmienić"), T(L"Program na to nie pozwala albo działa jako administrator."), -1, 3600); }

// ---------- strefy ----------
struct Str { double x, y, w, h; };
static const std::vector<Str>& uklad(int i) { const double T3 = 1. / 3; static const std::vector<Str> u[NUKL] = { { { 0, 0, .5, 1 }, { .5, 0, .5, 1 } }, { { 0, 0, T3, 1 }, { T3, 0, T3, 1 }, { 2 * T3, 0, T3, 1 } }, { { 0, 0, .25, 1 }, { .25, 0, .5, 1 }, { .75, 0, .25, 1 } }, { { 0, 0, 2 * T3, 1 }, { 2 * T3, 0, T3, 1 } }, { { 0, 0, .5, .5 }, { .5, 0, .5, .5 }, { 0, .5, .5, .5 }, { .5, .5, .5, .5 } }, { { 0, 0, .5, 1 }, { .5, 0, .5, .5 }, { .5, .5, .5, .5 } } }; return u[i]; }
static RECT strefa(const RECT& w, const Str& s) { // ekran pionowy: uklad obrocony
    double W = w.right - w.left, H = w.bottom - w.top; Str z = H > W ? Str{ s.y, s.x, s.h, s.w } : s; return { (LONG)lround(w.left + z.x * W), (LONG)lround(w.top + z.y * H), (LONG)lround(w.left + (z.x + z.w) * W), (LONG)lround(w.top + (z.y + z.h) * H) };
}
static int strefaPod(const RECT& w, POINT p) { auto& u = uklad(g_u.uklad); for (size_t i = 0; i < u.size(); i++) { RECT r = strefa(w, u[i]); if (PtInRect(&r, p)) return (int)i; } return -1; }
static RECT g_strW; static int g_strN = -1; static HWND g_cel; static bool g_strKlik; // g_strKlik: okno wyboru po skrocie, a nie podpowiedz przy przeciaganiu
static void strRysuj() {
    int W = g_strW.right - g_strW.left, H = g_strW.bottom - g_strW.top; if (!g_str.size(W, H)) return;
    double k = skala({ g_strW.left + 1, g_strW.top + 1 }); auto& u = uklad(g_u.uklad);
    g_str.draw(k, [&](G& q) { if (g_strKlik) q.rr(0, 0, W / k, H / k, 0, argb(90, 0, 0, 0)); for (size_t i = 0; i < u.size(); i++) { RECT r = strefa(g_strW, u[i]); double x = (r.left - g_strW.left) / k + 6, y = (r.top - g_strW.top) / k + 6, w = (r.right - r.left) / k - 12, h = (r.bottom - r.top) / k - 12; bool on = (int)i == g_strN; Color a = g_t.acc; q.rr(x, y, w, h, 14, on ? argb(165, a.GetR(), a.GetG(), a.GetB()) : argb(120, 24, 31, 48)); q.ring(x, y, w, h, 14, on ? argb(255, 255, 255, 255) : argb(170, 255, 255, 255), 2); q.text(std::to_wstring(i + 1), x, y, w, h, min(72., min(w, h) * .5), argb(235, 255, 255, 255), true, 1); }
        if (g_strKlik) { ws s = T(L"Kliknij strefę albo naciśnij jej numer. Esc: anuluj."); double w = q.tw(s, 15, true) + 36, X = W / k / 2 - w / 2; q.rr(X, 24, w, 42, 21, argb(240, 24, 31, 48)); q.text(s, X, 24, w, 42, 15, argb(255, 255, 255, 255), true, 1); } });
    g_str.show(g_strW.left, g_strW.top);
}
static void strPokaz(bool klik) {
    g_strKlik = klik; LONG_PTR e = GetWindowLongPtrW(g_str.h, GWL_EXSTYLE); e = klik ? e & ~(LONG_PTR)(WS_EX_TRANSPARENT | WS_EX_NOACTIVATE) : e | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE; SetWindowLongPtrW(g_str.h, GWL_EXSTYLE, e);
    strRysuj(); SetWindowPos(g_str.h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW); if (klik) { SetForegroundWindow(g_str.h); SetFocus(g_str.h); }
}
static void strSchowaj() { g_strN = -1; ShowWindow(g_str.h, SW_HIDE); }
static bool postaw(HWND h, RECT z) { // z: widoczna ramka; niewidoczne brzegi okna doliczamy
    if (IsZoomed(h) || IsIconic(h)) ShowWindow(h, SW_RESTORE);
    bool rozmiar = GetWindowLongPtrW(h, GWL_STYLE) & WS_THICKFRAME;
    for (int i = 0; i < 2; i++) { // drugi raz: po przejsciu na ekran o innej skali okno zmienia rozmiar
        RECT a = {}, b = {}; GetWindowRect(h, &a); if (FAILED(DwmGetWindowAttribute(h, 9, &b, sizeof b)) || b.right <= b.left) b = a;
        int x = z.left - (b.left - a.left), y = z.top - (b.top - a.top), w = z.right + (a.right - b.right) - x, t = z.bottom + (a.bottom - b.bottom) - y; if (!rozmiar) { x = (z.left + z.right - (a.right - a.left)) / 2; y = (z.top + z.bottom - (a.bottom - a.top)) / 2; }
        if (!SetWindowPos(h, 0, x, y, w, t, SWP_NOZORDER | SWP_NOACTIVATE | (rozmiar ? 0 : SWP_NOSIZE))) return false;
    } return true;
}
static void strWybierz(int n) { HWND c = g_cel; auto& u = uklad(g_u.uklad); RECT w = g_strW; strSchowaj(); if (!c) return; SetForegroundWindow(c); if (n >= 0 && n < (int)u.size() && !postaw(c, strefa(w, u[n]))) nieMozna(); g_cel = 0; }
static LRESULT CALLBACK strProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_MOUSEMOVE: { int n = strefaPod(g_strW, mysz()); if (n != g_strN) { g_strN = n; strRysuj(); } return 0; }
    case WM_LBUTTONUP: strWybierz(strefaPod(g_strW, mysz())); return 0; case WM_RBUTTONUP: strWybierz(-1); return 0; case WM_SETCURSOR: SetCursor(LoadCursorW(0, IDC_HAND)); return TRUE;
    case WM_KEYDOWN: { int k = (int)uklad(g_u.uklad).size(); if (w == VK_ESCAPE) strWybierz(-1); else if (w >= '1' && w < (WPARAM)'1' + k) strWybierz((int)w - '1'); else if (w >= VK_NUMPAD1 && w < (WPARAM)VK_NUMPAD1 + k) strWybierz((int)w - VK_NUMPAD1); else if (w == VK_RETURN && g_strN >= 0) strWybierz(g_strN); else if (w == VK_RIGHT || w == VK_DOWN || w == VK_TAB) { g_strN = (g_strN + 1) % k; strRysuj(); } else if (w == VK_LEFT || w == VK_UP) { g_strN = (max(g_strN, 0) + k - 1) % k; strRysuj(); } return 0; }
    case WM_ACTIVATE: if (LOWORD(w) == WA_INACTIVE && g_strKlik && IsWindowVisible(h)) { g_cel = 0; strSchowaj(); } return 0;
    } return DefWindowProcW(h, m, w, l);
}
static HWND g_ruch; static SIZE g_ruch0; static bool g_ruchMax; static RECT g_ruchC; static int g_ruchN = -1; // przeciagane okno
static void CALLBACK ruch(HWINEVENTHOOK, DWORD e, HWND h, LONG o, LONG, DWORD, DWORD) {
    if (o != OBJID_WINDOW || !g_u.wl[N_STREFY]) return;
    if (e == EVENT_SYSTEM_MOVESIZESTART) { if (!dobre(h) || (g_strKlik && IsWindowVisible(g_str.h))) return; RECT r; GetWindowRect(h, &r); g_ruch = h; g_ruch0 = { r.right - r.left, r.bottom - r.top }; g_ruchMax = IsZoomed(h); SetTimer(g_main, 3, 30, 0); }
    else if (g_ruch) { bool b = IsWindowVisible(g_str.h) && !(GetAsyncKeyState(VK_ESCAPE) & 0x8000); int n = g_strN; KillTimer(g_main, 3); HWND c = g_ruch; g_ruch = 0; RECT w = g_strW; strSchowaj(); if (b && n >= 0) { g_ruchC = strefa(w, uklad(g_u.uklad)[n]); g_ruchN = n; PostMessageW(g_main, WM_UKLADAJ, 0, (LPARAM)c); } }
}
static void ruchCo30ms() {
    if (!g_ruch || !IsWindow(g_ruch)) { KillTimer(g_main, 3); g_ruch = 0; strSchowaj(); return; }
    RECT r; GetWindowRect(g_ruch, &r); double k = skala(mysz()); bool rozmiar = !g_ruchMax && labs(r.right - r.left - g_ruch0.cx) + labs(r.bottom - r.top - g_ruch0.cy) > 4 && k == skala({ r.left, r.top }); // zmiana rozmiaru to nie przenoszenie
    if (!(GetAsyncKeyState(VK_SHIFT) & 0x8000) || rozmiar) { if (IsWindowVisible(g_str.h)) strSchowaj(); return; }
    RECT w = miejsce(MonitorFromPoint(mysz(), MONITOR_DEFAULTTONEAREST)); int n = strefaPod(w, mysz()); bool nowe = !IsWindowVisible(g_str.h) || memcmp(&w, &g_strW, sizeof w); if (!nowe && n == g_strN) return;
    g_strW = w; g_strN = n; if (nowe) strPokaz(false); else strRysuj();
}

// ---------- mikrofony ----------
static int mikrofony(int co) { // co: -1 tylko sprawdz, 0 wlacz, 1 wycisz; wynik: -1 brak, 0 dziala przynajmniej jeden, 1 wszystkie wyciszone
    IMMDeviceEnumerator* e = 0; IMMDeviceCollection* c = 0; UINT n = 0; int jest = 0, cicho = 0; if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), 0, CLSCTX_ALL, IID_PPV_ARGS(&e)))) return -1;
    if (SUCCEEDED(e->EnumAudioEndpoints(eCapture, DEVICE_STATE_ACTIVE, &c)) && c) { c->GetCount(&n); for (UINT i = 0; i < n; i++) { IMMDevice* d = 0; IAudioEndpointVolume* v = 0; if (FAILED(c->Item(i, &d)) || !d) continue; if (SUCCEEDED(d->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, 0, (void**)&v)) && v) { if (co >= 0) v->SetMute(co != 0, 0); BOOL m = FALSE; v->GetMute(&m); jest++; cicho += m != 0; v->Release(); } d->Release(); } c->Release(); }
    e->Release(); return !jest ? -1 : cicho == jest;
}
static HICON g_ikTacka;
static void tacka(DWORD op) {
    NOTIFYICONDATAW n = { sizeof n }; n.hWnd = g_main; n.uID = 1; n.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP; n.uCallbackMessage = WM_TACKA; ws s = APPNAME; if (g_wycisz) s += ws(L"\n") + T(L"Mikrofony wyciszone"); if (g_czuwa) s += ws(L"\n") + T(L"Komputer nie zaśnie"); lstrcpynW(n.szTip, s.c_str(), 128); HICON moja = 0;
    if (g_wycisz) { int z = GetSystemMetrics(SM_CXSMICON); Bitmap b(z, z, PixelFormat32bppARGB); Graphics g(&b); Layer::prep(g, z / 24.); G q(g); q.rr(0, 0, 24, 24, 6, argb(255, 205, 45, 40)); q.icon(I_MIKOFF, 2, 2, 20, argb(255, 255, 255, 255), false, 2.4); g.Flush(FlushIntentionSync); b.GetHICON(&moja); }
    n.hIcon = moja ? moja : LoadIconW(g_inst, MAKEINTRESOURCEW(1)); Shell_NotifyIconW(op, &n); if (g_ikTacka) DestroyIcon(g_ikTacka); g_ikTacka = moja;
}

// ---------- zrzut ekranu, na ktorym zaznacza sie tekst albo kolor ----------
struct Obraz { int x = 0, y = 0, w = 0, h = 0; HDC dc = 0; HBITMAP b = 0, o = 0; DWORD* p = 0; void wolny() { if (dc) { SelectObject(dc, o); DeleteObject(b); DeleteDC(dc); } dc = 0; b = 0; p = 0; }
    bool nowy(int W, int H) { wolny(); w = W; h = H; BITMAPINFO i = {}; i.bmiHeader = { sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB }; dc = CreateCompatibleDC(0); b = CreateDIBSection(dc, &i, DIB_RGB_COLORS, (void**)&p, 0, 0); if (!b) { DeleteDC(dc); dc = 0; return false; } o = (HBITMAP)SelectObject(dc, b); return true; } };
static Obraz g_ob, g_ciem; static int g_tryb = -1; static POINT g_od; static bool g_zazn; static RECT g_zr;
static void snapKoniec() { if (g_tryb < 0) return; g_tryb = -1; g_zazn = false; ReleaseCapture(); ShowWindow(g_snap, SW_HIDE); ShowWindow(g_lupa.h, SW_HIDE); g_ob.wolny(); g_ciem.wolny(); if (g_cel) SetForegroundWindow(g_cel); g_cel = 0; }
static DWORD kolorPod(POINT p) { int x = max(0, min(g_ob.w - 1, (int)p.x - g_ob.x)), y = max(0, min(g_ob.h - 1, (int)p.y - g_ob.y)); return g_ob.p[y * g_ob.w + x] & 0xFFFFFF; }
static ws hex(DWORD c) { wchar_t b[12]; swprintf(b, 12, L"#%06X", (unsigned)c); return b; }
static ws rgb(DWORD c) { return L"rgb(" + std::to_wstring(c >> 16 & 255) + L", " + std::to_wstring(c >> 8 & 255) + L", " + std::to_wstring(c & 255) + L")"; }
static void lupa() { // powiekszenie pod kursorem
    POINT p = mysz(); double k = skala(p); const int N = 11; const double Z = 14, W = N * Z + 16, H = W + 46; if (!g_lupa.size((int)(W * k), (int)(H * k))) return; DWORD c = kolorPod(p);
    g_lupa.draw(k, [&](G& q) { q.rr(0, 0, W, H, 16, g_t.solid); q.g.SetSmoothingMode(SmoothingModeNone); for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) { DWORD v = kolorPod({ p.x + i - N / 2, p.y + j - N / 2 }); SolidBrush b(Color((BYTE)(v >> 16), (BYTE)(v >> 8), (BYTE)v)); q.g.FillRectangle(&b, RectF((REAL)(8 + i * Z), (REAL)(8 + j * Z), (REAL)Z + .5f, (REAL)Z + .5f)); } q.g.SetSmoothingMode(SmoothingModeAntiAlias); double m = 8 + N / 2 * Z; q.ring(m - 2, m - 2, Z + 4, Z + 4, 3, argb(255, 0, 0, 0), 3); q.ring(m - 1, m - 1, Z + 2, Z + 2, 2, argb(255, 255, 255, 255), 1.6); q.rr(10, W + 6, 30, 30, 8, Color((BYTE)(c >> 16), (BYTE)(c >> 8), (BYTE)c)); q.ring(10, W + 6, 30, 30, 8, g_t.dim); q.text(hex(c), 50, W + 6, W - 54, 30, 16, g_t.ink, true); q.ring(0, 0, W, H, 16, g_t.line, 1.2); });
    MONITORINFO mi = { sizeof mi }; GetMonitorInfoW(MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST), &mi); int d = (int)(22 * k), x = p.x + d, y = p.y + d; if (x + g_lupa.w > mi.rcMonitor.right) x = p.x - d - g_lupa.w; if (y + g_lupa.ht > mi.rcMonitor.bottom) y = p.y - d - g_lupa.ht; g_lupa.show(x, y);
}
static void snapStart(int tryb) {
    if (g_tryb >= 0) { snapKoniec(); return; }
    g_cel = GetForegroundWindow(); ShowWindow(g_dym.h, SW_HIDE); int x = GetSystemMetrics(SM_XVIRTUALSCREEN), y = GetSystemMetrics(SM_YVIRTUALSCREEN), w = GetSystemMetrics(SM_CXVIRTUALSCREEN), h = GetSystemMetrics(SM_CYVIRTUALSCREEN); if (!g_ob.nowy(w, h)) return; g_ob.x = x; g_ob.y = y; HDC s = GetDC(0); BitBlt(g_ob.dc, 0, 0, w, h, s, x, y, SRCCOPY | CAPTUREBLT); ReleaseDC(0, s); GdiFlush();
    if (tryb == N_TEKST) { if (!g_ciem.nowy(w, h)) { g_ob.wolny(); return; } for (size_t i = 0, n = (size_t)w * h; i < n; i++) { DWORD v = g_ob.p[i]; g_ciem.p[i] = (v >> 1 & 0x7F7F7F) + (v >> 3 & 0x1F1F1F); } }
    g_tryb = tryb; g_zazn = false; g_zr = {}; SetWindowPos(g_snap, HWND_TOPMOST, x, y, w, h, SWP_SHOWWINDOW); InvalidateRect(g_snap, 0, 0); UpdateWindow(g_snap); SetForegroundWindow(g_snap); SetFocus(g_snap);
    dym(ikona(tryb), nazwa(tryb), tryb == N_TEKST ? T(L"Zaznacz tekst myszą. Esc: anuluj.") : T(L"Kliknij kolor. Z klawiszem Shift skopiuje zapis RGB. Esc: anuluj."), -1, 3500);
    if (tryb == N_PIPETA) { lupa(); SetWindowPos(g_lupa.h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW); } // po dymku, zeby go nie zaslonil
}

// ---------- rozpoznawanie tekstu wbudowane w Windows; obraz zostaje na komputerze ----------
template <class F, class... A> static HRESULT vcall(void* p, int i, A... a) { return (*(F***)p)[i](p, a...); }
typedef HRESULT(STDMETHODCALLTYPE FnP)(void*, void**); typedef HRESULT(STDMETHODCALLTYPE FnI)(void*, int*); typedef ULONG(STDMETHODCALLTYPE FnR)(void*); typedef HRESULT(STDMETHODCALLTYPE FnQ)(void*, REFIID, void**); typedef HRESULT(STDMETHODCALLTYPE FnPP)(void*, void*, void**); typedef HRESULT(STDMETHODCALLTYPE FnAt)(void*, UINT32, void**);
static void rel(void*& p) { if (p) (*(FnR***)p)[2](p); p = 0; }
static bool cjk(wchar_t c) { return (c >= 0x3040 && c < 0x3100) || (c >= 0x3400 && c < 0xA000) || (c >= 0xFF00 && c < 0xFFF0) || (c >= 0x3000 && c < 0x3020); }
static ws bezOdstepow(const ws& s) { ws r; for (size_t i = 0; i < s.size(); i++) { if (s[i] == L' ' && i && i + 1 < s.size() && cjk(s[i - 1]) && cjk(s[i + 1])) continue; r += s[i]; } return r; } // chinski i japonski: Windows wstawia odstep po kazdym znaku
static int czytaj(const std::vector<DWORD>& px, int w, int h, ws& out) { // 0 jest wynik, 1 Windows nie ma rozpoznawania tekstu, 2 blad
    HMODULE m = LoadLibraryW(L"combase.dll"); typedef HRESULT(WINAPI* TGet)(void*, REFIID, void**); typedef HRESULT(WINAPI* TNew)(const wchar_t*, UINT32, void**); typedef HRESULT(WINAPI* TDel)(void*); typedef const wchar_t*(WINAPI* TBuf)(void*, UINT32*); if (!m) return 1;
    auto get = (TGet)(void*)GetProcAddress(m, "RoGetActivationFactory"); auto mk = (TNew)(void*)GetProcAddress(m, "WindowsCreateString"); auto del = (TDel)(void*)GetProcAddress(m, "WindowsDeleteString"); auto buf = (TBuf)(void*)GetProcAddress(m, "WindowsGetStringRawBuffer"); if (!get || !mk || !del || !buf) return 1;
    auto fab = [&](const ws& n, const GUID& g) { void *s = 0, *f = 0; if (SUCCEEDED(mk(n.c_str(), (UINT32)n.size(), &s))) { if (FAILED(get(s, g, &f))) f = 0; del(s); } return f; };
    static const GUID OCR = { 0x5BFFA85A, 0x3384, 0x3540, { 0x99, 0x40, 0x69, 0x91, 0x20, 0xD4, 0x28, 0xA8 } }, SB = { 0xDF0385DB, 0x672F, 0x4A9D, { 0x80, 0x6E, 0xC2, 0x44, 0x2F, 0x34, 0x3E, 0x86 } }, CB = { 0x320B7E22, 0x3CB0, 0x4CDF, { 0x86, 0x63, 0x1D, 0x28, 0x91, 0x00, 0x65, 0xEB } }, AI = { 0x36, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
    void *oc = fab(L"Windows.Media.Ocr.OcrEngine", OCR), *en = 0, *sb = 0, *cb = 0, *bu = 0, *bm = 0, *op = 0, *ai = 0, *re = 0, *li = 0; int r = 1, n = 0;
    if (oc) { vcall<FnP>(oc, 10, &en); if (!en) { void *v = 0, *l = 0; if (SUCCEEDED(vcall<FnP>(oc, 7, &v)) && v && SUCCEEDED(vcall<FnAt>(v, 6, (UINT32)0, &l)) && l) vcall<FnPP>(oc, 9, l, &en); rel(l); rel(v); } }
    if (en) { r = 2; sb = fab(L"Windows.Graphics.Imaging.SoftwareBitmap", SB); cb = fab(L"Windows.Security.Cryptography.CryptographicBuffer", CB); typedef HRESULT(STDMETHODCALLTYPE FnB)(void*, UINT32, BYTE*, void**); typedef HRESULT(STDMETHODCALLTYPE FnS)(void*, void*, int, int, int, void**);
        if (sb && cb && SUCCEEDED(vcall<FnB>(cb, 9, (UINT32)(px.size() * 4), (BYTE*)px.data(), &bu)) && bu && SUCCEEDED(vcall<FnS>(sb, 9, bu, 87, w, h, &bm)) && bm && SUCCEEDED(vcall<FnPP>(en, 6, bm, &op)) && op && SUCCEEDED(vcall<FnQ>(op, 0, (REFIID)AI, &ai)) && ai) { int st = 0; for (int i = 0; i < 2000; i++) { if (FAILED(vcall<FnI>(ai, 7, &st)) || st) break; Sleep(10); } if (st == 1) vcall<FnP>(op, 8, &re); }
        if (re && SUCCEEDED(vcall<FnP>(re, 6, &li)) && li) { r = 0; vcall<FnI>(li, 7, &n); for (int i = 0; i < n; i++) { void *x = 0, *s = 0; if (FAILED(vcall<FnAt>(li, 6, (UINT32)i, &x)) || !x) continue; if (SUCCEEDED(vcall<FnP>(x, 7, &s)) && s) { UINT32 z = 0; const wchar_t* b = buf(s, &z); if (!out.empty()) out += L"\r\n"; out += bezOdstepow(ws(b, z)); del(s); } rel(x); } } }
    for (void** q : { &li, &re, &ai, &op, &bm, &bu, &cb, &sb, &en, &oc }) rel(*q); return r;
}
struct Wynik { int kod; ws s; };
static std::vector<DWORD> powieksz(const DWORD* p, int sw, RECT r, int& w, int& h) { // male litery czytaja sie lepiej po powiekszeniu; margines pomaga przy tekscie dotykajacym brzegu
    int W = r.right - r.left, H = r.bottom - r.top, z = W * 2 <= 3600 && H * 2 <= 3600 ? 2 : 1; const int M = 16; w = W * z + 2 * M; h = H * z + 2 * M; std::vector<DWORD> a((size_t)W * H), v((size_t)w * h); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) a[y * W + x] = p[(size_t)(r.top + y) * sw + r.left + x] | 0xFF000000;
    DWORD tlo = a[0]; for (auto& x : v) x = tlo; Bitmap s(W, H, W * 4, PixelFormat32bppRGB, (BYTE*)a.data()), d(w, h, w * 4, PixelFormat32bppRGB, (BYTE*)v.data()); Graphics g(&d); g.SetInterpolationMode(InterpolationModeHighQualityBicubic); g.SetPixelOffsetMode(PixelOffsetModeHalf); ImageAttributes at; at.SetWrapMode(WrapModeTileFlipXY); g.DrawImage(&s, Rect(M, M, W * z, H * z), 0, 0, W, H, UnitPixel, &at); g.Flush(FlushIntentionSync); for (auto& x : v) x |= 0xFF000000; return v;
}
static void tekstZ(RECT r) { // r: w ukladzie zrzutu
    int w, h; auto v = std::make_shared<std::vector<DWORD>>(powieksz(g_ob.p, g_ob.w, r, w, h)); snapKoniec();
    std::thread([=] { CoInitializeEx(0, COINIT_MULTITHREADED); auto* o = new Wynik{ 0, L"" }; o->kod = czytaj(*v, w, h, o->s); CoUninitialize(); if (!PostMessageW(g_main, WM_TEKST, 0, (LPARAM)o)) delete o; }).detach();
}
static LRESULT CALLBACK snapProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto rog = [&](POINT p) { RECT r = { min(g_od.x, p.x), min(g_od.y, p.y), max(g_od.x, p.x), max(g_od.y, p.y) }; return r; }; auto biore = [&] { DWORD c = kolorPod(mysz()); ws t = GetKeyState(VK_SHIFT) < 0 ? rgb(c) : hex(c), t2 = GetKeyState(VK_SHIFT) < 0 ? hex(c) : rgb(c); snapKoniec(); if (schowek(t)) dym(I_PIPETA, ws(T(L"Skopiowano")) + L": " + t, t2, (int)c); };
    switch (m) {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: { PAINTSTRUCT p; HDC dc = BeginPaint(h, &p); if (g_ob.dc) { RECT u = p.rcPaint; HDC z = g_tryb == N_TEKST && g_ciem.dc ? g_ciem.dc : g_ob.dc; BitBlt(dc, u.left, u.top, u.right - u.left, u.bottom - u.top, z, u.left, u.top, SRCCOPY); if (g_zazn) { RECT r = g_zr; BitBlt(dc, r.left, r.top, r.right - r.left, r.bottom - r.top, g_ob.dc, r.left, r.top, SRCCOPY); HBRUSH b = CreateSolidBrush(RGB(g_t.acc.GetR(), g_t.acc.GetG(), g_t.acc.GetB())); for (int i = 1; i < 3; i++) { RECT q = r; InflateRect(&q, i, i); FrameRect(dc, &q, b); } DeleteObject(b); } } EndPaint(h, &p); return 0; }
    case WM_SETCURSOR: SetCursor(LoadCursorW(0, IDC_CROSS)); return TRUE;
    case WM_LBUTTONDOWN: if (g_tryb == N_TEKST) { g_od = { GET_X_LPARAM(l), GET_Y_LPARAM(l) }; g_zr = { g_od.x, g_od.y, g_od.x, g_od.y }; g_zazn = true; SetCapture(h); ShowWindow(g_dym.h, SW_HIDE); } return 0;
    case WM_MOUSEMOVE: if (g_tryb == N_PIPETA) lupa(); else if (g_zazn) { RECT n = rog({ GET_X_LPARAM(l), GET_Y_LPARAM(l) }), u; UnionRect(&u, &n, &g_zr); if (IsRectEmpty(&u)) u = n; g_zr = n; InflateRect(&u, 3, 3); InvalidateRect(h, &u, 0); } return 0;
    case WM_LBUTTONUP: if (g_tryb == N_PIPETA) biore(); else if (g_zazn) { RECT r = g_zr, all = { 0, 0, g_ob.w, g_ob.h }; IntersectRect(&r, &r, &all); g_zazn = false; ReleaseCapture(); if (r.right - r.left < 6 || r.bottom - r.top < 6) InvalidateRect(h, 0, 0); else tekstZ(r); } return 0;
    case WM_RBUTTONUP: snapKoniec(); return 0;
    case WM_KEYDOWN: if (w == VK_ESCAPE) snapKoniec(); else if (g_tryb == N_PIPETA) { POINT p = mysz(); if (w == VK_RETURN || w == VK_SPACE) { biore(); return 0; } if (w == VK_LEFT) p.x--; else if (w == VK_RIGHT) p.x++; else if (w == VK_UP) p.y--; else if (w == VK_DOWN) p.y++; else return 0; SetCursorPos(p.x, p.y); } return 0;
    case WM_ACTIVATE: if (LOWORD(w) == WA_INACTIVE && g_tryb >= 0) { g_cel = 0; snapKoniec(); } return 0;
    } return DefWindowProcW(h, m, w, l);
}

// ---------- zmiana glosnika ----------
#include "../../pasek/src/glosnik.h"
static int nastepny(const std::vector<MixOut>& v) { for (size_t i = 0; i < v.size(); i++) if (v[i].def) return (int)((i + 1) % v.size()); return v.empty() ? -1 : 0; }
static void glosnik() {
    IMMDeviceEnumerator* e = 0; if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), 0, CLSCTX_ALL, IID_PPV_ARGS(&e)))) { dym(I_VOL, T(L"Nie znaleziono głośnika")); return; }
    auto v = outList(e, outDef(e)); int n = nastepny(v);
    if (n < 0) dym(I_VOL, T(L"Nie znaleziono głośnika")); else if (v.size() == 1 && v[0].def) dym(I_VOL, T(L"To jedyny podłączony głośnik"), v[0].name);
    else { outSet(e, v[n].id); bool ok = false; for (int i = 0; i < 20 && !(ok = outDef(e) == v[n].id); i++) Sleep(15); if (ok) dym(I_VOL, T(L"Zmieniono głośnik"), v[n].name); else dym(I_VOL, T(L"Nie udało się zmienić głośnika"), v[n].name); }
    e->Release();
}

// ---------- rogi ekranu: zegar sprawdza tylko polozenie kursora i dziala dopiero, gdy ktos wybral jakis rog ----------
static int rogPod(POINT p, const std::vector<RECT>& m) { // 0 lewy gorny, 1 prawy gorny, 2 lewy dolny, 3 prawy dolny; -1 to nie rog. Rog przy sasiednim monitorze sie nie liczy, bo mysz tamtedy przechodzi
    auto jest = [&](LONG x, LONG y) { for (auto& r : m) { POINT q = { x, y }; if (PtInRect(&r, q)) return true; } return false; };
    for (auto& r : m) if (PtInRect(&r, p)) { bool l = p.x <= r.left + 1, pr = p.x >= r.right - 2, g = p.y <= r.top + 1, d = p.y >= r.bottom - 2; if (!(l || pr) || !(g || d)) return -1; LONG x = l ? r.left : r.right - 1, y = g ? r.top : r.bottom - 1; if (jest(l ? x - 1 : x + 1, y) || jest(x, g ? y - 1 : y + 1)) return -1; return (g ? 0 : 2) + (l ? 0 : 1); }
    return -1;
}
static BOOL CALLBACK dodajMonitor(HMONITOR, HDC, LPRECT r, LPARAM l) { ((std::vector<RECT>*)l)->push_back(*r); return TRUE; }
static bool pelnyEkran(POINT p) { // gra albo film na ekranie z kursorem
    HWND f = GetForegroundWindow(); HMONITOR m = MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST); if (!f || MonitorFromWindow(f, MONITOR_DEFAULTTONEAREST) != m) return false; DWORD id = 0; GetWindowThreadProcessId(f, &id); if (id == GetCurrentProcessId()) return false;
    ws c = klasa(f); for (auto x : { L"Progman", L"WorkerW", L"Shell_TrayWnd", L"Shell_SecondaryTrayWnd", L"Windows.UI.Core.CoreWindow", L"XamlExplorerHostIslandWindow", L"MultitaskingViewFrame", L"ForegroundStaging" }) if (c == x) return false;
    MONITORINFO i = { sizeof i }; RECT r, &a = i.rcMonitor; if (!GetWindowRect(f, &r) || !GetMonitorInfoW(m, &i) || r.left > a.left || r.top > a.top || r.right < a.right || r.bottom < a.bottom) return false; return (GetWindowLongPtrW(f, GWL_STYLE) & WS_CAPTION) != WS_CAPTION || !IsZoomed(f);
}
static void klawisze(std::initializer_list<WORD> k) { std::vector<INPUT> v; auto d = [&](WORD c, DWORD f) { INPUT i = {}; i.type = INPUT_KEYBOARD; i.ki.wVk = c; i.ki.dwFlags = f | (c == VK_LWIN ? KEYEVENTF_EXTENDEDKEY : 0); v.push_back(i); }; for (WORD c : k) d(c, 0); for (auto i = k.end(); i != k.begin();) d(*--i, KEYEVENTF_KEYUP); SendInput((UINT)v.size(), v.data(), sizeof(INPUT)); }
static int g_rogN = -1; static ULONGLONG g_rogOd; static bool g_rogBylo = true; // g_rogBylo: ten rog juz zadzialal, mysz musi najpierw wyjsc
static void rogiCo50ms() {
    POINT p; if (!GetCursorPos(&p)) { g_rogBylo = true; return; } // ekran blokady albo pytanie Windows o zgode
    std::vector<RECT> m; static std::vector<RECT> ost; static ULONGLONG kiedy; if (GetTickCount64() - kiedy > 2000) { EnumDisplayMonitors(0, 0, dodajMonitor, (LPARAM)&m); ost = m; kiedy = GetTickCount64(); }
    int n = rogPod(p, ost); if (n < 0) { g_rogN = -1; g_rogBylo = false; return; } if (n != g_rogN) { g_rogN = n; g_rogOd = GetTickCount64(); }
    if (g_rogBylo || g_u.rog[n] == R_NIC) return;
    for (int k : { VK_LBUTTON, VK_RBUTTON, VK_MBUTTON, VK_SHIFT, VK_CONTROL, VK_MENU, VK_LWIN, VK_RWIN }) if (GetAsyncKeyState(k) & 0x8000) { g_rogOd = GetTickCount64(); return; } // przeciaganie i skroty
    if (GetTickCount64() - g_rogOd < 350) return;
    g_rogBylo = true; if (g_tryb >= 0 || IsWindowVisible(g_str.h) || pelnyEkran(p)) return;
    switch (g_u.rog[n]) { case R_PULPIT: klawisze({ VK_LWIN, 'D' }); break; case R_MENU: klawisze({ VK_LWIN }); break; case R_OKNA: klawisze({ VK_LWIN, VK_TAB }); break; case R_BLOKADA: LockWorkStation(); break; }
}
static void rogiZegar() { bool on = false; for (int r : g_u.rog) on |= r != R_NIC; if (on) SetTimer(g_main, 5, 50, 0); else KillTimer(g_main, 5); }

// ---------- uzycie narzedzia ----------
static void panRysuj(); static void panZamknij();
static void uzyj(int i) {
    if (i < 0 || i >= NNARZ) return;
    if (i == N_TEKST || i == N_PIPETA) { snapStart(i); return; } if (g_tryb >= 0) snapKoniec();
    if (i == N_STREFY) { if (IsWindowVisible(g_str.h)) { strWybierz(-1); return; } HWND h = przednie(); if (!h) { dym(I_STREFY, T(L"Najpierw otwórz okno, które chcesz ułożyć")); return; } g_cel = h; g_strW = miejsce(MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST)); g_strN = -1; strPokaz(true); }
    if (i == N_WIERZCH) { HWND h = przednie(); if (!h) return; bool on = !(GetWindowLongPtrW(h, GWL_EXSTYLE) & WS_EX_TOPMOST); SetWindowPos(h, on ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); bool jest = GetWindowLongPtrW(h, GWL_EXSTYLE) & WS_EX_TOPMOST; if (jest != on) { nieMozna(); return; } if (on) g_wierzch.insert(h); else g_wierzch.erase(h); dym(I_WIERZCH, on ? T(L"Okno zostaje na wierzchu") : T(L"Okno działa jak zwykle"), tytul(h)); }
    if (i == N_MIKROFON) { int s = mikrofony(-1); if (s < 0) { dym(I_MIK, T(L"Nie znaleziono mikrofonu")); return; } g_wycisz = mikrofony(!s) == 1; if (g_wycisz) SetTimer(g_main, 4, 3000, 0); else KillTimer(g_main, 4); tacka(NIM_MODIFY); dym(g_wycisz ? I_MIKOFF : I_MIK, g_wycisz ? T(L"Mikrofony wyciszone") : T(L"Mikrofony włączone"), g_wycisz ? skrot(N_MIKROFON) : L""); }
    if (i == N_CZUWAJ) { g_czuwa = !g_czuwa; SetThreadExecutionState(ES_CONTINUOUS | (g_czuwa ? ES_SYSTEM_REQUIRED | ES_DISPLAY_REQUIRED : 0)); tacka(NIM_MODIFY); dym(I_KAWA, g_czuwa ? T(L"Komputer nie zaśnie") : T(L"Usypianie działa jak zwykle")); }
    if (i == N_GLOSNIK) glosnik();
    panRysuj();
}

// ---------- okno programu ----------
enum { A_NIC, A_X, A_ZAKL, A_KARTA, A_WL, A_SKROT, A_UKLAD, A_TRYB, A_JEZYK, A_MENU, A_PASEK, A_AUTO, A_KONIEC, A_OK, A_WWW, A_AD, A_MAIL, A_ROG, A_ROBI };
struct Zone { double x, y, w, h; int act, arg; }; static std::vector<Zone> g_z; static int g_hot = -1, g_foc = -1, g_down = -1, g_rogW, g_zakl, g_lapie = -1, g_px, g_py; static bool g_kl, g_pan1; static double g_pk = 1; static const double PW = 560;
struct UI { G& q; int n = 0; bool foc = false; explicit UI(G& x) : q(x) {}
    bool zone(double x, double y, double w, double h, int a, int arg = 0) { g_z.push_back({ x, y, w, h, a, arg }); bool hot = n == g_hot; foc = n == g_foc && g_kl; n++; return hot; }
    void focus(double x, double y, double w, double h, double r) { if (foc) q.ring(x - 2, y - 2, w + 4, h + 4, r + 2, g_t.ink, 2); }
    void btn(const ws& s, double x, double y, double w, int a, int arg, bool on, const char* ic = 0, double px = 14.5) { const double H = 42; bool hot = zone(x, y, w, H, a, arg); q.rr(x, y, w, H, 12, on ? g_t.acc : g_t.tile); if (!on) q.ring(x, y, w, H, 12, g_t.line); if (hot) q.rr(x, y, w, H, 12, on ? argb(36, 255, 255, 255) : g_t.hov); focus(x, y, w, H, 12); Color c = on ? g_t.onAcc : g_t.ink; double iw = ic ? 28 : 0, p = q.fit(s, w - 20 - iw, px, true), tw = min(w - 20 - iw, q.tw(s, p, true)), X = x + (w - tw - iw) / 2; if (ic) q.icon(ic, X, y + 11, 20, c, false, 2.4); q.text(s, X + iw, y, tw + 2, H, p, c, true); } };
static double rysuj(UI& u) {
    G& q = u.q; double x = 20, y = 16, w = 520; if (Bitmap* b = resBmp(3)) q.img(b, x, y, 44); ws nm = APPNAME; size_t p = nm.find(L" by Paker"); ws a = p == ws::npos ? nm : nm.substr(0, p); double aw = q.tw(a, 19, true); q.text(a, x + 56, y, aw + 4, 26, 19, g_t.ink, true); q.text(L"by Paker", x + 62 + aw, y + 2, 90, 26, 14.5, g_t.dim); { ws s = T(L"małe ułatwienia pod skrótami klawiszy (wersja testowa)"); q.text(s, x + 56, y + 25, w - 110, 20, q.fit(s, w - 112, 13, false), g_t.dim); }
    { bool hot = u.zone(x + w - 36, y + 3, 36, 36, A_X); q.rr(x + w - 36, y + 3, 36, 36, 18, hot ? g_t.hov : g_t.tile); u.focus(x + w - 36, y + 3, 36, 36, 18); q.icon("M6 6L18 18M18 6L6 18", x + w - 28, y + 11, 20, g_t.ink); } y += 58;
    u.btn(T(L"Narzędzia"), x, y, 166.6, A_ZAKL, 0, g_zakl == 0); u.btn(T(L"Rogi ekranu"), x + 176.6, y, 166.6, A_ZAKL, 2, g_zakl == 2); u.btn(T(L"Ustawienia"), x + 353.2, y, 166.6, A_ZAKL, 1, g_zakl == 1); y += 54; auto lab = [&](const wchar_t* s) { q.text(s, x + 2, y, w, 22, 14, g_t.dim, true); y += 26; };
    if (!g_zakl) {
        for (int i = 0; i < NNARZ; i++) { // karta: klikniecie uzywa narzedzia, skrot zmienia litere, przelacznik wlacza skrot
            const double H = 58; bool on = g_u.wl[i], czynne = (i == N_CZUWAJ && g_czuwa) || (i == N_MIKROFON && g_wycisz), hot = u.zone(x, y, w - 210, H, A_KARTA, i); bool f = u.foc; q.rr(x, y, w, H, 14, g_t.tile); if (hot) q.rr(x, y, w, H, 14, g_t.hov); q.ring(x, y, w, H, 14, czynne ? g_t.acc : g_t.line, czynne ? 2 : 1); if (f) { u.foc = true; u.focus(x, y, w, H, 14); }
            q.icon(i == N_MIKROFON && g_wycisz ? I_MIKOFF : ikona(i), x + 14, y + 16, 26, on ? g_t.acc : g_t.dim); double tw = w - 264; q.text(nazwa(i), x + 52, y + 5, tw, 20, q.fit(nazwa(i), tw - 2, 14.5, true), g_t.ink, true); double dp = 12; { StringFormat sf(StringFormat::GenericTypographic()); RectF r; for (; dp > 9.5; dp -= .5) { q.g.MeasureString(opis(i), -1, G::font(dp, false), RectF(0, 0, (REAL)tw, 500), &sf, &r); if (r.Height <= 31) break; } } q.box(opis(i), x + 52, y + 25, tw, 33, dp, g_t.dim);
            double cx = x + w - 204, cw = 144; bool lap = g_lapie == i, hk = u.zone(cx, y + 13, cw, 32, A_SKROT, i); q.rr(cx, y + 13, cw, 32, 9, lap ? g_t.acc : g_t.hov); if (hk) q.ring(cx, y + 13, cw, 32, 9, g_t.acc, 1.6); u.focus(cx, y + 13, cw, 32, 9); ws s = lap ? ws(T(L"Naciśnij literę")) : g_zajete[i] ? ws(T(L"skrót zajęty")) + L": " + (wchar_t)g_u.lit[i] : g_u.lit[i] ? skrot(i) : ws(T(L"bez skrótu")); q.text(s, cx + 4, y + 13, cw - 8, 32, q.fit(s, cw - 10, 13, true), lap ? g_t.onAcc : g_zajete[i] ? argb(255, 214, 60, 46) : on ? g_t.ink : g_t.dim, true, 1);
            double sx = x + w - 52; u.zone(sx - 4, y + 13, 48, 32, A_WL, i); q.rr(sx, y + 18, 40, 22, 11, on ? g_t.acc : g_t.dim); q.rr(on ? sx + 21 : sx + 3, y + 21, 16, 16, 8, on ? g_t.onAcc : g_t.solid); u.focus(sx, y + 18, 40, 22, 11); y += H + 5; }
        y += 5; lab(T(L"Układ stref")); for (int i = 0; i < NUKL; i++) { const double W = 80, H = 50; double X = x + i * 88; bool hot = u.zone(X, y, W, H, A_UKLAD, i), on = g_u.uklad == i; q.rr(X, y, W, H, 10, hot ? g_t.hov : g_t.tile); for (auto& s : uklad(i)) q.rr(X + 6 + s.x * (W - 12) + 1, y + 6 + s.y * (H - 12) + 1, s.w * (W - 12) - 2, s.h * (H - 12) - 2, 3, on ? g_t.acc : g_t.dim); q.ring(X, y, W, H, 10, on ? g_t.acc : g_t.line, on ? 2.4 : 1); u.focus(X, y, W, H, 10); } y += 62;
    } else if (g_zakl == 2) { // obrazek monitora z czterema rogami, a pod nim dzialanie wybranego
        auto tekst = [&](const wchar_t* s, double X, double Y, double W, double H, Color c, StringAlignment a) { double d = 14; StringFormat sf(StringFormat::GenericTypographic()); sf.SetAlignment(a); sf.SetLineAlignment(StringAlignmentCenter); RectF r; for (; d > 10; d -= .5) { q.g.MeasureString(s, -1, G::font(d, false), RectF(0, 0, (REAL)W, 500), &sf, &r); if (r.Height <= H) break; } SolidBrush b(c); q.g.DrawString(s, -1, G::font(d, false), RectF((REAL)X, (REAL)Y, (REAL)W, (REAL)H), &sf, &b); };
        const double H = 236; q.rr(x, y, w, H, 16, g_t.hov); q.ring(x, y, w, H, 16, g_t.line, 2); for (int i = 0; i < 4; i++) { bool on = g_rogW == i; double X = i & 1 ? x + w - 226 : x + 10, Y = i & 2 ? y + H - 52 : y + 10; u.btn(nazwaRogu(g_u.rog[i]), X, Y, 216, A_ROG, i, on, 0, 14); }
        tekst(T(L"Wybierz róg, a niżej to, co ma robić."), x + 30, y + 64, w - 60, H - 128, g_t.ink, StringAlignmentCenter); y += H + 14;
        lab(T(L"Wybrany róg")); for (int i = 0; i < NROG; i++) { bool on = g_u.rog[g_rogW] == i; u.btn(nazwaRogu(i), x + i % 2 * 265, y + i / 2 * 50, 255, A_ROBI, i, on, on ? I_CHECK : 0); } y += 156;
        tekst(T(L"Przesuń mysz w róg i chwilę poczekaj. W grach i filmach na pełnym ekranie rogi nie działają."), x + 2, y, w - 4, 44, g_t.dim, StringAlignmentNear); y += 56;
    } else {
        lab(T(L"Tryb")); const wchar_t* th[] = { T(L"System"), T(L"Jasny"), T(L"Ciemny") }; const char* ti[] = { I_HALF, I_SUN, I_MOON }; for (int i = 0; i < 3; i++) u.btn(th[i], x + i * 176.6, y, 166.6, A_TRYB, i, g_s.theme == i, ti[i]); y += 54; lab(T(L"Język"));
        for (int i = 0; i <= NLANG; i++) { double X = x + i % 3 * 176.6, Y = y + i / 3 * 50, W = 166.6; bool on = g_s.lang == i, hot = u.zone(X, Y, W, 42, A_JEZYK, i); q.rr(X, Y, W, 42, 12, on ? g_t.acc : g_t.tile); if (!on) q.ring(X, Y, W, 42, 12, g_t.line); if (hot) q.rr(X, Y, W, 42, 12, on ? argb(36, 255, 255, 255) : g_t.hov); u.focus(X, Y, W, 42, 12); Color c = on ? g_t.onAcc : g_t.ink; if (i) { if (Bitmap* b = resBmp(2)) q.g.DrawImage(b, RectF((REAL)X + 11, (REAL)Y + 10, 22, 22), (REAL)(i - 1) * 64, 0, 64, 64, UnitPixel); } else q.icon(I_GLOBE, X + 11, Y + 10, 22, c); ws s = i ? LNAME[i - 1] : T(L"Język systemu"); q.text(s, X + 42, Y, W - 48, 42, q.fit(s, W - 50, 14, true), c, true); } y += 260;
        bool m = moduly::wlaczony(moduly::MENU), pa = moduly::wlaczony(moduly::PASEK), au = autostartNarz(); u.btn(T(L"Menu Start by Paker"), x, y, 255, A_MENU, 0, m, m ? I_CHECK : 0); u.btn(T(L"Pasek Zadań by Paker"), x + 265, y, 255, A_PASEK, 0, pa, pa ? I_CHECK : 0); y += 52; u.btn(T(L"Uruchamiaj z Windows"), x, y, 255, A_AUTO, 0, au, au ? I_CHECK : 0); u.btn(T(L"Wyłącz narzędzia"), x + 265, y, 255, A_KONIEC, 0, false); y += 58;
    }
    u.btn(L"pakersoft.com", x, y, 170, A_WWW, 0, false, I_GLOBE); u.btn(T(L"OK"), x + w - 150, y, 150, A_OK, 0, true); y += 54; double H = 54; q.rr(0, y, PW, H, 0, g_t.hov); // dolny pasek jak w kazdym programie Paker
    if (!g_ad.ad.id.empty()) { ws t = g_ad.ad.title[g_lang], z = T(L"Zobacz na PakerSoft.com"); double bw = min(230., q.tw(z, 13, true) + 28); if (g_ad.pic) q.img(g_ad.pic, x, y + 9, 36); q.text(t, x + 46, y, w - bw - 110, H, q.fit(t, w - bw - 112, 14, true), g_t.ink, true); u.btn(z, x + w - bw - 50, y + 6, bw, A_AD, 0, true, 0, 13); } else q.text(L"PakerSoft.com", x, y, 300, H, 14, g_t.dim, true);
    { bool hot = u.zone(x + w - 36, y + 9, 36, 36, A_MAIL); q.rr(x + w - 36, y + 9, 36, 36, 18, hot ? g_t.hov : g_t.tile); u.focus(x + w - 36, y + 9, 36, 36, 18); q.icon(I_MAIL, x + w - 28, y + 17, 20, g_t.ink); } return y + H;
}
static void panObraz(Layer& L, double k, double H) { L.draw(k, [&](G& q) { GraphicsPath p; G::rpath(p, 0, 0, PW, H, 22); SolidBrush b(g_t.solid); q.g.FillPath(&b, &p); q.g.SetClip(&p); g_z.clear(); UI u(q); rysuj(u); q.g.ResetClip(); q.ring(0, 0, PW, H, 22, argb(90, 120, 130, 150), 1.2); }); }
static double wysokosc() { Bitmap t(4, 4, PixelFormat32bppPARGB); Graphics g(&t); Layer::prep(g, 1); G q(g); g_z.clear(); UI u(q); return rysuj(u); }
static void panRysuj() {
    if (!g_pan1) return;
    double H = wysokosc(); RECT r = miejsce(MonitorFromPoint({ g_px + 20, g_py + 20 }, MONITOR_DEFAULTTONEAREST)); double k = skala({ g_px + 20, g_py + 20 }); g_pk = min(k, min((r.right - r.left - 20) / PW, (r.bottom - r.top - 20) / H)); if (!g_pan.size((int)ceil(PW * g_pk), (int)ceil(H * g_pk))) return;
    g_py = max((int)r.top + 4, min(g_py, (int)r.bottom - g_pan.ht - 4)); panObraz(g_pan, g_pk, H); g_pan.show(g_px, g_py);
}
static void panOtworz() {
    if (!g_pan1) { RECT r = miejsce(MonitorFromPoint(mysz(), MONITOR_DEFAULTTONEAREST)); double k = skala(mysz()); g_px = (int)((r.left + r.right - PW * k) / 2); g_py = (int)((r.top + r.bottom - 680 * k) / 2); g_px = max((int)r.left + 10, g_px); g_pan1 = true; g_zakl = 0; g_foc = g_hot = g_lapie = -1; int s = mikrofony(-1); g_wycisz = s == 1; tacka(NIM_MODIFY); loadAd(g_u.ad++); zapisz(); }
    panRysuj(); SetWindowPos(g_pan.h, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW); SetForegroundWindow(g_pan.h); SetFocus(g_pan.h);
}
static void panZamknij() { if (g_lapie >= 0) { g_lapie = -1; skroty(true); } g_pan1 = false; ShowWindow(g_pan.h, SW_HIDE); }
static void adres(const ws& s) { run(s); }
static void zrob(const Zone& z) {
    if (g_lapie >= 0 && z.act != A_SKROT) { g_lapie = -1; skroty(true); }
    switch (z.act) {
    case A_X: case A_OK: panZamknij(); return; case A_ZAKL: g_zakl = z.arg; g_foc = -1; break;
    case A_KARTA: panZamknij(); SetTimer(g_main, 20 + z.arg, 220, 0); return; // chwila, zeby okno zniklo ze zrzutu
    case A_WL: g_u.wl[z.arg] = !g_u.wl[z.arg]; if (z.arg == N_CZUWAJ && !g_u.wl[z.arg] && g_czuwa) uzyj(N_CZUWAJ); zapisz(); skroty(true); break;
    case A_SKROT: g_lapie = g_lapie == z.arg ? -1 : z.arg; skroty(g_lapie < 0); break; case A_UKLAD: g_u.uklad = z.arg; zapisz(); break;
    case A_TRYB: g_s.theme = z.arg; wspolneDaj(); setTheme(); break; case A_JEZYK: g_s.lang = z.arg; g_lang = z.arg ? z.arg - 1 : sysLang(); wspolneDaj(); SetWindowTextW(g_pan.h, APPNAME); tacka(NIM_MODIFY); break;
    case A_ROG: g_rogW = z.arg; break; case A_ROBI: g_u.rog[g_rogW] = z.arg; zapisz(); rogiZegar(); break;
    case A_MENU: moduly::przelacz(moduly::MENU); break; case A_PASEK: moduly::przelacz(moduly::PASEK); break; case A_AUTO: moduly::autostart(moduly::NARZ, !autostartNarz()); break;
    case A_KONIEC: if (moduly::wybor() & ~moduly::NARZ) { moduly::zapisz(moduly::wybor() & ~moduly::NARZ); moduly::autostart(moduly::NARZ, false); } DestroyWindow(g_main); return;
    case A_WWW: adres(L"https://pakersoft.com/?app=start-menu"); break; case A_AD: adres(L"https://pakersoft.com/?app=" + u16(g_ad.ad.id)); break; case A_MAIL: adres(ws(L"https://pakersoft.com/feedback/index.html#app=start-menu&version=" VER L"&platform=Windows&lang=") + (g_lang == L_PL ? L"pl" : L"en")); break;
    } panRysuj();
}
static LRESULT CALLBACK panProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    double x = GET_X_LPARAM(l) / g_pk, y = GET_Y_LPARAM(l) / g_pk; static bool nosi; static POINT mv; auto pod = [&] { for (int i = (int)g_z.size() - 1; i >= 0; i--) { auto& z = g_z[i]; if (x >= z.x && x < z.x + z.w && y >= z.y && y < z.y + z.h) return i; } return -1; };
    switch (m) {
    case WM_MOUSEMOVE: { if (nosi) { POINT p = mysz(); g_px += p.x - mv.x; g_py += p.y - mv.y; mv = p; g_pan.show(g_px, g_py); return 0; } TRACKMOUSEEVENT t = { sizeof t, TME_LEAVE, h, 0 }; TrackMouseEvent(&t); int i = pod(); if (i != g_hot) { g_hot = i; g_kl = false; panRysuj(); } return 0; }
    case WM_MOUSELEAVE: if (g_hot >= 0) { g_hot = -1; panRysuj(); } return 0; case WM_SETCURSOR: SetCursor(LoadCursorW(0, g_hot >= 0 ? IDC_HAND : IDC_ARROW)); return TRUE;
    case WM_LBUTTONDOWN: g_down = pod(); if (g_down < 0) { nosi = true; mv = mysz(); SetCapture(h); } return 0;
    case WM_LBUTTONUP: { if (nosi) { nosi = false; ReleaseCapture(); panRysuj(); return 0; } int i = pod(); if (i >= 0 && i == g_down) { Zone z = g_z[i]; zrob(z); } g_down = -1; return 0; }
    case WM_CAPTURECHANGED: nosi = false; return 0; case WM_CLOSE: panZamknij(); return 0;
    case WM_ACTIVATE: if (LOWORD(w) == WA_INACTIVE && g_lapie >= 0) { g_lapie = -1; skroty(true); panRysuj(); } return 0;
    case WM_SYSKEYDOWN: case WM_KEYDOWN: {
        if (g_lapie >= 0) { // wybieranie litery: Backspace albo Delete usuwa skrot
            if (w == VK_ESCAPE) ; else if (w >= 'A' && w <= 'Z') { for (int i = 0; i < NNARZ; i++) if (i != g_lapie && g_u.lit[i] == (int)w) g_u.lit[i] = 0; g_u.lit[g_lapie] = (int)w; g_u.wl[g_lapie] = 1; } else if (w == VK_BACK || w == VK_DELETE) g_u.lit[g_lapie] = 0; else return 0;
            g_lapie = -1; zapisz(); skroty(true); panRysuj(); return 0; }
        if (m == WM_SYSKEYDOWN) break;
        int n = (int)g_z.size(); if (w == VK_ESCAPE) { panZamknij(); return 0; } if (!n) return 0;
        if (w == VK_TAB) { bool b = GetKeyState(VK_SHIFT) < 0; g_foc = g_foc < 0 ? (b ? n - 1 : 0) : (g_foc + (b ? n - 1 : 1)) % n; g_kl = true; panRysuj(); }
        else if (w >= VK_LEFT && w <= VK_DOWN) { if (g_foc < 0) g_foc = 0; else { Zone a = g_z[g_foc]; double ax = a.x + a.w / 2, ay = a.y + a.h / 2, best = 1e9; int bi = -1; for (int i = 0; i < n; i++) { double dx = g_z[i].x + g_z[i].w / 2 - ax, dy = g_z[i].y + g_z[i].h / 2 - ay, f = w == VK_LEFT ? -dx : w == VK_RIGHT ? dx : w == VK_UP ? -dy : dy, s = fabs(w == VK_LEFT || w == VK_RIGHT ? dy : dx); if (f > 4 && f + 2.2 * s < best) { best = f + 2.2 * s; bi = i; } } if (bi >= 0) g_foc = bi; } g_kl = true; panRysuj(); }
        else if (w == VK_RETURN || w == VK_SPACE) { if (g_foc >= 0 && g_foc < n) { Zone z = g_z[g_foc]; zrob(z); } else panZamknij(); } return 0; }
    } return DefWindowProcW(h, m, w, l);
}
static UINT g_tbCreated;
static LRESULT CALLBACK mainProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == g_tbCreated && m) { tacka(NIM_ADD); return 0; }
    if (m == moduly::komunikat() && m) { wspolneWez(); setTheme(); tacka(NIM_MODIFY); panRysuj(); return 0; }
    switch (m) {
    case WM_HOTKEY: if (w >= 10 && w < 10 + NNARZ) uzyj((int)w - 10); return 0; case WM_REMOTE: if (w == 2) DestroyWindow(h); else panOtworz(); return 0;
    case WM_TIMER: if (w == 2) { KillTimer(h, 2); ShowWindow(g_dym.h, SW_HIDE); } else if (w == 3) ruchCo30ms(); else if (w == 5) rogiCo50ms(); else if (w == 4) { if (mikrofony(-1) != 1) { KillTimer(h, 4); g_wycisz = false; tacka(NIM_MODIFY); panRysuj(); } } else if (w >= 20 && w < 20 + NNARZ) { KillTimer(h, w); uzyj((int)w - 20); } return 0;
    case WM_UKLADAJ: if (!postaw((HWND)l, g_ruchC)) nieMozna(); return 0;
    case WM_TEKST: { std::unique_ptr<Wynik> r((Wynik*)l); if (r->kod == 1) dym(I_TEKST, T(L"W Windows brakuje rozpoznawania tekstu"), T(L"Dodaj swój język w ustawieniach Windows: Czas i język."), -1, 5000); else if (r->kod || r->s.empty()) dym(I_TEKST, T(L"Nie znaleziono tekstu")); else if (schowek(r->s)) dym(I_TEKST, T(L"Skopiowano tekst"), r->s, -1, 3200); return 0; }
    case WM_AD: { auto* r = (AdRes*)l; delete g_ad.pic; g_ad = *r; delete r; g_adBusy = false; panRysuj(); return 0; }
    case WM_TACKA: if (LOWORD(l) == WM_LBUTTONUP) panOtworz(); else if (LOWORD(l) == WM_RBUTTONUP) { HMENU q = CreatePopupMenu(); AppendMenuW(q, 0, 1, T(L"Otwórz")); AppendMenuW(q, MF_SEPARATOR, 0, 0); for (int i = 0; i < NNARZ; i++) AppendMenuW(q, (i == N_CZUWAJ && g_czuwa) || (i == N_MIKROFON && g_wycisz) ? MF_CHECKED : 0, 10 + i, (nazwa(i) + (g_u.wl[i] && g_u.lit[i] && !g_zajete[i] ? L"\t" + skrot(i) : ws())).c_str()); AppendMenuW(q, MF_SEPARATOR, 0, 0); AppendMenuW(q, 0, 2, T(L"Zakończ")); POINT p = mysz(); SetForegroundWindow(h); int r = TrackPopupMenuEx(q, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON, p.x, p.y, h, 0); DestroyMenu(q); PostMessageW(h, WM_NULL, 0, 0); if (r == 1) panOtworz(); else if (r == 2) DestroyWindow(h); else if (r >= 10) SetTimer(h, 20 + r - 10, 220, 0); } return 0;
    case WM_SETTINGCHANGE: if (l && !lstrcmpW((LPCWSTR)l, L"ImmersiveColorSet")) { setTheme(); panRysuj(); } return 0; case WM_DISPLAYCHANGE: snapKoniec(); panRysuj(); return 0;
    case WM_DESTROY: for (HWND x : g_wierzch) if (IsWindow(x)) SetWindowPos(x, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); skroty(false); tacka(NIM_DELETE); SetThreadExecutionState(ES_CONTINUOUS); PostQuitMessage(0); return 0; // wyciszony mikrofon zostaje wyciszony: wlaczenie go bez pytania byloby gorsze
    } return DefWindowProcW(h, m, w, l);
}
#include "test.h"
int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, LPWSTR, int) {
    g_inst = hi; int ac; LPWSTR* av = CommandLineToArgvW(GetCommandLineW(), &ac); bool bg = false, set = false, ex = false; int force = 0; ws test, obr, ocr, wyj;
    for (int i = 1; i < ac; i++) { ws a = lower(av[i]); if (a == L"/background") bg = true; if (a == L"/settings") set = true; if (a == L"/exit") ex = true; if (a.compare(0, 6, L"/lang=") == 0) for (int j = 0; j < NLANG; j++) if (u8(a.substr(6)) == LCODE[j]) force = j + 1; if (a == L"/selftest" && i + 1 < ac) test = av[i + 1]; if (a == L"/render" && i + 1 < ac) obr = av[i + 1]; if (a == L"/ocr" && i + 2 < ac) { ocr = av[i + 1]; wyj = av[i + 2]; } }
    GdiplusStartupInput gi; ULONG_PTR gt; GdiplusStartup(&gt, &gi, 0); CoInitializeEx(0, COINIT_APARTMENTTHREADED); g_lang = force ? force - 1 : sysLang();
    if (!test.empty()) return selftest(test);
    if (!obr.empty()) return render(obr);
    if (!ocr.empty()) return ocrPlik(ocr, wyj);
    if (ex) { HWND o = moduly::okno(moduly::NARZ); if (o) { PostMessageW(o, WM_REMOTE, 2, 0); for (int i = 0; i < 50 && IsWindow(o); i++) Sleep(100); } return 0; }
    if (!moduly::start(moduly::NARZ, bg, set)) return 0;
    HANDLE mx = CreateMutexW(0, TRUE, L"Local\\PakerTools"); if (GetLastError() == ERROR_ALREADY_EXISTS) { for (int i = 0; i < 30; i++) { if (HWND o = moduly::okno(moduly::NARZ)) { if (!bg) { AllowSetForegroundWindow(ASFW_ANY); PostMessageW(o, WM_REMOTE, 1, 0); } return 0; } DWORD r = WaitForSingleObject(mx, 100); if (r == WAIT_OBJECT_0 || r == WAIT_ABANDONED) break; if (i == 29) return 0; } }
    wczytaj(); wspolneWez(); if (force) { g_s.lang = force; g_lang = force - 1; wspolneDaj(); } setTheme(); bool nowy = !g_u.autoSet; if (nowy) { moduly::autostart(moduly::NARZ, true); g_u.autoSet = 1; zapisz(); } else if (autostartNarz()) moduly::autostart(moduly::NARZ, true);
    WNDCLASSEXW c = { sizeof c }; c.hInstance = hi; c.hCursor = LoadCursor(0, IDC_ARROW); c.hIcon = LoadIconW(hi, MAKEINTRESOURCEW(1)); auto reg = [&](WNDPROC p, const wchar_t* n) { c.lpfnWndProc = p; c.lpszClassName = n; RegisterClassExW(&c); }; reg(mainProc, L"PakerToolsMain"); reg(panProc, L"PakerToolsPanel"); reg(DefWindowProcW, L"PakerToolsTip"); reg(strProc, L"PakerToolsZones"); reg(snapProc, L"PakerToolsSnap");
    g_tbCreated = RegisterWindowMessageW(L"TaskbarCreated"); const DWORD EX = WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_LAYERED, CICHE = EX | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT; auto okno = [&](DWORD e, const wchar_t* n) { return CreateWindowExW(e, n, APPNAME, WS_POPUP, 0, 0, 10, 10, 0, 0, hi, 0); };
    g_main = okno(WS_EX_TOOLWINDOW, L"PakerToolsMain"); g_pan.h = okno(WS_EX_APPWINDOW | WS_EX_LAYERED, L"PakerToolsPanel"); g_dym.h = okno(CICHE, L"PakerToolsTip"); g_lupa.h = okno(CICHE, L"PakerToolsTip"); g_str.h = okno(CICHE, L"PakerToolsZones"); g_snap = okno(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, L"PakerToolsSnap");
    skroty(true); if (nowy) { wolneSkroty(); zapisz(); } else if (g_bezGlosnika) { wolneSkroty(N_GLOSNIK); zapisz(); } rogiZegar(); g_wycisz = mikrofony(-1) == 1; if (g_wycisz) SetTimer(g_main, 4, 3000, 0); tacka(NIM_ADD); SetWinEventHook(EVENT_SYSTEM_MOVESIZESTART, EVENT_SYSTEM_MOVESIZEEND, 0, ruch, 0, 0, WINEVENT_OUTOFCONTEXT); if (!bg) PostMessageW(g_main, WM_REMOTE, 1, 0);
    if (!(moduly::wybor() & ~moduly::NARZ)) { static ws nm = APPNAME; ws v = VER; paker_wersja::check(nm.c_str(), "start-menu", u8(v).c_str(), [] { return LCODE[g_lang]; }, true); } // gdy dziala menu albo pasek, o nowej wersji pyta tamten program
    MSG q; while (GetMessageW(&q, 0, 0, 0) > 0) { TranslateMessage(&q); DispatchMessageW(&q); }
    TerminateProcess(GetCurrentProcess(), 0); return 0;
}
