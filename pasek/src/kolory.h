// Pasek Zadan by Paker - okna Windows w kolorze motywu (Windows 11)
// Wszystko z zewnatrz: ramke, belke i napisy innych okien ustawia DwmSetWindowAttribute, a kolor wyroznienia ta sama funkcja, ktorej uzywaja Ustawienia Windows.
// Windows nie cofa tych kolorow po koncu programu, wiec kolory uzytkownika sa zapisane w rejestrze, a po awarii oddaje je straznik.
#pragma once
static bool win11() { static int r = -1; if (r < 0) { typedef LONG(WINAPI* F)(OSVERSIONINFOW*); OSVERSIONINFOW o = { sizeof o }; auto f = (F)(void*)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion"); r = f && !f(&o) && o.dwBuildNumber >= 22000; } return r != 0; }
enum { DW_BORDER = 34, DW_CAPTION, DW_TEXT, DW_BACKDROP = 38 }; static const COLORREF KDEF = 0xFFFFFFFF;
struct Kolory { bool on = false; COLORREF frame = 0, cap = 0, ink = 0, dim = 0, acc = 0; bool operator==(const Kolory& o) const { return on == o.on && frame == o.frame && cap == o.cap && ink == o.ink && dim == o.dim && acc == o.acc; } };
static Kolory kolMotyw(bool dark) { // odcien wedlug trybu aplikacji Windows, nie paska: znaki na belkach i kartach rysuja same programy, czarne albo biale
    const Skin& s = SKIN[g_s.skin]; bool own = g_s.skin && g_s.own; Kolory k; k.on = true; k.acc = own ? s.al : ACC[g_s.color]; k.frame = own && dark ? s.ad : k.acc; k.cap = dark ? s.d1 : s.l1; k.ink = dark ? RGB(243, 246, 251) : RGB(16, 24, 40); k.dim = dark ? RGB(179, 191, 211) : RGB(75, 88, 112); return k;
}
static Kolory kolChce() { return g_s.okna && win11() && !highContrast() ? kolMotyw(!regDw(PERS, L"AppsUseLightTheme", 1)) : Kolory(); }
// ---------- okna ----------
static bool kolOkno(HWND h) { // okna z ramka; bez naszych, pulpitu i pelnego ekranu bez ramki
    if (!IsWindowVisible(h)) return false; LONG_PTR st = GetWindowLongPtrW(h, GWL_STYLE); if ((st & WS_CHILD) || ((st & WS_CAPTION) != WS_CAPTION && !(st & WS_THICKFRAME))) return false;
    DWORD p = 0; GetWindowThreadProcessId(h, &p); return p != GetCurrentProcessId();
}
static bool kolBelka(HWND h) { // Eksplorator z kartami, Menedzer zadan, Ustawienia i przegladarki rysuja gore same i wyzsza niz belka Windows: jej kolor zostawilby tam pas w dwoch kolorach
    int b = 0; if (SUCCEEDED(DwmGetWindowAttribute(h, DW_BACKDROP, &b, sizeof b)) && b > 1) return false;
    wchar_t c[40] = L""; GetClassNameW(h, c, 40); if (!lstrcmpW(c, L"ApplicationFrameWindow") || !lstrcmpW(c, L"CabinetWClass")) return false;
    if (IsIconic(h)) return false; RECT r; POINT p = { 0, 0 }; if (!GetWindowRect(h, &r) || !ClientToScreen(h, &p)) return false; UINT d = GetDpiForWindow(h); return p.y - r.top >= (int)(20 * (d ? d : 96) / 96);
}
static void kolDaj(HWND h, int a, COLORREF c) { DwmSetWindowAttribute(h, a, &c, sizeof c); }
static BOOL CALLBACK kolZeruj(HWND h, LPARAM) { if (kolOkno(h)) for (int a : { DW_BORDER, DW_CAPTION, DW_TEXT }) kolDaj(h, a, KDEF); return TRUE; } // dziala takze z procesu straznika
static Kolory g_kol; static HWND g_kolFg; static std::map<HWND, int> g_kolW; // co ma okno: 1 ramka, 2 takze belka, +4 aktywne
static void kolJedno(HWND h, bool force = false) {
    if (!g_kol.on || !kolOkno(h)) return;
    auto i = g_kolW.find(h); int was = i == g_kolW.end() ? 0 : i->second; if (was && IsIconic(h) && !force) return;
    bool act = h == g_kolFg; int v = (kolBelka(h) ? 2 : 1) + (act ? 4 : 0); if (!force && was == v) return;
    if ((was & 3) == 2 && (v & 3) == 1) { kolDaj(h, DW_CAPTION, KDEF); kolDaj(h, DW_TEXT, KDEF); } // program dopiero po otwarciu okna przejal gore
    g_kolW[h] = v; kolDaj(h, DW_BORDER, act ? g_kol.frame : KDEF); if ((v & 3) == 2) { kolDaj(h, DW_CAPTION, g_kol.cap); kolDaj(h, DW_TEXT, act ? g_kol.ink : g_kol.dim); }
}
static BOOL CALLBACK kolKazde(HWND h, LPARAM force) { kolJedno(h, force != 0); return TRUE; }
static void kolZdarzenie(DWORD e, HWND h) { // nowe okno dostaje kolor od razu, a przy zmianie aktywnego przechodzi ramka
    if (!g_kol.on) return;
    if (e == EVENT_OBJECT_DESTROY || e == EVENT_OBJECT_HIDE) { g_kolW.erase(h); return; }
    if (e == EVENT_SYSTEM_FOREGROUND) { HWND was = g_kolFg; g_kolFg = h; if (was && was != h) kolJedno(was); } kolJedno(h);
}
// ---------- kolor wyroznienia ----------
struct UserCol { DWORD start, acc, r[2]; }; // uxtheme 120 i 122: odczyt i zapis koloru wyroznienia; odcienie dla jasnego i ciemnego trybu Windows liczy sam
static const wchar_t* DESK = L"Control Panel\\Desktop";
static bool kolUx(UserCol& c, bool set) {
    HMODULE m = LoadLibraryW(L"uxtheme.dll"); if (!m) return false;
    typedef HRESULT(WINAPI* FG)(UserCol*, BOOL); typedef HRESULT(WINAPI* FS)(const UserCol*, BOOL); auto g = (FG)(void*)GetProcAddress(m, MAKEINTRESOURCEA(120)); auto s = (FS)(void*)GetProcAddress(m, MAKEINTRESOURCEA(122)); return g && s && SUCCEEDED(set ? s(&c, TRUE) : g(&c, FALSE));
}
static std::mutex g_kolM; static std::atomic<int> g_kolNr{ 0 };
static DWORD kolCiemniej(COLORREF c) { return 0xFF000000 | RGB(GetRValue(c) * 82 / 100, GetGValue(c) * 82 / 100, GetBValue(c) * 82 / 100); }
static void kolAkcent(COLORREF c) {
    std::lock_guard<std::mutex> l(g_kolM); UserCol u = {}; if (!kolUx(u, false)) return;
    if (!regDw(MYKEY, L"Kolory", 0)) { regSet(MYKEY, L"KolorStart", u.start); regSet(MYKEY, L"KolorAkcent", u.acc); regSet(MYKEY, L"KolorSam", regDw(DESK, L"AutoColorization", 0)); regSet(MYKEY, L"KolorNasz", u.acc); regSet(MYKEY, L"Kolory", 1); } // najpierw zapis, potem zmiana: awaria w dowolnej chwili niczego nie gubi
    DWORD a = 0xFF000000 | c; if (u.acc == a) return;
    if (regDw(DESK, L"AutoColorization", 0)) regSet(DESK, L"AutoColorization", 0); // inaczej nastepna tapeta zmienilaby kolor
    u.acc = a; u.start = kolCiemniej(c); regSet(MYKEY, L"KolorNasz", a); kolUx(u, true); PostMessageW(g_main, WM_KOLOR, 0, 0);
}
static void kolOddaj() { // kolor uzytkownika; gdy w tym czasie sam wybral inny w Ustawieniach Windows, zostaje jego nowy wybor
    std::lock_guard<std::mutex> l(g_kolM); if (!regDw(MYKEY, L"Kolory", 0)) return;
    UserCol u = {}; bool ok = kolUx(u, false); if (ok && u.acc == regDw(MYKEY, L"KolorNasz", 0)) { DWORD a = regDw(MYKEY, L"KolorAkcent", u.acc); if (a != u.acc) { u.acc = a; u.start = regDw(MYKEY, L"KolorStart", u.start); ok = kolUx(u, true); } if (regDw(MYKEY, L"KolorSam", 0)) regSet(DESK, L"AutoColorization", 1); }
    if (ok) regSet(MYKEY, L"Kolory", 0);
}
static void kolSync(bool force = false) { // po kazdej zmianie motywu, koloru, trybu Windows i wylacznika
    Kolory k = kolChce(); if (!force && k == g_kol) return;
    bool was = g_kol.on, acc = !was || k.acc != g_kol.acc; g_kol = k; int nr = ++g_kolNr;
    if (k.on) { regSet(MYKEY, L"KolorOkna", 1); g_kolFg = GetForegroundWindow(); EnumWindows(kolKazde, 1); if (acc) std::thread([=] { if (nr == g_kolNr) kolAkcent(k.acc); }).detach(); } // osobny watek: Windows zawiadamia o zmianie koloru wszystkie programy
    else { if (was || regDw(MYKEY, L"KolorOkna", 0)) EnumWindows(kolZeruj, 0); regSet(MYKEY, L"KolorOkna", 0); g_kolW.clear(); std::thread([=] { if (nr == g_kolNr) kolOddaj(); }).detach(); }
}
static DWORD WINAPI kolWatek(void*) { kolOddaj(); return 0; }
static void kolKoniec() { // zamkniecie programu, a po awarii straznik
    g_kol = Kolory(); g_kolNr++; if (regDw(MYKEY, L"KolorOkna", 0)) { EnumWindows(kolZeruj, 0); regSet(MYKEY, L"KolorOkna", 0); }
    if (regDw(MYKEY, L"Kolory", 0)) if (HANDLE t = CreateThread(0, 0, kolWatek, 0, 0, 0)) { WaitForSingleObject(t, 4000); CloseHandle(t); } // gdy inny program sie zawiesil i nie odbiera zawiadomienia o kolorze, reszte dokonczy straznik
}
