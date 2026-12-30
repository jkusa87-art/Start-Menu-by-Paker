// Pasek Zadan by Paker - pasek na wszystkich monitorach
// Zmienne paska (g_bar, g_mon, g_k, g_it...) opisuja ten pasek, z ktorym wlasnie pracujemy. Na() podmienia je na inny pasek i oddaje poprzedni na koncu bloku,
// wiec rysowanie, klikanie i okienka maja jeden kod dla kazdego ekranu. Pasek 0 to ekran glowny; pozostale czekaja w g_st.
#pragma once
static HWND g_fullW, g_host2; static int g_wtry; static bool g_fgFull, g_split; static size_t g_monN = 1; // g_split (/ekrany2): test bez drugiego monitora, ekran podzielony na gorna i dolna polowe
struct BarSt { Layer bar; RECT mon{}, work{}; double k = 1; bool full = false, on = false; HWND fullW = 0, host = 0; int hot = -1, tryN = 0, dragI = -1; double dragX = -1; size_t shown = 0; std::vector<It> it; std::vector<std::pair<double, double>> grp; };
static std::vector<std::unique_ptr<BarSt>> g_st; static int g_cur, g_panBar;
static void barSwap(BarSt& b) { std::swap(b.bar, g_bar); std::swap(b.mon, g_mon); std::swap(b.work, g_work); std::swap(b.k, g_k); std::swap(b.full, g_full); std::swap(b.fullW, g_fullW); std::swap(b.host, g_host2); std::swap(b.hot, g_hot); std::swap(b.tryN, g_wtry); std::swap(b.dragI, g_dragI); std::swap(b.dragX, g_dragX); std::swap(b.shown, g_shown); b.it.swap(g_it); b.grp.swap(g_grp); }
static void barUse(int i) { if (i < 0 || i > (int)g_st.size()) i = 0; if (i == g_cur) return; if (g_cur) barSwap(*g_st[g_cur - 1]); g_cur = i; if (i) barSwap(*g_st[i - 1]); }
struct Na { int was; explicit Na(int i) : was(g_cur) { barUse(i); } ~Na() { barUse(was); } Na(const Na&) = delete; Na& operator=(const Na&) = delete; };
static int barOf(HWND h) { if (h == g_bar.h) return g_cur; for (size_t j = 0; j < g_st.size(); j++) if (g_st[j]->bar.h == h) return (int)j + 1 == g_cur ? 0 : (int)j + 1; return 0; } // miejsce biezacego paska zajmuje na czas pracy pasek glowny
template <class F> static void barsEach(F f) { { Na n(0); f(); } for (size_t j = 0; j < g_st.size(); j++) if (g_st[j]->on) { Na n((int)j + 1); f(); } }
static bool onMon(HWND w) { // czy okno jest na ekranie biezacego paska
    if (!g_split) return MonitorFromWindow(w, MONITOR_DEFAULTTONEAREST) == MonitorFromWindow(g_bar.h, MONITOR_DEFAULTTOPRIMARY);
    RECT r; if (!GetWindowRect(w, &r)) return false; int y = (r.top + r.bottom) / 2; return g_cur ? y < g_mon.bottom : y >= g_mon.top;
}
static int barNear(HWND w) { int r = 0; if (w) barsEach([&] { if (g_cur && onMon(w)) r = g_cur; }); return r; }
static BOOL CALLBACK addMon(HMONITOR m, HDC, LPRECT, LPARAM l) { auto& v = *(std::vector<RECT>*)l; MONITORINFO i = { sizeof i }; if (GetMonitorInfoW(m, &i)) { if (i.dwFlags & MONITORINFOF_PRIMARY) v.insert(v.begin(), i.rcMonitor); else v.push_back(i.rcMonitor); } return TRUE; }
static std::vector<RECT> monitors() { // glowny pierwszy, dalej od lewej
    std::vector<RECT> v; EnumDisplayMonitors(0, 0, addMon, (LPARAM)&v); if (v.empty()) v.push_back({ 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN) });
    std::sort(v.begin() + 1, v.end(), [](const RECT& a, const RECT& b) { return a.left != b.left ? a.left < b.left : a.top < b.top; }); if (g_split) { RECT a = v[0], b = a; a.top = b.bottom = (a.top + a.bottom) / 2; v = { a, b }; } return v;
}
