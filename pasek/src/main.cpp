// Pasek Zadan by Paker - ladniejszy pasek zadan dla Windows (pakersoft.com)
// Osobny proces: nie wstrzykuje kodu do explorer.exe i nie zmienia plikow systemu. Po zamknieciu wraca pasek Windows.
#include "sys.h"
#define APPNAME T(L"Pasek Zadań by Paker")

static Layer g_bar, g_pan, g_tip, g_her; static double g_k = 1; static RECT g_mon, g_work; static UINT g_tbCreated; static bool g_full; static HMODULE g_ux;
static double BH() { return g_s.style == ST_ISL ? 60 : 50; }
static bool has(int w) { return (g_s.show & w) != 0; }
static const wchar_t* g_loc = LOCALE_NAME_USER_DEFAULT; static SYSTEMTIME* g_now; // inne niz domyslne tylko na obrazach do instrukcji
static ws timeText() { wchar_t b[64] = L""; GetTimeFormatEx(g_loc, TIME_NOSECONDS, g_now, 0, b, 64); return b; }
static ws dateText(const wchar_t* f, SYSTEMTIME* t = 0) { wchar_t b[96] = L""; GetDateFormatEx(u16(LCODE[g_lang]).c_str(), 0, t ? t : g_now, f, b, 96, 0); return b; }
static ws shortDate() { wchar_t b[64] = L""; GetDateFormatEx(g_loc, DATE_SHORTDATE, g_now, 0, b, 64, 0); return b; }
static ws cap(ws s) { if (!s.empty()) CharUpperBuffW(&s[0], 1); return s; }
static ws dayText() { return g_lang == 13 ? dateText(L"M月d日 dddd") : cap(dateText(L"dddd, d MMMM")); }
static void sendKeys(std::initializer_list<WORD> k) { std::vector<INPUT> v; auto add = [&](WORD c, DWORD f) { INPUT i = {}; i.type = INPUT_KEYBOARD; i.ki.wVk = c; i.ki.dwFlags = f | (c == VK_LWIN ? KEYEVENTF_EXTENDEDKEY : 0); v.push_back(i); }; for (WORD c : k) add(c, 0); for (auto i = k.end(); i != k.begin();) add(*--i, KEYEVENTF_KEYUP); SendInput((UINT)v.size(), v.data(), sizeof(INPUT)); }
static void menuTheme() { // menu systemowe w kolorze programu
    if (!g_ux) g_ux = LoadLibraryW(L"uxtheme.dll");
    static bool ok = [] { typedef LONG(WINAPI* F)(OSVERSIONINFOW*); OSVERSIONINFOW o = { sizeof o }; auto f = (F)(void*)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion"); return f && !f(&o) && o.dwBuildNumber >= 18362; }();
    if (!ok || !g_ux) return;
    typedef int(WINAPI* S)(int); typedef void(WINAPI* L)(); auto s = (S)(void*)GetProcAddress(g_ux, MAKEINTRESOURCEA(135)); auto l = (L)(void*)GetProcAddress(g_ux, MAKEINTRESOURCEA(136)); if (s) s(g_t.dark ? 2 : 3);
    if (l) l();
}

// ==================== pasek ====================
enum { B_NONE, B_START, B_TASK, B_MORE, B_CAP, B_PLAY, B_NEXT, B_TRAY, B_TRAYMORE, B_WEA, B_HW, B_QUICK, B_CLOCK, B_HERO, B_DESK, B_TIMER };
struct It { int t, i; double x, w; };
static std::vector<It> g_it; static std::vector<std::pair<double, double>> g_grp; static int g_hot = -1, g_down = -1; static ULONGLONG g_volUntil; static size_t g_shown; static HWND g_lastFg;
enum { P_NONE, P_DAY, P_QUICK, P_HW, P_TRAY, P_SET, P_CLIP, P_MIX }; static int g_panel;
static std::vector<int> trayVisible() { std::vector<int> v; for (size_t i = 0; i < g_tray.size(); i++) if (!g_tray[i].hidden && !g_tray[i].ours && g_tray[i].bmp && g_tray[i].cb) v.push_back((int)i); return v; }
static const double TRAY = 17, TCELL = 36, TPAD = 8; // ikony przy zegarze: ten sam rozmiar na pasku i w okienku, jak w Windows
static size_t trayDirect(size_t n) { return !has(W_TRAY) ? 0 : n <= 4 ? n : 3; } // tyle ikon widac od razu na pasku
static std::vector<int> trayRest() { auto v = trayVisible(); size_t d = trayDirect(v.size()); if (d < v.size()) v.resize(v.size() - d); return v; } // reszta: tylko te, ktorych nie ma na pasku
static int trayCols(size_t n) { return (int)max<size_t>(1, min<size_t>(n > 12 ? 5 : n > 4 && n <= 6 ? 3 : 4, n)); }
static Media media() { std::lock_guard<std::mutex> l(g_mm); return g_media; }
// ---------- minutnik ----------
static bool g_ring; static ULONGLONG g_ringUntil; // g_ring: czas minal i czeka na klikniecie
static long long epoch() { FILETIME f; GetSystemTimeAsFileTime(&f); return (long long)((((ULONGLONG)f.dwHighDateTime << 32 | f.dwLowDateTime) / 10000000ULL) - 11644473600ULL); }
static bool tmOn() { return g_ring || g_s.tmEnd || g_s.tmLeft; }
static int tmSecs() { return g_ring ? 0 : g_s.tmEnd ? (int)max(0LL, min(180LL * 60, g_s.tmEnd - epoch())) : g_s.tmLeft ? g_s.tmLeft : g_s.tmLen * 60; }
static ws tmText() { int s = tmSecs(); wchar_t b[16]; swprintf(b, 16, L"%d:%02d", s / 60, s % 60); return b; }
static void tmStart() { g_s.tmEnd = epoch() + tmSecs(); g_s.tmLeft = 0; saveCfg(); }
static void tmPause() { g_s.tmLeft = max(1, tmSecs()); g_s.tmEnd = 0; saveCfg(); }
static void tmStop() { if (g_ring) PlaySoundW(0, 0, 0); g_ring = false; g_ringUntil = 0; g_s.tmEnd = 0; g_s.tmLeft = 0; saveCfg(); }
static int tmStep(int m, int d) { return max(1, min(180, d > 0 ? (m < 5 ? m + 1 : m < 60 ? m / 5 * 5 + 5 : m / 15 * 15 + 15) : (m <= 5 ? m - 1 : m <= 60 ? (m - 1) / 5 * 5 : (m - 1) / 15 * 15))); }
static double g_dragX = -1; static int g_dragI = -1;
#include "ekrany.h"
static void barLayout(G& q, double W) {
    g_it.clear(); g_grp.clear(); bool isl = g_s.style == ST_ISL; double m = isl ? 10 : 6, pad = isl ? 4 : 2, cell = isl ? 42 : 44, gap = 2; auto tr = trayVisible(); if (g_cur) tr.clear(); size_t direct = trayDirect(tr.size());
    std::vector<It> r; auto add = [&](int t, int i, double w) { r.push_back({ t, i, 0, w }); }; double ram = W;
    if (tmOn()) add(B_TIMER, 0, 9 + 20 + 6 + q.tw(L"00:00", 14, true) + (tmSecs() >= 6000 ? 8 : 0) + 9);
    if (has(W_TRAY) && tr.size() > direct) add(B_TRAYMORE, 0, 28);
    for (size_t i = 0; i < direct; i++) add(B_TRAY, tr[tr.size() - direct + i], 30);
    if (has(W_WEA) && g_wea.st == 1) add(B_WEA, 0, 20 + 20 + 6 + q.tw(deg(g_wea.now), 14, true));
    if (has(W_HW)) add(B_HW, 0, ram > 1100 ? 20 + 24 + 7 + q.tw(L"100%", 14, true) : 44);
    SYSTEM_POWER_STATUS p = {}; GetSystemPowerStatus(&p); bool bat = !(p.BatteryFlag & 128) && p.BatteryLifePercent <= 100; add(B_QUICK, bat, 20 + 20 + 8 + 20 + (bat ? 8 + 26 : 0));
    double cw = max(q.tw(timeText(), 14, true), has(W_DATE) ? q.tw(shortDate(), 12) : 0) + 22; add(B_CLOCK, 0, cw); add(B_DESK, 0, 14);
    double rw = 0; for (auto& x : r) rw += x.w + gap;
    double x = W - m - pad - rw + gap; double rx = x - pad; for (auto& z : r) { z.x = x; x += z.w + gap; } r.back().w = W - r.back().x; // pokaz pulpit siega do krawedzi ekranu, zeby latwo bylo trafic w rog
    double lx = m + pad; std::vector<It> l; l.push_back({ B_START, 0, lx, cell }); lx += cell + gap; size_t n = g_tasks.size(), room = (size_t)max(1., (rx - 10 - pad - lx) / (cell + gap)); g_shown = min(n, room); if (g_shown < n) g_shown = max<size_t>(1, room - 1) ;
    for (size_t i = 0; i < g_shown; i++) { l.push_back({ B_TASK, (int)i, lx, cell }); lx += cell + gap; }
    if (g_shown < n) { l.push_back({ B_MORE, 0, lx, cell }); lx += cell + gap; }
    double le = lx - gap + pad; g_grp.push_back({ m, le - m });
    double hw = g_s.hero && !g_cur ? 48 : 0; bool stands = false; // miejsce dla postaci obok kapsuly
    if (has(W_CAP)) { // kapsula na srodku; gdy brakuje miejsca, najpierw sie zweza, potem znika
        Media md = media(); bool vol = GetTickCount64() < g_volUntil; ws t = md.on && !vol ? (md.artist.empty() ? md.title : md.title + L" · " + md.artist) : dayText(); double ctl = md.on && !vol ? 34 * 2 : 0, tw = vol ? 150 : min(230., q.tw(t, 14, true)), w = hw + 14 + 20 + 9 + tw + (ctl ? 6 + ctl : 12), a = le + (isl ? 10 : 6), b = rx - (isl ? 10 : 6);
        if (b - a < w) { tw -= w - (b - a); w = b - a; }
        if (tw >= 60) { double cx = max(a, min(b - w, (W - w) / 2)); if (hw > 0) { l.push_back({ B_HERO, 0, cx + 2, hw - 4 }); stands = true; } l.push_back({ B_CAP, 0, cx + hw, w - hw - ctl - (ctl ? 4 : 0) }); if (ctl) { l.push_back({ B_PLAY, 0, cx + w - ctl - 4, 34 }); l.push_back({ B_NEXT, 0, cx + w - 34 - 4, 34 }); } g_grp.push_back({ cx, w }); }
    }
    if (hw > 0 && !stands && rx - le > hw + 24) { double cx = max(le + 10, min(rx - 10 - hw, (W - hw) / 2)); l.push_back({ B_HERO, 0, cx + 2, hw - 4 }); g_grp.push_back({ cx, hw }); }
    g_grp.push_back({ rx, W - m - rx }); g_it = l; g_it.insert(g_it.end(), r.begin(), r.end());
}
static void ringDraw(G& q, double x, double y, double d, int v, Color c, Color bg) { Pen a(bg, 3.4f), b(c, 3.4f); b.SetStartCap(LineCapRound); b.SetEndCap(LineCapRound); q.g.DrawEllipse(&a, (REAL)x, (REAL)y, (REAL)d, (REAL)d); if (v > 0) q.g.DrawArc(&b, (REAL)x, (REAL)y, (REAL)d, (REAL)d, -90, (REAL)(v * 3.6)); }
static const char* netIcon() { return g_net == 2 ? I_WIFI : g_net == 1 ? I_LAN : I_NONET; }
static const char* volIcon() { return g_vol < 0 || g_mut || g_vol == 0 ? I_MUTE : g_vol < 50 ? I_VOL1 : I_VOL; }
static void batIcon(G& q, double x, double y, Color c, int pct, bool chg) { q.ring(x, y, 22, 12, 3.5, c, 1.6); q.rr(x + 23, y + 4, 2, 4, 1, c); q.rr(x + 3, y + 3, 16 * max(6, pct) / 100., 6, 1.5, pct <= 20 && !chg ? argb(255, 214, 60, 46) : c); if (chg) { PointF z[] = { PointF((REAL)x + 13, (REAL)y - 1), PointF((REAL)x + 7, (REAL)y + 7), PointF((REAL)x + 11, (REAL)y + 7), PointF((REAL)x + 9, (REAL)y + 13), PointF((REAL)x + 15, (REAL)y + 5), PointF((REAL)x + 11, (REAL)y + 5) }; SolidBrush b(g_t.acc); q.g.FillPolygon(&b, z, 6); } }
static void taskIcon(G& q, Bitmap* b, double x, double y, double z, bool dark) { // ciemna ikona na ciemnym pasku (i jasna na jasnym) dostaje podkladke
    static std::map<Bitmap*, int> kind; auto i = kind.find(b); if (i == kind.end()) i = kind.emplace(b, monoKind(b, .5)).first; if (i->second != (dark ? -1 : 1)) { q.pix(b, x, y, z); return; }
    q.rr(x, y, z, z, 8, dark ? argb(238, 255, 255, 255) : argb(230, 38, 48, 70)); q.pix(b, x + z * .12, y + z * .12, z * .76);
}
static void trayIcon(G& q, const TIcon& t, double x, double y, double s, Color ink, bool dark) { if (t.mono == (dark ? -1 : 1)) q.mono(t.bmp, x, y, s, ink); else q.pix(t.bmp, x, y, s, true); }
// ---------- Wrozka i Paker na pasku ----------
// Osobne male okno nad paskiem: animacja nie odswieza calego paska, a klikniecia przechodza do paska pod spodem.
static Bitmap* resBmp(int id);
enum { H_IDLE, H_DANCE, H_ACT, H_SLEEP }; struct Pose { int f = 0; double dx = 0, dy = 0, rot = 0, sq = 1, zz = -1; bool flip = false; };
static ULONGLONG g_heroUntil, g_heroNext; static int g_heroKind = 2;
static Pose heroPose(int mode, double t, int kind = 2) { // t: sekundy od poczatku
    Pose p; const double PI = 3.14159265;
    if (mode == H_DANCE) { double b = t * 2; int n = (int)b; double f = b - n; p.f = n % 2; p.flip = n / 4 % 2; p.dy = -5 * sin(PI * f); p.rot = 7 * sin(PI * b); p.sq = 1 - .06 * (1 - sin(PI * f)); }
    if (mode == H_ACT) { double f = min(1., t / 1.5); p.f = kind; p.dy = -8 * sin(PI * f); if (kind == 3) { p.dx = 8 * sin(2 * PI * f); p.flip = f > .25 && f < .75; } else p.rot = 5 * sin(4 * PI * f); }
    if (mode == H_SLEEP) { p.rot = 90; p.zz = fmod(t / 3, 1); }
    return p;
}
static void heroPaint(G& q, double cx, double base, double s, int who, const Pose& p) { // cx, base: miejsce miedzy stopami
    Bitmap* b = resBmp(4); if (!b || who < 1 || who > 2) return; const int W = 136, H = 120; double w = s * W / H, y = base + p.dy; int row = who == 1 ? 1 : 0;
    if (!p.rot || p.zz < 0) { double z = 1 + p.dy / 24; SolidBrush d(argb(60, 0, 0, 0)); q.g.FillEllipse(&d, RectF((REAL)(cx + p.dx - 13 * z), (REAL)(base - 2.5), (REAL)(26 * z), 4)); }
    GraphicsState st = q.g.Save(); q.g.TranslateTransform((REAL)(cx + p.dx), (REAL)y); if (p.zz >= 0) q.g.TranslateTransform((REAL)(-s * .5), (REAL)(-s * (who == 1 ? .4 : .32))); q.g.RotateTransform((REAL)p.rot); q.g.ScaleTransform((REAL)(p.flip ? -1 : 1), (REAL)p.sq);
    q.g.DrawImage(b, RectF((REAL)(-w / 2), (REAL)-s, (REAL)w, (REAL)s), (REAL)(p.f * W), (REAL)(row * H), (REAL)W, (REAL)H, UnitPixel); q.g.Restore(st);
    if (p.zz >= 0) for (int i = 0; i < 2; i++) { double f = fmod(p.zz + i * .5, 1), px = 9 + 4 * f, X = cx + s * .16 + 5 * f, Y = base - s * .56 - 10 * f; int a = (int)(255 * sin(3.14159 * f)); q.text(L"z", X + .8, Y - px / 2 + .8, 16, 16, px, argb(a / 2, 0, 0, 0), true); q.text(L"z", X, Y - px / 2, 16, 16, px, argb(a, 255, 206, 140), true); }
}
// ---------- motywy ----------
static const wchar_t* skinName(int i) { const wchar_t* n[NSKIN] = { T(L"Klasyczny"), T(L"Wróżka"), L"Paker", T(L"Ocean"), T(L"Las"), T(L"Zachód słońca") }; return n[i]; }
static void skinDeco(G& q, int skin, bool dark, double x, double y, double w, double h, double r, double W) { // wzor pod ikonami, przyciety do wyspy
    GraphicsPath c; G::rpath(c, x, y, w, h, r); GraphicsState st = q.g.Save(); q.g.SetClip(&c, CombineModeIntersect); motywWzor(q.g, skin, dark, x, y, w, h, W, g_s.top != 0); q.g.Restore(st);
}
static void skinGlass(G& q, double x, double y, double w, double h, double r, double W, int al = 0) { // tlo wyspy albo calej listwy; al: inna przezroczystosc
    auto c = [&](Color z) { return al ? argb(al, z.GetR(), z.GetG(), z.GetB()) : z; }; if (!g_t.skin) { q.rr(x, y, w, h, r, c(g_t.glass)); return; }
    GraphicsPath p; G::rpath(p, x, y, w, h, r); LinearGradientBrush b(PointF(-1, 0), PointF((REAL)W + 1, 0), c(g_t.glass), c(g_t.glass2)); q.g.FillPath(&b, &p); skinDeco(q, g_t.skin, g_t.dark, x, y, w, h, r, W);
}
static double heroBase() { bool isl = g_s.style == ST_ISL; return isl ? (g_s.top ? 8 : 4) + 48 - 4 : BH() - 4; } // od gory paska
static double heroSize() { return g_s.top ? 42 : 50; }
static void barPaint(G& q, double W, double H) {
    bool isl = g_s.style == ST_ISL, air = g_s.style == ST_AIR, lite = g_s.style == ST_LITE; double gy = isl ? (g_s.top ? 8 : 4) : 0, gh = isl ? 48 : H, cy = gy + gh / 2;
    barLayout(q, W); q.rr(0, 0, W, H, 0, argb(1, 0, 0, 0)); // prawie niewidoczne tlo, zeby prawy przycisk dzialal na calym pasku
    if (isl) for (auto& g : g_grp) { skinGlass(q, g.first, gy, g.second, gh, 17, W); q.ring(g.first, gy, g.second, gh, 17, g_t.line); }
    else if (air) { COLORREF z = g_t.skin ? SKIN[g_t.skin].d1 : RGB(10, 18, 44); int zr = GetRValue(z), zg = GetGValue(z), zb = GetBValue(z); LinearGradientBrush b(PointF(0, g_s.top ? (REAL)H : 0), PointF(0, g_s.top ? 0 : (REAL)H), argb(0, zr, zg, zb), argb(170, zr, zg, zb)); q.g.FillRectangle(&b, 0.f, 0.f, (REAL)W, (REAL)H); }
    else { if (lite) q.rr(0, 0, W, H, 0, g_t.solid); else skinGlass(q, 0, 0, W, H, 0, W, 228); q.rr(0, g_s.top ? H - 1 : 0, W, 1, 0, g_t.line); }
    Color ink = air ? argb(255, 255, 255, 255) : g_t.ink, dim = air ? argb(255, 222, 229, 242) : g_t.dim, hov = air ? argb(46, 255, 255, 255) : g_t.hov, acc = air ? argb(255, 255, 255, 255) : g_t.acc; auto text = [&](const ws& s, double x, double y, double w, double h, double px, Color c, bool b, int al) { if (air) q.text(s, x + .6, y + .9, w, h, px, argb(150, 0, 0, 0), b, al); q.text(s, x, y, w, h, px, c, b, al); };
    HWND fg = GetForegroundWindow(); int is = (int)(30 * g_k + .5);
    for (size_t n = 0; n < g_it.size(); n++) {
        auto& i = g_it[n]; double x = i.x, w = i.w, by = gy + (isl ? 4 : 3), bh = gh - (isl ? 8 : 6); bool hot = (int)n == g_hot, open = (i.t == B_CAP && g_panel == P_DAY) || (i.t == B_HW && g_panel == P_HW) || (i.t == B_QUICK && (g_panel == P_QUICK || g_panel == P_MIX)) || (i.t == B_TRAYMORE && g_panel == P_TRAY);
        if (i.t == B_TASK && g_dragI == i.i && g_dragX >= 0) x = g_dragX - w / 2;
        if (i.t == B_DESK) w = 14;
        if (hot || open) q.rr(x, by, w, bh, isl ? 13 : 10, hov);
        switch (i.t) {
        case B_START: { double s = 9.2, a = x + w / 2 - s - 1, b = cy - s - 1; for (int k = 0; k < 4; k++) q.rr(a + (k & 1) * (s + 2), b + (k >> 1) * (s + 2), s, s, 2.6, k == 3 ? ink : acc); break; }
        case B_TASK: {
            Task& t = g_tasks[i.i]; bool act = std::find(t.w.begin(), t.w.end(), fg) != t.w.end(); Bitmap* b = t.own ? t.own : t.icon.empty() ? 0 : getIcon(t.icon, is); double z = 30, iy = cy - z / 2 - (t.w.empty() ? 0 : 1.5);
            if (t.flash) q.rr(x, by, w, bh, isl ? 13 : 10, argb(120, g_t.acc.GetR(), g_t.acc.GetG(), g_t.acc.GetB())); else if (act && !hot) q.rr(x, by, w, bh, isl ? 13 : 10, hov);
            if (b) taskIcon(q, b, x + (w - z) / 2, iy, z, air || g_t.dark); else { q.rr(x + (w - z) / 2, iy, z, z, 8, g_t.acc); q.text(t.name.empty() ? L"?" : cap(t.name.substr(0, 1)), x, iy, w, z, 15, g_t.onAcc, true, 1); }
            if (!t.w.empty()) { double dw = act ? 18 : t.w.size() > 1 ? 10 : 5; q.rr(x + (w - dw) / 2, by + bh - 4, dw, 3, 1.5, act || t.flash ? acc : dim); } break; }
        case B_MORE: q.icon(I_DOTS, x + (w - 20) / 2, cy - 10, 20, ink, false, 3); break;
        case B_CAP: {
            Media m = media(); bool vol = GetTickCount64() < g_volUntil; double tx = x + 14 + 20 + 9;
            if (vol) { q.icon(volIcon(), x + 14, cy - 10, 20, ink); double bw = 96; q.rr(tx, cy - 3, bw, 6, 3, hov); q.rr(tx, cy - 3, bw * (g_mut ? 0 : max(0, (int)g_vol)) / 100., 6, 3, acc); text(std::to_wstring(max(0, (int)g_vol)) + L"%", tx + bw + 8, by, 50, bh, 14, ink, true, 0); }
            else if (m.on) { q.icon(I_NOTE, x + 14, cy - 10, 20, acc); text(m.artist.empty() ? m.title : m.title + L" · " + m.artist, tx, by, x + w - tx, bh, 14, ink, true, 0); }
            else { q.icon(I_CAL, x + 14, cy - 10, 20, acc); text(dayText(), tx, by, x + w - tx - 8, bh, 14, ink, true, 0); } break; }
        case B_PLAY: q.icon(media().play ? I_PAUSE : I_PLAY, x + 7, cy - 10, 20, ink, !media().play, 2.6); break;
        case B_NEXT: q.icon(I_NEXT, x + 8, cy - 9, 18, ink, false, 2); break;
        case B_TRAYMORE: q.icon(g_s.top ? I_DOWN : I_UP, x + 5, cy - 9, 18, ink); break;
        case B_TRAY: { auto& t = g_tray[i.i]; trayIcon(q, t, x + (w - TRAY) / 2, cy - TRAY / 2, TRAY, ink, air || g_t.dark); t.at = { (LONG)(g_mon.left + x * g_k), g_s.top ? g_mon.top : (LONG)(g_mon.bottom - H * g_k), (LONG)(g_mon.left + (x + w) * g_k), g_s.top ? (LONG)(g_mon.top + H * g_k) : g_mon.bottom }; break; }
        case B_WEA: q.icon(weaIcon(g_wea.code, g_wea.day), x + 9, cy - 10, 20, ink); text(deg(g_wea.now), x + 35, by, w - 35, bh, 14, ink, true, 0); break;
        case B_HW: ringDraw(q, x + 11, cy - 10, 20, max((int)g_cpu, (int)g_ram), acc, air ? argb(70, 255, 255, 255) : g_t.hov); if (w > 50) text(std::to_wstring(max((int)g_cpu, (int)g_ram)) + L"%", x + 39, by, w - 40, bh, 14, ink, true, 0); break;
        case B_QUICK: { q.icon(netIcon(), x + 10, cy - 10, 20, ink); q.icon(volIcon(), x + 38, cy - 10, 20, ink); if (i.i) { SYSTEM_POWER_STATUS p = {}; GetSystemPowerStatus(&p); batIcon(q, x + 66, cy - 6, ink, p.BatteryLifePercent, p.ACLineStatus == 1); } break; }
        case B_TIMER: { Color c = g_ring ? (air ? g_t.ink : g_t.onAcc) : ink; if (g_ring) q.rr(x, by, w, bh, isl ? 13 : 10, air ? argb(230, 255, 255, 255) : acc); if (g_ring && air) c = argb(255, 29, 36, 51); q.icon(g_s.tmLeft && !g_s.tmEnd ? I_PAUSE : I_TIMER, x + 9, cy - 10, 20, g_ring ? c : acc); if (g_ring) q.text(tmText(), x + 35, by, w - 37, bh, 14, c, true); else text(tmText(), x + 35, by, w - 37, bh, 14, c, true, 0); break; }
        case B_DESK: q.rr(x + w / 2 - 1, cy - (hot ? 13 : 9), 2, hot ? 26 : 18, 1, hot ? ink : argb(150, dim.GetR(), dim.GetG(), dim.GetB())); break;
        case B_CLOCK: if (has(W_DATE)) { text(timeText(), x, cy - 18, w - 11, 19, 14, ink, true, 2); text(shortDate(), x, cy, w - 11, 17, 12, dim, false, 2); } else text(timeText(), x, by, w, bh, 15, ink, true, 1); break;
        }
    }
}
static ws tipLine(ws s) { for (auto& c : s) if (c == '\r' || c == '\n') c = ' '; return s; }
static bool g_test; // uruchomiony z /test: zapisuje polozenie elementow dla testu na Windowsie
static void testLayout() {
    std::string o; for (auto& i : g_it) { int x = (int)(g_mon.left + (i.x + i.w / 2) * g_k), y = (int)(g_s.top ? g_mon.top + BH() / 2 * g_k : g_mon.bottom - BH() / 2 * g_k); o += std::to_string(i.t) + "|" + std::to_string(x) + "|" + std::to_string(y) + "|" + (i.t == B_TASK ? std::to_string(g_tasks[i.i].w.size()) + "|" + u8(g_tasks[i.i].name) + "|" + u8(g_tasks[i.i].key) : i.t == B_TRAY ? "0|" + u8(tipLine(g_tray[i.i].tip)) : "") + "\n"; } writeFile(dataDir() + (g_cur ? L"\\uklad" + std::to_wstring(g_cur + 1) : ws(L"\\uklad")) + L".txt", o);
}
static void heroDraw();
static void barDraw1() {
    if (!g_bar.h) return;
    int w = g_mon.right - g_mon.left, h = (int)(BH() * g_k + .5); if (!g_bar.size(w, h)) return;
    g_bar.draw(g_k, [&](G& q) { barPaint(q, w / g_k, h / g_k); }); g_bar.show(g_mon.left, g_s.top ? g_mon.top : g_mon.bottom - h); if (g_test) testLayout();
}
static void barDraw() { barsEach(barDraw1); heroDraw(); }
static ws barSig() { // rysujemy tylko wtedy, gdy cos widocznego sie zmienilo
    Media m = media(); SYSTEM_POWER_STATUS p = {}; GetSystemPowerStatus(&p); return timeText() + shortDate() + m.title + m.artist + std::to_wstring(m.on * 2 + m.play) + L"|" + std::to_wstring(has(W_HW) ? max((int)g_cpu, (int)g_ram) : 0) + L"|" + std::to_wstring(g_vol) + L"," + std::to_wstring(g_mut) + L"," + std::to_wstring(g_net) + L"," + std::to_wstring(p.BatteryLifePercent) + L"," + std::to_wstring(p.ACLineStatus) + L"," + std::to_wstring(GetTickCount64() < g_volUntil) + L"|" + (tmOn() ? tmText() : L"") + std::to_wstring(g_ring);
}
static bool heroStill() { BOOL a = TRUE; SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &a, 0); SYSTEM_POWER_STATUS p = {}; GetSystemPowerStatus(&p); return !a || g_s.style == ST_LITE || (p.SystemStatusFlag & 1); } // bez ruchu: animacje wylaczone w Windows, styl Lekki, oszczedzanie baterii
static int heroMode() {
    if (GetTickCount64() < g_heroUntil) return H_ACT;
    Media m = media(); if (m.on && m.play) return H_DANCE;
    SYSTEM_POWER_STATUS p = {}; GetSystemPowerStatus(&p); if (!(p.BatteryFlag & 128) && p.BatteryLifePercent <= 15 && p.ACLineStatus != 1) return H_SLEEP;
    LASTINPUTINFO i = { sizeof i, 0 }; return GetLastInputInfo(&i) && GetTickCount() - i.dwTime > 300000 ? H_SLEEP : H_IDLE;
}
static void heroDraw() {
    Na na(0); static int mode = -1; static ULONGLONG t0; static UINT every; if (!g_her.h) return;
    It* it = 0; for (auto& i : g_it) if (i.t == B_HERO) it = &i;
    if (!g_s.hero || !it || g_full) { ShowWindow(g_her.h, SW_HIDE); if (every) KillTimer(g_main, 5); every = 0; mode = -1; return; }
    int m = heroMode(); ULONGLONG now = GetTickCount64(); if (m != mode) { mode = m; t0 = now; } bool still = heroStill();
    const double W = 84, up = g_s.top ? 0 : 22, H = BH() + up; if (!g_her.size((int)(W * g_k + .5), (int)(H * g_k + .5))) return;
    Pose p = still && m != H_SLEEP ? Pose() : heroPose(m, still ? 1 : (now - t0) / 1000., g_heroKind); if (still && m == H_DANCE) p.f = 1; if (still && m == H_ACT) p.f = g_heroKind;
    g_her.draw(g_k, [&](G& q) { heroPaint(q, W / 2, up + heroBase(), heroSize(), g_s.hero, p); });
    g_her.show((int)(g_mon.left + (it->x + it->w / 2 - W / 2) * g_k), g_s.top ? g_mon.top : g_mon.bottom - g_her.ht); if (!IsWindowVisible(g_her.h)) SetWindowPos(g_her.h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    UINT e = m == H_IDLE || (still && m != H_ACT) ? 0 : m == H_SLEEP ? 120 : 45; if (e != every) { if (e) SetTimer(g_main, 5, e, 0); else KillTimer(g_main, 5); every = e; }
}
static void heroPlay(int kind) { g_heroKind = kind; g_heroUntil = GetTickCount64() + 1500; heroDraw(); }
static void heroTick() { // raz na sekunde: zmiana nastroju, a co jakis czas drobny ruch
    if (!g_s.hero || g_full) return;
    static int was = -1; int m = heroMode(); ULONGLONG t = GetTickCount64(); if (m != H_IDLE) g_heroNext = t + 25000; else if (t > g_heroNext) { g_heroNext = t + 20000 + t % 25000; if (!heroStill()) { heroPlay(1 + (int)(t / 7 % 3)); return; } } if (m != was) { was = m; heroDraw(); }
}
static void barMaybe() { static ws was; ws s = barSig(); if (s != was) { was = s; barDraw(); } }
static UINT_PTR direct(DWORD msg, APPBARDATA& a) { // na chwile oddaje pierwszenstwo prawdziwemu oknu paska, zeby zgloszenie trafilo prosto do Eksploratora
    if (g_host) SetWindowPos(g_host, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    UINT_PTR r = SHAppBarMessage(msg, &a); if (g_host) SetWindowPos(g_host, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); return r;
}
static void hostPlace() { // inne programy pytaja okno Shell_TrayWnd, gdzie lezy pasek (np. Menu Start by Paker); ukryte okno ma wiec miejsce naszego paska
    HWND host = g_cur ? g_host2 : g_host; if (!host) return;
    int h = (int)(BH() * g_k + .5); SetWindowPos(host, HWND_TOPMOST, g_mon.left, g_s.top ? g_mon.top : g_mon.bottom - h, g_mon.right - g_mon.left, h, SWP_NOACTIVATE);
}
static void placeOne(const RECT& mon) { // miejsce na ekranie; okna zmaksymalizowane koncza sie na pasku
    bool app = !(g_split && g_cur); g_mon = mon; SetWindowPos(g_bar.h, 0, g_mon.left, g_mon.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE); UINT d = GetDpiForWindow(g_bar.h); g_k = (d ? d : 96) / 96.;
    APPBARDATA a = { sizeof a }; a.hWnd = g_bar.h; a.uCallbackMessage = WM_BARCB; if (app) direct(ABM_NEW, a); // po restarcie Eksploratora trzeba zglosic sie od nowa; powtorne zgloszenie nic nie zmienia
    int h = (int)(BH() * g_k + .5); a.uEdge = g_s.top ? ABE_TOP : ABE_BOTTOM; a.rc = g_mon; if (g_s.top) a.rc.bottom = a.rc.top + h; else a.rc.top = a.rc.bottom - h;
    if (app) direct(ABM_SETPOS, a);
    hostPlace(); barDraw1(); g_work = g_mon; if (g_s.top) g_work.top += h; else g_work.bottom -= h;
}
static void dropOn(HWND h);
static void place() { // wszystkie paski: tyle, ile monitorow, albo tylko glowny
    Na na(0); auto v = monitors(); g_monN = v.size(); size_t want = g_s.multi ? v.size() : 1; placeOne(v[0]);
    while (g_st.size() + 1 < want) { g_st.emplace_back(new BarSt); g_st.back()->bar.h = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_NOACTIVATE, L"PakerTaskbarBar", APPNAME, WS_POPUP, 0, 0, 10, 10, 0, 0, g_inst, 0); dropOn(g_st.back()->bar.h); g_st.back()->host = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, L"Shell_SecondaryTrayWnd", L"", WS_POPUP, 0, 0, 0, 0, 0, 0, g_inst, 0); } // ukryte okno tej klasy mowi Menu Start by Paker, gdzie lezy pasek
    for (size_t j = 0; j < g_st.size(); j++) { bool on = j + 1 < want, was = g_st[j]->on; g_st[j]->on = on; Na n((int)j + 1); if (on) { placeOne(v[j + 1]); ShowWindow(g_bar.h, g_full ? SW_HIDE : SW_SHOWNA); } else if (was) { APPBARDATA a = { sizeof a }; a.hWnd = g_bar.h; direct(ABM_REMOVE, a); ShowWindow(g_bar.h, SW_HIDE); if (g_host2) SetWindowPos(g_host2, 0, -32000, -32000, 0, 0, SWP_NOZORDER | SWP_NOACTIVATE); } }
    heroDraw();
}
static void workCheck() { // Windows zwalnia miejsce po swoim pasku z opoznieniem
    if (g_split && g_cur) return;
    int& tries = g_wtry; MONITORINFO mi = { sizeof mi }; GetMonitorInfoW(MonitorFromPoint(POINT{ g_mon.left + 1, g_mon.top + 1 }, MONITOR_DEFAULTTOPRIMARY), &mi); bool ok = g_s.top ? mi.rcWork.top == g_work.top : mi.rcWork.bottom == g_work.bottom; if (ok) { tries = 0; return; } if (tries++ > 5 && tries % 10) return; if (tries > 1) { APPBARDATA a = { sizeof a }; a.hWnd = g_bar.h; direct(ABM_REMOVE, a); } placeOne(g_mon); // ponowne zgloszenie wymusza przeliczenie miejsca
}
static bool fullScreen() {
    auto covers = [](HWND h) { RECT r; return h && IsWindow(h) && IsWindowVisible(h) && !IsIconic(h) && GetWindowRect(h, &r) && r.left <= g_mon.left && r.top <= g_mon.top && r.right >= g_mon.right && r.bottom >= g_mon.bottom; };
    HWND f = GetForegroundWindow(); if (g_fullW && (!f || !onMon(f))) return covers(g_fullW); // film na tym ekranie zostaje bez paska, gdy ktos pracuje na drugim
    g_fullW = 0; if (!f || !onMon(f)) return false;
    DWORD p = 0; GetWindowThreadProcessId(f, &p); if (p == GetCurrentProcessId()) return false; ws c = classOf(f); for (auto x : { L"Progman", L"WorkerW", L"Shell_TrayWnd", L"Shell_SecondaryTrayWnd", L"Windows.UI.Core.CoreWindow", L"XamlExplorerHostIslandWindow", L"MultitaskingViewFrame", L"ForegroundStaging" }) if (c == x) return false;
    if (!covers(f) || ((GetWindowLongPtrW(f, GWL_STYLE) & WS_CAPTION) == WS_CAPTION && IsZoomed(f))) return false;
    g_fullW = f; return true;
}

// ---------- podpowiedz z nazwa ----------
static void tipHide() { ShowWindow(g_tip.h, SW_HIDE); KillTimer(g_bar.h, 5); }
static int g_dropI = -1; // ikona, nad ktora ktos trzyma przeciagany plik
static ws tipText(const It& i) {
    if (i.t == B_TASK && i.i == g_dropI && i.i < (int)g_tasks.size()) return ws(T(L"Otwórz w")) + L": " + g_tasks[i.i].name;
    switch (i.t) {
    case B_START: return T(L"Start"); case B_TASK: { auto& t = g_tasks[i.i]; return t.w.size() == 1 ? titleOf(t.w[0]) : t.w.empty() ? t.name : t.name + L" (" + std::to_wstring(t.w.size()) + L")"; }
    case B_TRAY: return g_tray[i.i].tip; case B_TRAYMORE: return T(L"Ikony programów"); case B_CAP: { Media m = media(); return m.on ? m.title + (m.artist.empty() ? L"" : L" · " + m.artist) : dayText(); } case B_PLAY: return media().play ? T(L"Wstrzymaj") : T(L"Odtwórz"); case B_NEXT: return T(L"Następny");
    case B_WEA: return g_wea.city + L", " + weaName(g_wea.code); case B_HW: return ws(T(L"Procesor")) + L" " + std::to_wstring(g_cpu) + L"%, " + T(L"pamięć") + L" " + std::to_wstring(g_ram) + L"%"; case B_QUICK: return T(L"Szybkie ustawienia"); case B_CLOCK: return dayText(); case B_DESK: return T(L"Pokaż pulpit"); case B_TIMER: return g_ring ? T(L"Czas minął") : T(L"Minutnik"); case B_HERO: return g_s.hero == 1 ? T(L"Wróżka") : L"Paker";
    } return L"";
}
static void tipShow() {
    if (g_hot < 0 || g_hot >= (int)g_it.size() || g_panel) return;
    It i = g_it[g_hot]; ws s = tipText(i); if (s.empty()) return;
    s = tipLine(s);
    double w = 0; g_tip.size(8, 8); g_tip.draw(1, [&](G& q) { w = min(420., q.tw(s, 13)) + 24; }); int W = (int)(w * g_k), H = (int)(32 * g_k); if (!g_tip.size(W, H)) return;
    g_tip.draw(g_k, [&](G& q) { q.rr(0, 0, w, 32, 10, g_t.solid); q.ring(0, 0, w, 32, 10, argb(50, 110, 120, 140)); q.text(s, 12, 0, w - 22, 32, 13, g_t.ink); });
    int x = (int)(g_mon.left + (i.x + i.w / 2) * g_k) - W / 2; x = max((int)g_mon.left + 6, min((int)g_mon.right - W - 6, x)); double off = BH() + (i.t == B_HERO ? 14 : 4); int y = g_s.top ? (int)(g_mon.top + off * g_k) : (int)(g_mon.bottom - off * g_k) - H; g_tip.show(x, y); SetWindowPos(g_tip.h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

// ==================== panele ====================
enum { A_NONE, A_CLOSE, A_BELL, A_PREV, A_PLAY, A_NEXT, A_CITY, A_CITYX, A_MON, A_WIFI, A_BT, A_DARK, A_NIGHT, A_SHOT, A_WINSET, A_MUTE, A_VOL, A_BRI, A_LOCK, A_SETTINGS, A_TASKMGR, A_TRAY, A_TAB, A_STYLE, A_POS, A_COLOR, A_SHOW, A_AUTO, A_EXIT, A_THEME, A_LANG, A_AD, A_MAIL, A_OK, A_SITE, A_HERO, A_SKIN, A_NOTE, A_TLESS, A_TMORE, A_TSTART, A_TPAUSE, A_TSTOP, A_HWOPEN, A_HELP, A_ALTTAB, A_MENU, A_CLIP, A_CLSET, A_CLPICK, A_CLPIN, A_CLDEL, A_CLCLEAR, A_MULTI, A_OKNA, A_PLIKI, A_MIX, A_MIXV, A_MIXM, A_OUT, A_BACK };
struct Zone { double x, y, w, h; int act, arg; }; static std::vector<Zone> g_z; static int g_zhot = -1, g_zfoc = -1, g_zdrag = -1, g_tab = 1, g_month; static double g_pk = 1, g_ph, g_pfit = 1; static int g_px, g_py, g_ax; static bool g_city, g_keys; static ws g_buf;
static Bitmap* g_back; static RECT g_backAt; static ULONGLONG g_closedAt; static int g_closedP, g_anim;
struct Ad { std::string id; ws title[NLANG]; std::string icon; }; struct AdRes { Ad ad; Bitmap* pic = 0; }; static AdRes g_ad; static bool g_adBusy;
static bool idOk(const std::string& s) { if (s.empty() || s.size() > 40) return false; for (char c : s) if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return false; return true; }
static std::vector<Ad> parseAds(const std::string& d) {
    std::vector<Ad> r; JsP p(d); Js j = p.val(); const Js* b = p.ok ? j.get("banners") : 0; if (!b) return r;
    for (auto& x : b->a) {
        Ad a; auto id = x.get("id"), pl = x.get("platforms"), tt = x.get("titles"), ic = x.get("icon"); if (!id || !idOk(id->s) || id->s == "taskbar" || id->s == "start-menu" || !tt) continue;
        bool win = !pl; if (pl) for (auto& q : pl->a) if (q.s == "windows") win = true;
        if (!win) continue;
        a.id = id->s; for (int i = 0; i < NLANG; i++) { const Js* v = tt->get(LCODE[i]); if (!v || v->s.empty()) v = tt->get("en"); a.title[i] = v ? u16(v->s) : L""; }
        if (a.title[L_EN].empty()) continue;
        if (ic) { std::string u = ic->s, h = "https://pakersoft.com/"; if (u.compare(0, h.size(), h) == 0) u = u.substr(h.size()); if (!u.empty() && u.find("..") == std::string::npos && u.find(':') == std::string::npos && u[0] != '/') a.icon = u; } // tylko nasza strona
        r.push_back(a);
    } return r;
}
static void loadAd() {
    if (g_adBusy) return;
    g_adBusy = true; int turn = g_s.ad++; saveCfg(); ws cache = dataDir() + L"\\banners.json";
    std::thread([=] {
        std::string d; std::vector<Ad> v; if (download(L"pakersoft.com", L"/banners.json", 2000000, d)) v = parseAds(d);
        if (!v.empty()) writeFile(cache, d); else if (readFile(cache, d)) v = parseAds(d);
        auto* r = new AdRes; if (!v.empty()) { r->ad = v[turn % v.size()]; std::string p; if (!r->ad.icon.empty() && download(L"pakersoft.com", L"/" + u16(r->ad.icon), 300000, p)) if (IStream* s = SHCreateMemStream((const BYTE*)p.data(), (UINT)p.size())) { std::unique_ptr<Bitmap> b(Bitmap::FromStream(s)); if (b && b->GetLastStatus() == Ok && b->GetWidth() <= 1024 && b->GetHeight() <= 1024) r->pic = b->Clone(0, 0, b->GetWidth(), b->GetHeight(), PixelFormat32bppARGB); s->Release(); } }
        if (!PostMessageW(g_main, WM_AD, 0, (LPARAM)r)) { delete r->pic; delete r; } }).detach();
}
static Bitmap* resBmp(int id) { static std::map<int, Bitmap*> m; auto i = m.find(id); if (i != m.end()) return i->second; Bitmap* b = 0; if (HRSRC q = FindResourceW(g_inst, MAKEINTRESOURCEW(id), RT_RCDATA)) if (IStream* s = SHCreateMemStream((const BYTE*)LockResource(LoadResource(g_inst, q)), SizeofResource(g_inst, q))) { b = new Bitmap(s); s->Release(); } return m[id] = b; }

struct UI { // elementy panelu; kazdy klikalny zapisuje swoje miejsce
    G& q; int n = 0; explicit UI(G& x) : q(x) {}
    bool zone(double x, double y, double w, double h, int act, int arg = 0) { g_z.push_back({ x, y, w, h, act, arg }); bool hot = n == g_zhot; foc = n == g_zfoc && g_keys; n++; return hot; }
    bool foc = false; void focus(double x, double y, double w, double h, double r) { if (foc) q.ring(x - 2, y - 2, w + 4, h + 4, r + 2, g_t.ink, 2); }
    void tile(double x, double y, double w, double h) { q.rr(x, y, w, h, 16, g_t.tile); if (g_s.style == ST_LITE) q.ring(x, y, w, h, 16, g_t.line); }
    void btn(const ws& s, double x, double y, double w, double h, int act, int arg, bool on, const char* ic = 0, double px = 14) {
        bool hot = zone(x, y, w, h, act, arg); q.rr(x, y, w, h, 12, on ? g_t.acc : g_t.tile); if (!on && g_s.style == ST_LITE) q.ring(x, y, w, h, 12, g_t.line); if (hot) q.rr(x, y, w, h, 12, on ? argb(36, 255, 255, 255) : g_t.hov); focus(x, y, w, h, 12);
        double iw = ic ? 25 : 0; px = q.fit(s, w - 14 - iw, px, true); double tw = min(w - 14 - iw, q.tw(s, px, true)), tx = x + (w - tw - iw) / 2; Color c = on ? g_t.onAcc : g_t.ink; if (ic) q.icon(ic, tx, y + h / 2 - 9, 18, c); q.text(s, tx + iw, y, tw + 2, h, px, c, true);
    }
    void round(const char* ic, double x, double y, double d, int act, int arg, bool on, bool fill = false) { bool hot = zone(x, y, d, d, act, arg); q.rr(x, y, d, d, d / 2, on ? g_t.acc : hot ? g_t.hov : argb(0, 0, 0, 0)); focus(x, y, d, d, d / 2); q.icon(ic, x + d / 2 - 10, y + d / 2 - 10, 20, on ? g_t.onAcc : g_t.ink, fill, 2); }
    void bar(double x, double y, double w, double v) { q.rr(x, y, w, 5, 2.5, g_t.hov); q.rr(x, y, max(5., w * max(0., min(1., v))), 5, 2.5, g_t.acc); }
    void slider(const char* ic, double x, double y, double w, int act, int v, int mute) { tile(x, y, w, 48); if (mute) round(ic, x + 6, y + 6, 36, mute, 0, false); else q.icon(ic, x + 14, y + 14, 20, g_t.ink); double sx = x + 52, sw = w - 52 - 54; zone(sx - 8, y + 4, sw + 16, 40, act); focus(sx - 8, y + 6, sw + 16, 36, 10); q.rr(sx, y + 21, sw, 6, 3, g_t.hov); q.rr(sx, y + 21, max(6., sw * v / 100.), 6, 3, g_t.acc); q.rr(sx + sw * v / 100. - 8, y + 16, 16, 16, 8, g_t.acc); q.rr(sx + sw * v / 100. - 3.5, y + 20.5, 7, 7, 3.5, g_t.onAcc); q.text(std::to_wstring(v), x + w - 48, y, 34, 48, 14, g_t.ink, true, 2); }
};
#include "schowek.h"
static double panelW() { return g_panel == P_DAY ? 640 : g_panel == P_SET ? 560 : g_panel == P_TRAY ? 2 * TPAD + trayCols(trayRest().size()) * TCELL : 372; }
static double cityField(UI& u, double x, double y, double w) { // pole z miastem; pogoda laczy sie z internetem dopiero po jego wpisaniu
    G& q = u.q; bool hot = u.zone(x, y, w, 40, A_CITY); q.rr(x, y, w, 40, 12, hot || g_city ? g_t.hov : g_t.tile); q.ring(x, y, w, 40, 12, g_city ? g_t.acc : g_t.hov, g_city ? 2 : 1); q.icon(I_PIN, x + 11, y + 11, 18, g_t.dim); ws s = g_city ? g_buf : g_s.city; if (s.empty() && !g_city) q.text(T(L"Wpisz miasto"), x + 36, y, w - 44, 40, 14, g_t.dim); else { double tw = min(w - 46, q.tw(s, 14, true)); q.text(s, x + 36, y, w - 44, 40, 14, g_t.ink, true); if (g_city) q.rr(x + 37 + tw, y + 11, 1.6, 18, 0, g_t.acc); } return 40;
}
static ws g_noteTxt; static HWND g_noteW, g_noteE; static bool g_noteRead;
static const ws& noteText() { if (!g_noteRead) { g_noteRead = true; std::string d; if (readFile(dataDir() + L"\\notatka.txt", d, 100000)) g_noteTxt = u16(d); } return g_noteTxt; }
static double diskUsed() { static ULONGLONG at; static double v = -1; if (!at || GetTickCount64() - at > 10000) { at = GetTickCount64(); ULARGE_INTEGER f, a; v = GetDiskFreeSpaceExW((known(FOLDERID_Windows).substr(0, 3)).c_str(), 0, &a, &f) && a.QuadPart ? 1 - (double)f.QuadPart / (double)a.QuadPart : -1; } return v; }
static const double WH = 142; // wysokosc widzetow
static void paintWidgets(UI& u, double x, double y) {
    G& q = u.q; const double w = 197.3; auto head = [&](const char* i, const wchar_t* s, double X) { q.icon(i, X + 14, y + 12, 18, g_t.acc); q.text(s, X + 40, y + 10, w - 50, 22, q.fit(s, w - 52, 14.5, true), g_t.ink, true); };
    { bool hot = u.zone(x, y, w, WH, A_NOTE); u.tile(x, y, w, WH); if (hot) q.rr(x, y, w, WH, 16, g_t.hov); u.focus(x, y, w, WH, 16); head(I_PEN, T(L"Notatka"), x); const ws& s = noteText(); bool any = s.find_first_not_of(L" \r\n\t") != ws::npos; q.box(any ? s.substr(0, 600) : ws(T(L"Kliknij, aby pisać")), x + 14, y + 38, w - 26, WH - 46, 13.5, any ? g_t.ink : g_t.dim); }
    double X = x + w + 10; u.tile(X, y, w, WH); head(I_TIMER, T(L"Minutnik"), X); bool idle = !tmOn(); q.text(tmText(), X + 46, y + 40, w - 92, 44, q.fit(tmText(), w - 94, 32, true), g_ring ? g_t.acc : g_t.ink, true, 1);
    if (idle) { u.round(I_MINUS, X + 10, y + 44, 36, A_TLESS, 0, false); u.round(I_PLUS, X + w - 46, y + 44, 36, A_TMORE, 0, false); u.btn(T(L"Uruchom"), X + 12, y + WH - 48, w - 24, 36, A_TSTART, 0, true, 0, 13.5); }
    else if (g_ring) { u.btn(T(L"Czas minął"), X + 12, y + WH - 48, w - 24, 36, A_TSTOP, 0, true, I_CHECK, 13.5); }
    else { double b = (w - 32) / 2; if (g_s.tmEnd) u.btn(T(L"Wstrzymaj"), X + 12, y + WH - 48, b, 36, A_TPAUSE, 0, true, 0, 13.5); else u.btn(T(L"Wznów"), X + 12, y + WH - 48, b, 36, A_TSTART, 0, true, 0, 13.5); u.btn(T(L"Zatrzymaj"), X + 20 + b, y + WH - 48, b, 36, A_TSTOP, 0, false, 0, 13.5); }
    X += w + 10; bool hot = u.zone(X, y, w, WH, A_HWOPEN); u.tile(X, y, w, WH); if (hot) q.rr(X, y, w, WH, 16, g_t.hov); u.focus(X, y, w, WH, 16); head(I_CHIP, T(L"Stan sprzętu"), X); double d = diskUsed(); struct { const wchar_t* n; double v; } r[] = { { T(L"Procesor"), g_cpu / 100. }, { T(L"Pamięć"), g_ram / 100. }, { T(L"Dysk"), d } };
    for (int i = 0; i < 3; i++) { double Y = y + 38 + i * 33; if (r[i].v < 0) continue; q.text(r[i].n, X + 14, Y, w - 70, 18, q.fit(r[i].n, w - 72, 13, false), g_t.ink); q.text(std::to_wstring((int)(r[i].v * 100 + .5)) + L"%", X + 14, Y, w - 28, 18, 13, g_t.dim, true, 2); u.bar(X + 14, Y + 20, w - 28, r[i].v); }
}
static double paintDay(UI& u) {
    G& q = u.q; double x = 14, y = 14, w = 612; u.tile(x, y, w, 78); double tw = q.tw(timeText(), 44, true); q.text(timeText(), x + 16, y, tw + 4, 78, 44, g_t.ink, true); q.text(cap(dateText(L"dddd")), x + 34 + tw, y + 16, 300, 24, 16, g_t.ink, true); q.text(g_lang == 13 ? dateText(L"yyyy年M月d日") : dateText(L"d MMMM yyyy"), x + 34 + tw, y + 39, 300, 22, 14, g_t.dim); u.btn(T(L"Powiadomienia"), x + w - 166, y + 19, 152, 40, A_BELL, 0, false, I_BELL); y += 88;
    Media m = media(); u.tile(x, y, w, 70); q.rr(x + 14, y + 12, 46, 46, 13, g_t.acc); q.icon(I_NOTE, x + 25, y + 23, 24, g_t.onAcc);
    if (m.on) { q.text(m.title, x + 74, y + 13, w - 74 - 150, 24, 16, g_t.ink, true); q.text(m.artist, x + 74, y + 36, w - 74 - 150, 20, 14, g_t.dim); u.round(I_PREV, x + w - 142, y + 15, 40, A_PREV, 0, false); u.round(m.play ? I_PAUSE : I_PLAY, x + w - 98, y + 13, 44, A_PLAY, 0, true, !m.play); u.round(I_NEXT, x + w - 50, y + 15, 40, A_NEXT, 0, false); }
    else { q.text(T(L"Teraz nic nie gra"), x + 74, y + 13, w - 90, 24, 16, g_t.ink, true); q.text(T(L"Włącz muzykę w dowolnym programie, a pokaże się tutaj."), x + 74, y + 36, w - 90, 20, q.fit(T(L"Włącz muzykę w dowolnym programie, a pokaże się tutaj."), w - 92, 14, false), g_t.dim); } y += 80;
    double cw = 301, h = 236; u.tile(x, y, cw, h); Wea& a = g_wea;
    if (g_s.city.empty() || a.st == 3 || a.st == 0) { q.icon(I_SUN, x + 16, y + 16, 34, g_t.acc); q.text(T(L"Pogoda"), x + 60, y + 16, cw - 70, 34, 18, g_t.ink, true); ws t = a.st == 3 ? T(L"Nie znaleziono takiego miasta. Sprawdź pisownię.") : g_weaBusy ? T(L"Sprawdzam...") : T(L"Wpisz swoje miasto i naciśnij Enter albo włącz lokalizację w Windows. Pogodę podaje serwis Open-Meteo."); q.para(t, x + 16, y + 62, cw - 32, 14, g_t.dim); cityField(u, x + 14, y + h - 54, cw - 28); }
    else {
        q.icon(weaIcon(a.code, a.day), x + 16, y + 16, 44, g_t.acc, false, 1.6); double t2 = q.tw(deg(a.now), 40, true); q.text(deg(a.now), x + 72, y + 12, t2 + 4, 50, 40, g_t.ink, true); double rx = x + 84 + t2, rw = cw - 98 - t2; if (a.st == 1) { ws nm = weaName(a.code); q.text(nm, rx, y + 15, rw, 22, q.fit(nm, rw, 15, true), g_t.ink, true); q.text(deg(a.lo) + L" / " + deg(a.hi), rx, y + 37, rw, 20, 13, g_t.dim); } else q.text(T(L"Brak połączenia"), rx, y + 15, rw, 40, 13, g_t.dim);
        double c5 = (cw - 20) / 5; for (size_t i = 0; i < a.h.size(); i++) { double z = x + 10 + i * c5; wchar_t b[16]; swprintf(b, 16, L"%d:00", a.h[i].hour); q.text(b, z, y + 80, c5, 18, 12, g_t.dim, false, 1); q.icon(weaIcon(a.h[i].code, a.h[i].day), z + c5 / 2 - 11, y + 102, 22, g_t.ink); q.text(deg(a.h[i].t), z, y + 130, c5, 20, 14, g_t.ink, true, 1); }
        cityField(u, x + 14, y + h - 54, cw - 28);
    }
    double kx = x + cw + 10; u.tile(kx, y, cw, h); SYSTEMTIME n; GetLocalTime(&n); if (g_now) n = *g_now; int mo = n.wYear * 12 + n.wMonth - 1 + g_month, Y = mo / 12, M = mo % 12 + 1; SYSTEMTIME f = {}; f.wYear = (WORD)Y; f.wMonth = (WORD)M; f.wDay = 1; FILETIME ft; SystemTimeToFileTime(&f, &ft); FileTimeToSystemTime(&ft, &f); wchar_t fd[4] = L"0"; GetLocaleInfoEx(g_loc, LOCALE_IFIRSTDAYOFWEEK, fd, 4); int st = (_wtoi(fd) + 1) % 7, off = (f.wDayOfWeek - st + 7) % 7; static const int DM[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 }; int days = DM[M - 1] + (M == 2 && (Y % 4 == 0 && (Y % 100 || Y % 400 == 0)));
    q.text(cap(dateText(g_lang == 13 ? L"yyyy年M月" : L"MMMM yyyy", &f)), kx + 16, y + 8, 200, 32, 15, g_t.ink, true); u.round(I_LEFT, kx + cw - 78, y + 8, 32, A_MON, -1, false); u.round(I_RIGHT, kx + cw - 42, y + 8, 32, A_MON, 1, false); double c7 = (cw - 20) / 7;
    for (int i = 0; i < 7; i++) { wchar_t b[24] = L""; GetLocaleInfoEx(u16(LCODE[g_lang]).c_str(), LOCALE_SSHORTESTDAYNAME1 + (i + st + 6) % 7, b, 24); q.text(b, kx + 10 + i * c7, y + 44, c7, 20, 12, g_t.dim, false, 1); }
    for (int i = 0; i < days; i++) { int p = i + off; double cx = kx + 10 + p % 7 * c7, cy = y + 66 + p / 7 * 27; bool td = !g_month && i + 1 == n.wDay; if (td) q.rr(cx + c7 / 2 - 16, cy, 32, 25, 9, g_t.acc); q.text(std::to_wstring(i + 1), cx, cy, c7, 25, 13, td ? g_t.onAcc : g_t.ink, td, 1); }
    paintWidgets(u, x, y + h + 10); return y + h + 10 + WH + 14;
}
static double paintQuick(UI& u) {
    G& q = u.q; double x = 14, y = 14, w = 167; struct Q { const char* i; const wchar_t *n, *s; int a; bool on; }; ws net = g_net == 2 ? T(L"Połączono") : g_net == 1 ? T(L"Kabel") : T(L"Brak połączenia"); bool dk = sysDark();
    Q v[] = { { netIcon(), T(L"Sieć i Wi-Fi"), net.c_str(), A_WIFI, g_net != 0 }, { I_BT, L"Bluetooth", T(L"Urządzenia"), A_BT, false }, { I_MOON, T(L"Tryb ciemny"), dk ? T(L"Włączony") : T(L"Wyłączony"), A_DARK, dk }, { I_EYE, T(L"Nocne światło"), T(L"Ustawienia"), A_NIGHT, false }, { I_SHOT, T(L"Zrzut ekranu"), T(L"Zaznacz obszar"), A_SHOT, false }, { I_WIN, T(L"Ustawienia"), L"Windows", A_WINSET, false } };
    for (int i = 0; i < 6; i++) { double X = x + (i & 1) * (w + 10), Y = y + (i >> 1) * 72; bool hot = u.zone(X, Y, w, 62, v[i].a); q.rr(X, Y, w, 62, 16, v[i].on ? g_t.acc : g_t.tile); if (!v[i].on && g_s.style == ST_LITE) q.ring(X, Y, w, 62, 16, g_t.line); if (hot) q.rr(X, Y, w, 62, 16, v[i].on ? argb(36, 255, 255, 255) : g_t.hov); u.focus(X, Y, w, 62, 16); Color c = v[i].on ? g_t.onAcc : g_t.ink; q.icon(v[i].i, X + 14, Y + 20, 22, c); q.text(v[i].n, X + 47, Y + 12, w - 54, 20, q.fit(v[i].n, w - 54, 14, true), c, true); q.text(v[i].s, X + 47, Y + 32, w - 54, 18, q.fit(v[i].s, w - 54, 12.5, false), v[i].on ? c : g_t.dim); }
    y += 216; if (g_vol >= 0) { u.slider(volIcon(), x, y, 344, A_VOL, g_vol, A_MUTE); y += 58; } if (g_bri >= 0) { u.slider(I_SUN, x, y, 344, A_BRI, g_bri, 0); y += 58; }
    u.btn(T(L"Głośność programów"), x, y, 167, 42, A_MIX, 0, false, I_VOL); u.btn(T(L"Historia schowka"), x + 177, y, 167, 42, A_CLIP, 0, false, I_CLIP); y += 52;
    u.btn(T(L"Zablokuj"), x, y, 167, 42, A_LOCK, 0, false, I_LOCK); u.btn(T(L"Wygląd paska"), x + 177, y, 167, 42, A_SETTINGS, 0, false, I_GEAR); return y + 42 + 14;
}
// ---------- glosnosc programow ----------
static Mix g_mx; static const size_t MIXA = 9, MIXO = 5; // kopia dla okienka: nie zmienia sie w trakcie przesuwania suwaka
static void mixTake() { std::lock_guard<std::mutex> l(g_mm); g_mx = g_mix; }
static void mixSend(const ws& key, int vol) { { std::lock_guard<std::mutex> l(g_mm); if (vol >= 0) for (auto& c : g_mixCmd) if (c.key == key && c.vol >= 0) { c.vol = vol; vol = -2; break; } if (vol != -2) g_mixCmd.push_back({ key, vol }); } SetEvent(g_sysEv); }
static double paintMix(UI& u) {
    G& q = u.q; double x = 14, y = 14, w = 344; u.round(I_LEFT, x, y, 32, A_BACK, 0, false); q.text(T(L"Głośność programów"), x + 40, y, w - 44, 32, q.fit(T(L"Głośność programów"), w - 46, 18, true), g_t.ink, true); y += 42;
    if (g_vol >= 0) { u.slider(volIcon(), x, y, w, A_VOL, g_vol, A_MUTE); y += 60; }
    if (g_mx.outs.size() > 1) { q.text(T(L"Odtwarzaj przez"), x + 4, y, w, 22, 13.5, g_t.dim, true); y += 26; for (size_t i = 0; i < g_mx.outs.size() && i < MIXO; i++) { auto& o = g_mx.outs[i]; u.btn(o.name, x, y, w, 38, A_OUT, (int)i, o.def, o.def ? I_CHECK : 0, 13.5); y += 44; } y += 6; }
    if (g_mx.apps.empty()) { u.tile(x, y, w, 56); q.text(T(L"Żaden program nie używa teraz dźwięku."), x + 14, y, w - 28, 56, q.fit(T(L"Żaden program nie używa teraz dźwięku."), w - 30, 14, false), g_t.dim, false, 1); return y + 56 + 14; }
    for (size_t i = 0; i < g_mx.apps.size() && i < MIXA; i++, y += 70) {
        auto& a = g_mx.apps[i]; bool sys = a.key == L"#sys"; u.tile(x, y, w, 64); ws nm = sys ? ws(T(L"Dźwięki systemu")) : exeName(a.exe); Bitmap* b = sys ? 0 : getIcon(a.exe, (int)(24 * g_pk + .5)); if (b) q.pix(b, x + 12, y + 6, 24); else q.icon(I_NOTE, x + 13, y + 8, 20, g_t.acc);
        q.text(nm, x + 44, y + 6, w - 58, 24, 13.5, g_t.ink, true); u.round(a.mut || !a.vol ? I_MUTE : a.vol < 50 ? I_VOL1 : I_VOL, x + 7, y + 30, 32, A_MIXM, (int)i, false);
        double sx = x + 52, sw = w - 52 - 54, v = a.mut ? 0 : a.vol; u.zone(sx - 8, y + 30, sw + 16, 32, A_MIXV, (int)i); u.focus(sx - 8, y + 31, sw + 16, 30, 10); q.rr(sx, y + 43, sw, 6, 3, g_t.hov); q.rr(sx, y + 43, max(6., sw * v / 100.), 6, 3, g_t.acc); q.rr(sx + sw * v / 100. - 8, y + 38, 16, 16, 8, g_t.acc); q.rr(sx + sw * v / 100. - 3.5, y + 42.5, 7, 7, 3.5, g_t.onAcc); q.text(std::to_wstring(a.vol), x + w - 48, y + 30, 34, 32, 14, a.mut ? g_t.dim : g_t.ink, true, 2);
    } return y + 8;
}
static ws gb(double v) { wchar_t b[32]; swprintf(b, 32, v < 100 ? L"%.1f" : L"%.0f", v); ws s = b; wchar_t d[4] = L"."; GetLocaleInfoEx(g_loc, LOCALE_SDECIMAL, d, 4); size_t p = s.find(L'.'); if (p != ws::npos) s.replace(p, 1, d); return s; }
static double paintHw(UI& u) {
    G& q = u.q; double x = 14, y = 14, w = 344; q.text(T(L"Stan sprzętu"), x + 4, y, w, 30, 18, g_t.ink, true); y += 38; auto row = [&](const ws& n, const ws& v, double p) { double h = p < 0 ? 44 : 58; u.tile(x, y, w, h); double vw = q.tw(v, 14); q.text(n, x + 14, y + 10, w - 36 - vw, 22, 14.5, g_t.ink, true); q.text(v, x + 14, y + 10, w - 28, 22, 14, g_t.dim, false, 2); if (p >= 0) u.bar(x + 14, y + 40, w - 28, p); y += h + 8; };
    row(T(L"Procesor"), std::to_wstring(g_cpu) + L"%", g_cpu / 100.); row(T(L"Pamięć"), gb(g_ramUsed) + L" / " + gb(g_ramAll) + L" GB", g_ram / 100.);
    if (!g_hw.ready) row(T(L"Dysk"), T(L"Sprawdzam..."), 0); else {
        if (g_hw.diskAll > 0) row(ws(T(L"Dysk")) + L" C:", gb(g_hw.diskAll - g_hw.diskFree) + L" / " + gb(g_hw.diskAll) + L" GB", 1 - g_hw.diskFree / g_hw.diskAll);
        ws st = g_hw.diskState == 0 ? T(L"Dobry") : g_hw.diskState == 1 ? T(L"Uwaga: zrób kopię danych") : g_hw.diskState == 2 ? T(L"Zły: zrób kopię danych") : L""; if (g_hw.diskHealth >= 0) st += (st.empty() ? L"" : L", ") + std::to_wstring(g_hw.diskHealth) + L"%"; row(T(L"Zdrowie dysku"), st.empty() ? T(L"Brak danych") : st, g_hw.diskHealth >= 0 ? g_hw.diskHealth / 100. : -1);
        if (g_hw.diskTemp > 0) row(T(L"Temperatura dysku"), std::to_wstring(g_hw.diskTemp) + L" °C", -1); }
    SYSTEM_POWER_STATUS p = {}; if (GetSystemPowerStatus(&p) && !(p.BatteryFlag & 128) && p.BatteryLifePercent <= 100) { row(T(L"Bateria"), std::to_wstring(p.BatteryLifePercent) + L"%", p.BatteryLifePercent / 100.); if (g_hw.batHealth >= 0) row(T(L"Kondycja baterii"), std::to_wstring(g_hw.batHealth) + L"%", g_hw.batHealth / 100.); }
    u.btn(T(L"Menedżer zadań"), x, y + 2, w, 42, A_TASKMGR, 0, false); return y + 44 + 14;
}
static double paintTray(UI& u) {
    auto v = trayRest(); int n = trayCols(v.size()); double c = TCELL;
    for (size_t i = 0; i < v.size(); i++) { double X = TPAD + i % n * c, Y = TPAD + i / n * c; auto& t = g_tray[v[i]]; bool hot = u.zone(X, Y, c, c, A_TRAY, v[i]); if (hot) u.q.rr(X + 1, Y + 1, c - 2, c - 2, 8, g_t.hov); u.focus(X + 1, Y + 1, c - 2, c - 2, 8); trayIcon(u.q, t, X + (c - TRAY) / 2, Y + (c - TRAY) / 2, TRAY, g_t.ink, g_t.dark); t.at = { (LONG)(g_px + X * g_pk), (LONG)(g_py + Y * g_pk), (LONG)(g_px + (X + c) * g_pk), (LONG)(g_py + (Y + c) * g_pk) }; }
    return 2 * TPAD + (max<size_t>(1, v.size()) + n - 1) / n * c;
}
static bool g_plJest; // czy Menedzer plikow by Paker jest zainstalowany; sprawdzane przy otwarciu ustawien
static double paintSet(UI& u) {
    G& q = u.q; double x = 20, y = 16, w = 520; if (Bitmap* b = resBmp(3)) q.img(b, x, y, 44); ws nm = APPNAME, by = L" by Paker"; size_t p = nm.find(by); ws a = p == ws::npos ? nm : nm.substr(0, p); double aw = q.tw(a, 19, true); q.text(a, x + 56, y, aw + 4, 26, 19, g_t.ink, true); q.text(L"by Paker", x + 62 + aw, y + 2, 90, 26, 14.5, g_t.dim); q.text(T(L"upiększy pasek zadań (wersja testowa)"), x + 56, y + 25, w - 110, 20, 13, g_t.dim); u.round("M6 6L18 18M18 6L6 18", x + w - 36, y + 3, 36, A_CLOSE, 0, false); y += 60;
    u.btn(T(L"Ustawienia programu"), x, y, 255, 42, A_TAB, 1, g_tab == 1); u.btn(T(L"Ustawienia"), x + 265, y, 255, 42, A_TAB, 0, g_tab == 0); y += 56; auto lab = [&](const wchar_t* s) { q.text(s, x + 2, y, w, 22, 14, g_t.dim, true); y += 26; };
    if (g_tab == 1) {
        lab(T(L"Motyw")); for (int i = 0; i < NSKIN; i++) { // probka: tlo, wzor i kolor motywu
            const double W = 80, H = 60; double X = x + i * 88; bool hot = u.zone(X, y, W, H, A_SKIN, i), on = g_s.skin == i; const Skin& s = SKIN[i]; COLORREF a = g_t.dark ? s.d1 : s.l1, b = g_t.dark ? s.d2 : s.l2, c = i ? (g_t.dark ? s.ad : s.al) : ACC[g_s.color];
            { GraphicsPath p; G::rpath(p, X, y, W, H, 12); LinearGradientBrush z(PointF((REAL)X - 1, 0), PointF((REAL)(X + W + 1), 0), Color(GetRValue(a), GetGValue(a), GetBValue(a)), Color(GetRValue(b), GetGValue(b), GetBValue(b))); q.g.FillPath(&z, &p); } GraphicsState st = q.g.Save(); q.g.TranslateTransform((REAL)X, 0); skinDeco(q, i, g_t.dark, 0, y, W, H, 12, W); q.g.Restore(st);
            Color k(GetRValue(c), GetGValue(c), GetBValue(c)); if (s.hero) heroPaint(q, X + W / 2, y + 39, 34, s.hero, Pose()); else for (int j = 0; j < 4; j++) q.rr(X + W / 2 - 10 + (j & 1) * 11, y + 11 + (j >> 1) * 11, 9, 9, 2.6, j == 3 ? g_t.ink : k);
            q.text(skinName(i), X + 4, y + 40, W - 8, 17, q.fit(skinName(i), W - 9, 12.5, true, 8), g_t.ink, true, 1); q.ring(X, y, W, H, 12, on ? k : hot ? g_t.dim : g_t.hov, on ? 2.6 : 1.2); u.focus(X, y, W, H, 12); } y += 72;
        lab(T(L"Styl")); const wchar_t* st[] = { T(L"Wyspy"), T(L"Listwa"), T(L"Bez tła"), T(L"Lekki") }; for (int i = 0; i < 4; i++) u.btn(st[i], x + i * 132.5, y, 122.5, 42, A_STYLE, i, g_s.style == i); y += 54;
        q.text(T(L"Kolor"), x + 267, y, 250, 22, 14, g_t.dim, true); lab(T(L"Położenie")); u.btn(T(L"Na dole"), x, y, 122.5, 42, A_POS, 0, !g_s.top); u.btn(T(L"Na górze"), x + 132.5, y, 122.5, 42, A_POS, 1, g_s.top != 0);
        for (int i = 0; i < (g_s.skin ? 6 : 5); i++) { double X = x + 268 + i * 43; bool hot = u.zone(X, y + 3, 36, 36, A_COLOR, i), on = i == 5 ? g_s.own : g_s.color == i && !(g_s.skin && g_s.own); COLORREF c = i < 5 ? ACC[i] : g_t.dark ? SKIN[g_s.skin].ad : SKIN[g_s.skin].al; q.rr(X, y + 3, 36, 36, 18, Color(GetRValue(c), GetGValue(c), GetBValue(c))); if (on) q.icon(I_CHECK, X + 7, y + 10, 22, g_t.onAcc, false, 3); if (hot || on) q.ring(X - 3, y, 42, 42, 21, g_t.ink, 2); u.focus(X - 2, y + 1, 40, 40, 20); } y += 54; // szosty kolor: wlasny kolor motywu
        lab(T(L"Na pasku")); struct { int b; const wchar_t* n; } sh[] = { { W_CAP, T(L"Kapsuła") }, { W_WEA, T(L"Pogoda") }, { W_HW, T(L"Sprzęt") }, { W_TRAY, T(L"Ikony") }, { W_DATE, T(L"Data") } }; for (int i = 0; i < 5; i++) u.btn(sh[i].n, x + i * 106, y, 96, 42, A_SHOW, sh[i].b, has(sh[i].b), 0, 13.5); y += 54;
        lab(T(L"Postać na pasku")); const wchar_t* pn[] = { T(L"Bez postaci"), T(L"Wróżka"), L"Paker" }; for (int i = 0; i < 3; i++) { double X = x + i * 176.6; u.btn(pn[i], X, y, 166.6, 42, A_HERO, i, g_s.hero == i); if (i) heroPaint(q, X + 24, y + 40, 38, i, Pose()); } y += 54;
        u.btn(T(L"Uruchamiaj z Windows"), x, y, 255, 42, A_AUTO, 0, autostart(), autostart() ? I_CHECK : 0); u.btn(T(L"Wróć do paska Windows"), x + 265, y, 255, 42, A_EXIT, 0, false); y += 52; q.text(T(L"Prawy przycisk na pasku otwiera menu. Po zamknięciu programu od razu wraca pasek Windows."), x + 2, y, w, 20, q.fit(T(L"Prawy przycisk na pasku otwiera menu. Po zamknięciu programu od razu wraca pasek Windows."), w - 4, 13, false), g_t.dim); y += 32;
    } else {
        lab(T(L"Tryb")); const wchar_t* th[] = { T(L"System"), T(L"Jasny"), T(L"Ciemny") }; const char* ti[] = { I_HALF, I_SUN, I_MOON }; for (int i = 0; i < 3; i++) u.btn(th[i], x + i * 176.6, y, 166.6, 42, A_THEME, i, g_s.theme == i, ti[i]); y += 54; lab(T(L"Język"));
        for (int i = 0; i <= NLANG; i++) { double X = x + i % 3 * 176.6, Y = y + i / 3 * 50, W = 166.6; bool on = g_s.lang == i, hot = u.zone(X, Y, W, 42, A_LANG, i); q.rr(X, Y, W, 42, 12, on ? g_t.acc : g_t.tile); if (!on && g_s.style == ST_LITE) q.ring(X, Y, W, 42, 12, g_t.line); if (hot) q.rr(X, Y, W, 42, 12, on ? argb(36, 255, 255, 255) : g_t.hov); u.focus(X, Y, W, 42, 12); Color c = on ? g_t.onAcc : g_t.ink; if (i) { if (Bitmap* b = resBmp(2)) q.g.DrawImage(b, RectF((REAL)X + 11, (REAL)Y + 10, 22, 22), (REAL)(i - 1) * 64, 0, 64, 64, UnitPixel); } else q.icon(I_GLOBE, X + 11, Y + 10, 22, c); ws s = i ? LNAME[i - 1] : T(L"Język systemu"); q.text(s, X + 42, Y, W - 48, 42, q.fit(s, W - 50, 14, true), c, true); } y += 254; u.btn(T(L"Podgląd okien (Alt+Tab)"), x, y, 255, 42, A_ALTTAB, 0, g_s.alttab != 0, g_s.alttab ? I_CHECK : 0); u.btn(T(L"Jak to działa"), x + 265, y, 255, 42, A_HELP, 0, false, I_HELP); y += 52; { bool on = moduly::wlaczony(moduly::MENU); u.btn(T(L"Menu Start by Paker"), x, y, 255, 42, A_MENU, 0, on, on ? I_CHECK : 0); } u.btn(T(L"Historia schowka (Win+V)"), x + 265, y, 255, 42, A_CLSET, 0, g_s.clip != 0, g_s.clip ? I_CHECK : 0); { int n = 0; auto add = [&](const wchar_t* s, int a, int on) { if (n % 2 == 0) y += 52; u.btn(s, x + n++ % 2 * 265, y, 255, 42, a, 0, on != 0, on ? I_CHECK : 0); }; if (win11()) add(T(L"Okna w kolorze paska"), A_OKNA, g_s.okna); if (g_plJest) add(T(L"Menedżer plików (Win+E)"), A_PLIKI, g_s.pliki); if (g_monN > 1) add(T(L"Pasek na wszystkich ekranach"), A_MULTI, g_s.multi); } y += 56;
    }
    u.btn(T(L"OK"), x + w - 150, y, 150, 42, A_OK, 0, true); u.btn(L"pakersoft.com", x, y, 170, 42, A_SITE, 0, false, I_GLOBE); y += 56; double H = 54; q.rr(0, y, 560, H, 0, g_t.hov); // dolny pasek jak w kazdym programie Paker
    if (!g_ad.ad.id.empty()) { ws t = g_ad.ad.title[g_lang], z = T(L"Zobacz na PakerSoft.com"); double bw = min(230., q.tw(z, 13, true) + 28); if (g_ad.pic) q.img(g_ad.pic, x, y + 9, 36); q.text(t, x + 46, y, w - bw - 110, H, q.fit(t, w - bw - 112, 14, true), g_t.ink, true); u.btn(z, x + w - bw - 50, y + 9, bw, 36, A_AD, 0, true, 0, 13); } else q.text(L"PakerSoft.com", x, y, 300, H, 14, g_t.dim, true);
    u.round(I_MAIL, x + w - 36, y + 9, 36, A_MAIL, 0, false); return y + H;
}
static double paintPanel(G& q) { g_z.clear(); UI u(q); return g_panel == P_DAY ? paintDay(u) : g_panel == P_QUICK ? paintQuick(u) : g_panel == P_HW ? paintHw(u) : g_panel == P_TRAY ? paintTray(u) : g_panel == P_CLIP ? paintClip(u) : g_panel == P_MIX ? paintMix(u) : paintSet(u); }
static void snapBack(RECT r) { // szklo: obraz spod panelu pobrany raz przed otwarciem i mocno zmiekczony; zostaje tylko w pamieci
    delete g_back; g_back = 0; int w = r.right - r.left, h = r.bottom - r.top; if (w <= 0 || h <= 0) return;
    const int Z = 6; int sw = max(1, w / Z), sh = max(1, h / Z); HDC sc = GetDC(0), dc = CreateCompatibleDC(sc); BITMAPINFO bi = {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), sw, -sh, 1, 32, BI_RGB }; void* bits = 0; HBITMAP b = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0);
    if (b) {
        HGDIOBJ o = SelectObject(dc, b); SetStretchBltMode(dc, HALFTONE); SetBrushOrgEx(dc, 0, 0, 0); StretchBlt(dc, 0, 0, sw, sh, sc, r.left, r.top, w, h, SRCCOPY); GdiFlush(); DWORD* p = (DWORD*)bits; std::vector<DWORD> t(sw * sh); const int R = 4;
        for (int pass = 0; pass < 2; pass++) { auto box = [&](const DWORD* s, DWORD* d, int n, int st) { int a[3] = {}, c = 0; for (int i = -R; i < n; i++) { if (i + R < n) { DWORD v = s[(i + R) * st]; for (int k = 0; k < 3; k++) a[k] += v >> k * 8 & 255; c++; } if (i - R - 1 >= 0) { DWORD v = s[(i - R - 1) * st]; for (int k = 0; k < 3; k++) a[k] -= v >> k * 8 & 255; c--; } if (i >= 0) d[i * st] = 0xFF000000u | (DWORD)(a[2] / c) << 16 | (DWORD)(a[1] / c) << 8 | (DWORD)(a[0] / c); } }; for (int y = 0; y < sh; y++) box(p + y * sw, &t[y * sw], sw, 1); for (int x = 0; x < sw; x++) box(&t[x], p + x, sh, sw); }
        Bitmap s(sw, sh, sw * 4, PixelFormat32bppRGB, (BYTE*)bits); g_back = new Bitmap(w, h, PixelFormat32bppRGB); Graphics g(g_back); g.SetInterpolationMode(InterpolationModeHighQualityBilinear); ImageAttributes at; at.SetWrapMode(WrapModeTileFlipXY); g.DrawImage(&s, RectF(0, 0, (REAL)w, (REAL)h), 0, 0, (REAL)sw, (REAL)sh, UnitPixel, &at); SelectObject(dc, o); DeleteObject(b);
    } DeleteDC(dc); ReleaseDC(0, sc); g_backAt = r;
}
// Rozmiar: za rog dalszy od paska; przeciwny rog stoi w miejscu, a zawartosc skaluje sie razem z okienkiem
static int gripAt(double x, double y) { if (g_panel == P_TRAY || !g_panel) return 0; const double z = 26; if (g_s.top ? y < g_ph - z : y > z) return 0; return x < z ? 1 : x > panelW() - z ? 2 : 0; }
static void gripMarks(G& q, double W, double H) { Pen p(argb(150, g_t.dim.GetR(), g_t.dim.GetG(), g_t.dim.GetB()), 2); p.SetStartCap(LineCapRound); p.SetEndCap(LineCapRound); const REAL d = 34, i = 6; REAL y = (REAL)(g_s.top ? H - i - d : i); q.g.DrawArc(&p, i, y, d, d, g_s.top ? 115.f : 205.f, 40); q.g.DrawArc(&p, (REAL)(W - i - d), y, d, d, g_s.top ? 25.f : 295.f, 40); }
static int panScale(double v) { return (int)(max((double)PANMIN, min((double)PANMAX, min(v, g_pfit / g_k * 1000))) + .5); }
static void panelDraw(bool fresh = false) {
    if (!g_panel) return;
    Na na(g_panBar); double W = panelW(), H = 0; { Bitmap t(4, 4, PixelFormat32bppPARGB); Graphics g(&t); Layer::prep(g, 1); G q(g); H = paintPanel(q); }
    int m = (int)(10 * g_k), aw = g_work.right - g_work.left - 2 * m, ah = g_work.bottom - g_work.top - 2 * m; g_pfit = min(aw / W, ah / H); g_pk = min(g_k * g_s.pan[g_panel] / 1000., g_pfit); g_ph = H; int w = (int)ceil(W * g_pk), h = (int)ceil(H * g_pk);
    if (fresh || g_panel != P_SET) { g_px = max((int)g_work.left + m, min((int)g_work.right - m - w, g_ax - w / 2)); g_py = g_s.top ? g_work.top + m : g_work.bottom - m - h; }
    bool lite = g_s.style == ST_LITE || highContrast(); if (fresh && !lite) snapBack({ g_work.left, g_work.top, g_work.right, g_work.bottom }); if (!g_pan.size(w, h)) return;
    g_pan.draw(g_pk, [&](G& q) {
        double rad = g_panel == P_TRAY ? 13 : 24; GraphicsPath p; G::rpath(p, 0, 0, W, H, rad); if (g_back && !lite) { TextureBrush b(g_back, WrapModeClamp); b.TranslateTransform((REAL)((g_backAt.left - g_px) / g_pk), (REAL)((g_backAt.top - g_py) / g_pk)); b.ScaleTransform((REAL)(1 / g_pk), (REAL)(1 / g_pk)); SolidBrush z(g_t.solid); q.g.FillPath(&z, &p); q.g.FillPath(&b, &p); Color c = g_t.glass; SolidBrush t(argb(g_t.dark ? 175 : 192, c.GetR(), c.GetG(), c.GetB())); q.g.FillPath(&t, &p); } else { SolidBrush b(g_t.solid); q.g.FillPath(&b, &p); }
        q.g.SetClip(&p); paintPanel(q); q.g.ResetClip(); if (g_panel != P_TRAY) gripMarks(q, W, H); q.ring(0, 0, W, H, rad, lite ? argb(70, 110, 120, 140) : g_t.line, 1.2);
    });
    int dy = (g_s.top ? -1 : 1) * g_anim * (int)(2 * g_k); g_pan.show(g_px, g_py + dy, 255 - g_anim * 40);
}
// Notatka: zwykle pole edycji Windows (zaznaczanie, wklejanie, cofanie, wszystkie jezyki) w osobnym okienku nad panelem dnia
static WNDPROC g_editOld; static HBRUSH g_noteBr;
static void noteSave() {
    if (!g_noteE) return;
    int n = GetWindowTextLengthW(g_noteE); ws s(n + 1, 0); GetWindowTextW(g_noteE, &s[0], n + 1); s.resize(n); if (s == g_noteTxt) return; if (writeFile(dataDir() + L"\\notatka.txt", u8(s))) g_noteTxt = s;
}
static void noteClose() { if (!g_noteW) return; noteSave(); HWND h = g_noteW; g_noteW = g_noteE = 0; DestroyWindow(h); }
static LRESULT CALLBACK editProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_KEYDOWN && w == VK_ESCAPE) { PostMessageW(GetParent(h), WM_CLOSE, 0, 0); return 0; } if (m == WM_CHAR && (w == VK_ESCAPE || w == 1)) return 0;
    if (m == WM_KEYDOWN && w == 'A' && GetKeyState(VK_CONTROL) < 0 && GetKeyState(VK_MENU) >= 0) { SendMessageW(h, EM_SETSEL, 0, -1); return 0; }
    if (m == WM_MOUSEWHEEL) { SendMessageW(h, EM_LINESCROLL, 0, GET_WHEEL_DELTA_WPARAM(w) > 0 ? -2 : 2); return 0; } return CallWindowProcW(g_editOld, h, m, w, l);
}
static void panelClose();
static LRESULT CALLBACK noteProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    Na na(g_panBar);
    switch (m) {
    case WM_ACTIVATE: if (LOWORD(w) != WA_INACTIVE) { if (g_noteE) SetFocus(g_noteE); } else if (h == g_noteW) { noteSave(); PostMessageW(h, WM_APP, (HWND)l != g_pan.h, 0); } return 0;
    case WM_APP: if (h == g_noteW) { noteClose(); if (w) panelClose(); else panelDraw(); } return 0;
    case WM_CLOSE: if (h == g_noteW) { SetForegroundWindow(g_pan.h); } return 0; // utrata pierwszenstwa zapisuje i zamyka
    case WM_COMMAND: if (HIWORD(w) == EN_CHANGE) SetTimer(h, 1, 800, 0); return 0; case WM_TIMER: KillTimer(h, 1); noteSave(); return 0;
    case WM_CTLCOLOREDIT: { Color c = g_t.ink, b = g_t.solid; SetTextColor((HDC)w, RGB(c.GetR(), c.GetG(), c.GetB())); SetBkColor((HDC)w, RGB(b.GetR(), b.GetG(), b.GetB())); return (LRESULT)g_noteBr; }
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: { PAINTSTRUCT p; HDC dc = BeginPaint(h, &p); { RECT r; GetClientRect(h, &r); Graphics g(dc); g.Clear(g_t.solid); Layer::prep(g, g_pk); g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit); G q(g); double W = r.right / g_pk, H = r.bottom / g_pk; q.icon(I_PEN, 14, 12, 18, g_t.acc); q.text(T(L"Notatka"), 40, 10, W / 2 - 40, 22, 14.5, g_t.ink, true); q.text(T(L"Zapisuje się sama"), W / 2, 10, W / 2 - 16, 22, 12.5, g_t.dim, false, 2); q.ring(0, 0, W, H, 14, g_t.acc, 1.6); } EndPaint(h, &p); return 0; }
    } return DefWindowProcW(h, m, w, l);
}
static void noteOpen(const Zone& z) {
    if (g_noteW) return;
    const double W = 612, H = 236; int w = (int)(W * g_pk), h = (int)(H * g_pk), x = g_px + (int)(z.x * g_pk), y = g_py + (int)((z.y + z.h - H) * g_pk); if (g_noteBr) DeleteObject(g_noteBr);
    Color b = g_t.solid; g_noteBr = CreateSolidBrush(RGB(b.GetR(), b.GetG(), b.GetB())); HWND n = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, L"PakerTaskbarNote", T(L"Notatka"), WS_POPUP | WS_CLIPCHILDREN, x, y, w, h, g_pan.h, 0, g_inst, 0); if (!n) return;
    int r = (int)(28 * g_pk); SetWindowRgn(n, CreateRoundRectRgn(0, 0, w + 1, h + 1, r, r), FALSE);
    HWND e = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN, (int)(16 * g_pk), (int)(40 * g_pk), w - (int)(30 * g_pk), h - (int)(52 * g_pk), n, 0, g_inst, 0); if (!e) { DestroyWindow(n); return; }
    static HFONT f = 0; if (f) DeleteObject(f); f = CreateFontW(-(int)(15 * g_pk + .5), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, g_lang == 13 ? L"Microsoft YaHei UI" : L"Segoe UI"); SendMessageW(e, WM_SETFONT, (WPARAM)f, 0); SendMessageW(e, EM_SETLIMITTEXT, 20000, 0);
    SetWindowTextW(e, noteText().c_str()); g_editOld = (WNDPROC)SetWindowLongPtrW(e, GWLP_WNDPROC, (LONG_PTR)editProc); int c = GetWindowTextLengthW(e); SendMessageW(e, EM_SETSEL, c, c); SendMessageW(e, EM_SCROLLCARET, 0, 0); g_noteW = n; g_noteE = e; ShowWindow(n, SW_SHOW); SetForegroundWindow(n); SetFocus(e);
}
static void panelClose() { if (!g_panel) return; noteClose(); g_closedAt = GetTickCount64(); g_closedP = g_panel; g_panel = 0; g_panelOpen = g_mixOn = false; g_city = false; ShowWindow(g_pan.h, SW_HIDE); delete g_back; g_back = 0; barDraw(); }
static void panelOpen(int p, int cx) {
    if (!g_panel && g_closedP == p && GetTickCount64() - g_closedAt < 250) return; // klikniecie w ten sam element zamyka
    if (g_panel == p && g_panBar == g_cur) { panelClose(); return; }
    tipHide(); if (g_panel) panelClose();
    setTheme(); g_panel = p; g_panBar = g_cur; g_ax = cx; g_zhot = g_zfoc = g_zdrag = -1; g_keys = g_city = false; g_month = 0; g_panelOpen = true; g_anim = g_s.style == ST_LITE ? 0 : 5; if (p == P_HW) loadHw(); if (p == P_DAY && weaOn()) { static ULONGLONG at = 0; if (GetTickCount64() - at > 600000 || g_wea.st != 1) { at = GetTickCount64(); loadWeather(false); } }
    if (p == P_MIX) { g_mixOn = true; mixTake(); }
    if (p == P_SET) { g_tab = 1; g_plJest = !plExe().empty(); loadAd(); }
    SetEvent(g_sysEv); panelDraw(true); SetWindowPos(g_pan.h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW); SetForegroundWindow(g_pan.h); SetWindowTextW(g_pan.h, p == P_DAY ? T(L"Twój dzień") : p == P_QUICK ? T(L"Szybkie ustawienia") : p == P_HW ? T(L"Stan sprzętu") : p == P_TRAY ? T(L"Ikony programów") : p == P_CLIP ? T(L"Historia schowka") : p == P_MIX ? T(L"Głośność programów") : APPNAME); if (g_anim) SetTimer(g_pan.h, 1, 15, 0); barDraw();
}
static int anchorOf(int t) { for (auto& i : g_it) if (i.t == t) return (int)(g_mon.left + (i.x + i.w / 2) * g_k); return (g_mon.left + g_mon.right) / 2; }
static int g_clFoc;
static void clFocus() { // po skrocie Windows czesto zostawia klawiature w poprzednim programie, wiec ponawiamy, az okienko ja dostanie
    HWND f = GetForegroundWindow(), h = g_pan.h; if (g_panel != P_CLIP || f == h || --g_clFoc < 0) { KillTimer(g_main, 8); return; }
    INPUT i = {}; i.type = INPUT_MOUSE; SendInput(1, &i, sizeof i); if (SetForegroundWindow(h) && GetForegroundWindow() == h) return;
    SwitchToThisWindow(h, TRUE); if (GetForegroundWindow() == h || g_clFoc > 20 || !f || IsHungAppWindow(f)) return;
    DWORD a = GetCurrentThreadId(), b = GetWindowThreadProcessId(f, 0); if (b && b != a && AttachThreadInput(a, b, TRUE)) { SetForegroundWindow(h); AttachThreadInput(a, b, FALSE); }
}
static void clBack() { HWND t = g_clTo; panelClose(); if (clTarget(t)) SetForegroundWindow(t); } // Esc i drugie Win+V: klawiatura wraca do okna, w ktorym ktos pisal
static void clOpen() { // okno, do ktorego potem wklejamy: to na wierzchu, a gdy wchodzimy z naszego menu, ostatnio uzywane
    if (g_panel == P_CLIP) { clBack(); return; }
    HWND f = GetForegroundWindow(); g_clTo = clTarget(f) ? f : clTarget(g_lastFg) ? g_lastFg : 0; g_clTop = 0; g_clSel = (int)clPins(); clShow();
    panelOpen(P_CLIP, anchorOf(B_QUICK)); if (g_panel == P_CLIP) { g_clFoc = 25; SetTimer(g_main, 8, 30, 0); clFocus(); }
}
static void openSettings() { if (g_panel == P_SET) { SetForegroundWindow(g_pan.h); return; } panelOpen(P_SET, (g_mon.left + g_mon.right) / 2); }
static void restyle() { setTheme(); menuTheme(); place(); panelDraw(true); }
static void tmTick() { // raz na sekunde
    if (g_ringUntil && GetTickCount64() > g_ringUntil) { g_ringUntil = 0; PlaySoundW(0, 0, 0); }
    if (g_s.tmEnd && epoch() >= g_s.tmEnd) {
        bool late = epoch() - g_s.tmEnd > 600; g_s.tmEnd = 0; g_s.tmLeft = 0; saveCfg(); if (late) { barDraw(); return; } // komputer byl dlugo wylaczony: juz nie dzwonimy
        g_ring = true; g_ringUntil = GetTickCount64() + 20000; if (!PlaySoundW((known(FOLDERID_Windows) + L"\\Media\\Alarm01.wav").c_str(), 0, SND_FILENAME | SND_ASYNC | SND_LOOP | SND_NODEFAULT)) MessageBeep(MB_ICONWARNING);
        barDraw(); if (g_s.hero) heroPlay(2);
    } else if (!g_s.tmEnd) { static bool was; if (was != g_ring && g_panel == P_DAY) panelDraw(); was = g_ring; return; }
    if (g_panel == P_DAY && !g_city) panelDraw();
}
static bool skinSet(int s) { // motyw Wrozki i Pakera przynosi swoja postac; po powrocie do innego motywu wraca poprzedni wybor. true: postac sie zmienila
    int was = g_s.hero, a = SKIN[g_s.skin].hero, b = SKIN[s].hero; if (s == g_s.skin) return false;
    if (b) { if (!a) g_s.heroWas = g_s.hero; g_s.hero = b; } else if (a && g_s.hero == a) g_s.hero = g_s.heroWas;
    g_s.skin = s; g_s.own = 1; return g_s.hero && g_s.hero != was;
}
static void wspolneWez() { auto w = moduly::wspolne(); g_s.theme = w.tryb; g_s.lang = w.jezyk; g_lang = g_s.lang ? g_s.lang - 1 : sysLang(); skinSet(w.motyw); g_s.color = w.kolor; g_s.own = w.wlasny; }
static void wspolneDaj() { moduly::Wspolne w; w.tryb = g_s.theme; w.jezyk = g_s.lang; w.motyw = g_s.skin; w.kolor = g_s.color; w.wlasny = g_s.own; moduly::oglos(moduly::PASEK, w); }
static void swSetup();
static void act(const Zone& z) {
    auto cmd = [](const wchar_t* c) { panelClose(); run(c); };
    switch (z.act) {
    case A_CLOSE: case A_OK: panelClose(); break; case A_BELL: panelClose(); sendKeys({ VK_LWIN, (WORD)(win11() ? 'N' : 'A') }); break; case A_PLAY: g_mediaCmd = 1; SetEvent(g_sysEv); break; case A_NEXT: g_mediaCmd = 2; SetEvent(g_sysEv); break; case A_PREV: g_mediaCmd = 3; SetEvent(g_sysEv); break;
    case A_CITY: if (!g_city) { g_city = true; g_buf = g_s.city; } break; case A_MON: g_month += z.arg; break; case A_WIFI: cmd(g_net == 1 ? L"ms-settings:network-status" : L"ms-availablenetworks:"); break; case A_BT: cmd(L"ms-settings:bluetooth"); break; case A_NIGHT: cmd(L"ms-settings:nightlight"); break; case A_SHOT: panelClose(); run(L"ms-screenclip:"); break; case A_WINSET: cmd(L"ms-settings:"); break;
    case A_DARK: { bool d = !sysDark(); regSet(PERS, L"AppsUseLightTheme", !d); regSet(PERS, L"SystemUsesLightTheme", !d); SendNotifyMessageW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)L"ImmersiveColorSet"); setTheme(); menuTheme(); barDraw(); break; }
    case A_MUTE: g_volFlip++; SetEvent(g_sysEv); break; case A_LOCK: panelClose(); LockWorkStation(); break; case A_SETTINGS: panelClose(); openSettings(); return; case A_TASKMGR: cmd(L"taskmgr.exe"); break;
    case A_TAB: g_tab = z.arg; break; case A_STYLE: g_s.style = z.arg; saveCfg(); restyle(); return; case A_POS: g_s.top = z.arg; saveCfg(); restyle(); return; case A_COLOR: g_s.own = z.arg == 5; if (z.arg < 5) g_s.color = z.arg; saveCfg(); wspolneDaj(); setTheme(); barDraw(); break; case A_SKIN: { bool h = skinSet(z.arg); saveCfg(); wspolneDaj(); setTheme(); barDraw(); if (h) heroPlay(2); break; } case A_SHOW: g_s.show ^= z.arg; saveCfg(); barDraw(); if (z.arg == W_WEA && has(W_WEA)) loadWeather(false); break;
    case A_HERO: g_s.hero = z.arg; saveCfg(); barDraw(); if (z.arg) heroPlay(2); break; case A_AUTO: setAutostart(!autostart()); break; case A_EXIT: panelClose(); DestroyWindow(g_main); return; case A_THEME: g_s.theme = z.arg; saveCfg(); wspolneDaj(); setTheme(); menuTheme(); barDraw(); break; case A_LANG: g_s.lang = z.arg; g_lang = z.arg ? z.arg - 1 : sysLang(); saveCfg(); wspolneDaj(); SetWindowTextW(g_pan.h, APPNAME); barsEach([] { SetWindowTextW(g_bar.h, APPNAME); }); barDraw(); break;
    case A_AD: if (!g_ad.ad.id.empty()) run(L"https://pakersoft.com/?app=" + u16(g_ad.ad.id)); break; case A_SITE: run(L"https://pakersoft.com/?app=start-menu"); break; case A_MAIL: run(ws(L"https://pakersoft.com/feedback/index.html#app=taskbar&version=" VER L"&platform=Windows&lang=") + (g_lang == L_PL ? L"pl" : L"en")); break;
    case A_MENU: moduly::przelacz(moduly::MENU); break; case A_NOTE: noteOpen(z); break; case A_TLESS: case A_TMORE: g_s.tmLen = tmStep(g_s.tmLen, z.act == A_TMORE ? 1 : -1); saveCfg(); break; case A_TSTART: tmStart(); barDraw(); break; case A_TPAUSE: tmPause(); barDraw(); break; case A_TSTOP: tmStop(); barDraw(); break; case A_HELP: run(L"https://pakersoft.com/pomoc/?app=start-menu&g=4&lang=" + u16(LCODE[g_lang]) + (g_t.dark ? L"&theme=dark" : L"&theme=light")); break; case A_ALTTAB: g_s.alttab = !g_s.alttab; saveCfg(); swSetup(); break; case A_HWOPEN: panelOpen(P_HW, anchorOf(B_HW)); return;
    case A_OKNA: g_s.okna = !g_s.okna; saveCfg(); break; case A_PLIKI: g_s.pliki = !g_s.pliki; saveCfg(); swSetup(); break; case A_MULTI: g_s.multi = !g_s.multi; saveCfg(); hideTaskbar(); place(); break; case A_CLIP: clOpen(); return; case A_CLSET: g_s.clip = !g_s.clip; saveCfg(); clSetup(); swSetup(); break; case A_CLPICK: clPick(z.arg, GetKeyState(VK_SHIFT) < 0); return; case A_CLPIN: clPin(z.arg); break; case A_CLDEL: clDel(z.arg); break; case A_CLCLEAR: clClear(); break;
    case A_MIX: panelOpen(P_MIX, anchorOf(B_QUICK)); return; case A_BACK: panelOpen(P_QUICK, anchorOf(B_QUICK)); return;
    case A_MIXM: if (z.arg < (int)g_mx.apps.size()) { auto& a = g_mx.apps[z.arg]; a.mut = !a.mut; mixSend(a.key, -1); } break;
    case A_OUT: if (z.arg < (int)g_mx.outs.size()) { for (auto& o : g_mx.outs) o.def = &o == &g_mx.outs[z.arg]; { std::lock_guard<std::mutex> l(g_mm); g_outCmd = g_mx.outs[z.arg].id; } SetEvent(g_sysEv); } break;
    } kolSync(); panelDraw();
}
static void cityDone() { g_city = false; while (!g_buf.empty() && g_buf.back() == ' ') g_buf.pop_back(); if (g_buf != g_s.city || g_wea.st != 1) { g_s.city = g_buf; g_s.locAuto = g_buf.empty(); g_s.lat.clear(); g_s.lon.clear(); g_wea.st = 0; saveCfg(); loadWeather(true); } panelDraw(); barDraw(); }
static int zoneAt(double x, double y) { for (size_t i = g_z.size(); i--;) if (x >= g_z[i].x && x < g_z[i].x + g_z[i].w && y >= g_z[i].y && y < g_z[i].y + g_z[i].h) return (int)i; return -1; }
static bool isSlider(int a) { return a == A_VOL || a == A_BRI || a == A_MIXV; }
static void slide(const Zone& z, double x) { int v = (int)((x - z.x - 8) * 100 / (z.w - 16) + .5); v = max(0, min(100, v)); if (z.act == A_VOL) { g_vol = v; g_mut = 0; g_volSet = v; } else if (z.act == A_MIXV) { if (z.arg < (int)g_mx.apps.size()) { auto& a = g_mx.apps[z.arg]; a.vol = v; if (v) a.mut = false; mixSend(a.key, v); } } else { g_bri = v; g_briSet = v; } SetEvent(g_sysEv); panelDraw(); barMaybe(); }
static LRESULT CALLBACK panProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    Na na(g_panBar);
    double x = GET_X_LPARAM(l) / g_pk, y = GET_Y_LPARAM(l) / g_pk; static POINT mv; static bool moving; static int rs; static POINT fix; static double r0, s0; static ULONGLONG rsAt; auto dist = [&] { POINT p; GetCursorPos(&p); return max(20., hypot(p.x - fix.x, p.y - fix.y)); };
    auto rescale = [&](int v) { g_s.pan[g_panel] = v; int nw = (int)ceil(panelW() * g_k * v / 1000), nh = (int)ceil(g_ph * g_k * v / 1000), px = rs == 1 ? fix.x - nw : fix.x; g_ax = px + nw / 2; if (g_panel == P_SET) { g_px = px; g_py = g_s.top ? fix.y : fix.y - nh; } panelDraw(); };
    switch (m) {
    case WM_TIMER: if (g_anim > 0) { g_anim--; int dy = (g_s.top ? -1 : 1) * g_anim * (int)(2 * g_k); g_pan.show(g_px, g_py + dy, 255 - g_anim * 40); } if (g_anim <= 0) KillTimer(h, 1); return 0;
    case WM_ACTIVATE: if (LOWORD(w) == WA_INACTIVE && g_panel && g_panel != P_SET && !(g_noteW && (HWND)l == g_noteW)) panelClose(); return 0;
    case WM_MOUSEMOVE: { if (rs && g_panel) { rescale(panScale(s0 * dist() / r0)); return 0; } if (moving) { POINT p; GetCursorPos(&p); g_px += p.x - mv.x; g_py += p.y - mv.y; mv = p; g_pan.show(g_px, g_py); return 0; } if (g_zdrag >= 0 && g_zdrag < (int)g_z.size()) { slide(g_z[g_zdrag], x); return 0; } TRACKMOUSEEVENT t = { sizeof t, TME_LEAVE, h, 0 }; TrackMouseEvent(&t); int i = gripAt(x, y) ? -1 : zoneAt(x, y); if (i != g_zhot) { g_zhot = i; g_keys = false; panelDraw(); } return 0; }
    case WM_MOUSELEAVE: if (g_zhot >= 0) { g_zhot = -1; panelDraw(); } return 0; case WM_SETCURSOR: { POINT p; GetCursorPos(&p); int g = rs ? rs : gripAt((p.x - g_px) / g_pk, (p.y - g_py) / g_pk); if (g) { SetCursor(LoadCursorW(0, (g == 1) != (g_s.top != 0) ? IDC_SIZENWSE : IDC_SIZENESW)); return TRUE; } } SetCursor(LoadCursorW(0, g_zhot >= 0 ? IDC_HAND : IDC_ARROW)); return TRUE;
    case WM_LBUTTONDOWN: { if (int g = gripAt(x, y)) { // podwojne klikniecie rogu przywraca zwykla wielkosc
            if (g_city) cityDone();
            fix = { g == 1 ? g_px + g_pan.w : g_px, g_s.top ? g_py : g_py + g_pan.ht }; g_down = -1; rs = g; ULONGLONG t = GetTickCount64(); if (t - rsAt < GetDoubleClickTime()) { rsAt = 0; rescale(panScale(1000)); rs = 0; saveCfg(); return 0; } rsAt = t; r0 = dist(); s0 = g_pk / g_k * 1000; g_anim = 0; KillTimer(h, 1); SetCapture(h); return 0; }
        int i = zoneAt(x, y); if (g_city && (i < 0 || g_z[i].act != A_CITY)) { cityDone(); return 0; } if (i >= 0 && isSlider(g_z[i].act)) { g_zdrag = i; SetCapture(h); slide(g_z[i], x); } else if (i < 0 && g_panel == P_SET) { moving = true; GetCursorPos(&mv); SetCapture(h); } g_down = i; return 0; }
    case WM_LBUTTONUP: { if (rs) { rs = 0; ReleaseCapture(); saveCfg(); return 0; } if (moving) { moving = false; ReleaseCapture(); return 0; } if (g_zdrag >= 0) { g_zdrag = -1; ReleaseCapture(); return 0; } int i = zoneAt(x, y); if (i >= 0 && i == g_down) { Zone z = g_z[i]; if (z.act == A_TRAY) { if (z.arg < (int)g_tray.size()) { TIcon t = g_tray[z.arg]; POINT p; GetCursorPos(&p); panelClose(); trayClick(t, WM_LBUTTONDOWN, WM_LBUTTONUP, p); } } else act(z); } g_down = -1; return 0; }
    case WM_RBUTTONUP: { int i = zoneAt(x, y); if (i >= 0 && g_z[i].act == A_TRAY && g_z[i].arg < (int)g_tray.size()) { TIcon t = g_tray[g_z[i].arg]; POINT p; GetCursorPos(&p); panelClose(); trayClick(t, WM_RBUTTONDOWN, WM_RBUTTONUP, p); } return 0; }
    case WM_CAPTURECHANGED: rs = 0; moving = false; g_zdrag = -1; return 0; case WM_MOUSEWHEEL: if (g_panel == P_QUICK || g_panel == P_MIX) { g_volAdd += GET_WHEEL_DELTA_WPARAM(w) / WHEEL_DELTA * 2; SetEvent(g_sysEv); } else if (g_panel == P_DAY) { g_month += GET_WHEEL_DELTA_WPARAM(w) > 0 ? -1 : 1; panelDraw(); } else if (g_panel == P_CLIP) { g_clTop += GET_WHEEL_DELTA_WPARAM(w) > 0 ? -1 : 1; clClamp(); panelDraw(); } return 0;
    case WM_CHAR: if (g_city) { if (w == VK_BACK) { if (!g_buf.empty()) g_buf.pop_back(); } else if (w >= 32 && g_buf.size() < 60) g_buf += (wchar_t)w; panelDraw(); } return 0;
    case WM_KEYDOWN: {
        if (g_city) { if (w == VK_RETURN) cityDone(); else if (w == VK_ESCAPE) { g_city = false; panelDraw(); } return 0; }
        int n = (int)g_z.size(); if (w == VK_ESCAPE) { if (g_panel == P_CLIP) clBack(); else panelClose(); return 0; } if (g_panel == P_CLIP && clKey(w)) { panelDraw(); return 0; } if (!n) return 0; bool sl = g_zfoc >= 0 && g_zfoc < n && isSlider(g_z[g_zfoc].act);
        if (sl && (w == VK_LEFT || w == VK_RIGHT)) { int d = w == VK_LEFT ? -5 : 5; if (g_z[g_zfoc].act == A_VOL) g_volAdd += d; else if (g_z[g_zfoc].act == A_MIXV) { int k = g_z[g_zfoc].arg; if (k < (int)g_mx.apps.size()) { auto& a = g_mx.apps[k]; a.vol = max(0, min(100, a.vol + d)); if (a.vol) a.mut = false; mixSend(a.key, a.vol); } } else { int v = max(0, min(100, g_bri + d)); g_bri = v; g_briSet = v; } SetEvent(g_sysEv); panelDraw(); return 0; }
        if (w == VK_TAB) { bool b = GetKeyState(VK_SHIFT) < 0; g_zfoc = g_zfoc < 0 ? (b ? n - 1 : 0) : (g_zfoc + (b ? n - 1 : 1)) % n; g_keys = true; panelDraw(); }
        else if (w >= VK_LEFT && w <= VK_DOWN) { if (g_zfoc < 0) g_zfoc = 0; else { Zone a = g_z[g_zfoc]; double ax = a.x + a.w / 2, ay = a.y + a.h / 2, best = 1e9; int bi = -1; for (int i = 0; i < n; i++) { double dx = g_z[i].x + g_z[i].w / 2 - ax, dy = g_z[i].y + g_z[i].h / 2 - ay, f = w == VK_LEFT ? -dx : w == VK_RIGHT ? dx : w == VK_UP ? -dy : dy, s = fabs(w == VK_LEFT || w == VK_RIGHT ? dy : dx); if (f > 4 && f + 2.2 * s < best) { best = f + 2.2 * s; bi = i; } } if (bi >= 0) g_zfoc = bi; } g_keys = true; panelDraw(); }
        else if (w == VK_RETURN || w == VK_SPACE) { if (g_zfoc >= 0 && g_zfoc < n) { Zone z = g_z[g_zfoc]; if (z.act == A_TRAY) { TIcon t = g_tray[z.arg]; POINT p = { t.at.left, t.at.top }; panelClose(); trayClick(t, WM_LBUTTONDOWN, WM_LBUTTONUP, p); } else if (!isSlider(z.act)) act(z); } else if (g_panel == P_SET) panelClose(); } return 0; }
    case WM_CLOSE: panelClose(); return 0;
    } return DefWindowProcW(h, m, w, l);
}

// ==================== klikniecia na pasku ====================
static bool g_menuOn;
static int popup(HMENU m, int x) { // x: srodek elementu na ekranie
    tipHide(); panelClose(); g_menuOn = true; HWND was = GetForegroundWindow(); SetForegroundWindow(g_main); int y = g_s.top ? (int)(g_mon.top + (BH() - 2) * g_k) : (int)(g_mon.bottom - (BH() - 2) * g_k); int c = TrackPopupMenuEx(m, TPM_RETURNCMD | TPM_NONOTIFY | TPM_CENTERALIGN | (g_s.top ? TPM_TOPALIGN : TPM_BOTTOMALIGN) | TPM_RIGHTBUTTON, x, y, g_main, 0); PostMessageW(g_main, WM_NULL, 0, 0); DestroyMenu(m); g_menuOn = false; if (!c && was && IsWindow(was)) SetForegroundWindow(was); return c;
}
static ws menuText(ws s) { ws r; if (s.size() > 60) s = s.substr(0, 57) + L"..."; for (wchar_t c : s) { r += c; if (c == '&') r += c; } return r; }
static void focusWin(HWND h) { if (IsIconic(h)) ShowWindowAsync(h, SW_RESTORE); SetForegroundWindow(h); }
static void launch(const Task& t) { if (!t.launch.empty()) run(t.launch); }
static void taskMenu(size_t n, int x, bool all) { // all: prawy przycisk, z przypinaniem i zamykaniem
    if (n >= g_tasks.size()) return;
    Task t = g_tasks[n]; HMENU m = CreatePopupMenu(); for (size_t i = 0; i < t.w.size() && i < 30; i++) AppendMenuW(m, t.w[i] == GetForegroundWindow() ? MF_CHECKED : 0, 100 + i, menuText(titleOf(t.w[i])).c_str());
    if (all) { if (!t.w.empty()) AppendMenuW(m, MF_SEPARATOR, 0, 0); if (!t.launch.empty()) { AppendMenuW(m, 0, 1, (t.w.empty() ? menuText(t.name) : ws(T(L"Nowe okno"))).c_str()); AppendMenuW(m, 0, 2, T(L"Uruchom jako administrator")); AppendMenuW(m, 0, 3, t.pin ? T(L"Odepnij od paska") : T(L"Przypnij do paska")); } if (!t.w.empty()) AppendMenuW(m, 0, 4, t.w.size() > 1 ? T(L"Zamknij wszystkie okna") : T(L"Zamknij okno")); }
    int c = popup(m, x); if (c >= 100 && c - 100 < (int)t.w.size()) focusWin(t.w[c - 100]); else if (c == 1) launch(t); else if (c == 2) run(t.launch, L"runas");
    else if (c == 3) { auto i = std::find(g_s.pins.begin(), g_s.pins.end(), t.launch); if (t.pin) { if (i != g_s.pins.end()) g_s.pins.erase(i); } else if (i == g_s.pins.end()) g_s.pins.push_back(t.launch); saveCfg(); rescan(); barDraw(); } else if (c == 4) for (HWND h : t.w) PostMessageW(h, WM_SYSCOMMAND, SC_CLOSE, 0);
}
static void moreMenu(int x) { HMENU m = CreatePopupMenu(); for (size_t i = g_shown; i < g_tasks.size(); i++) AppendMenuW(m, 0, 100 + i, menuText(g_tasks[i].w.empty() ? g_tasks[i].name : titleOf(g_tasks[i].w[0])).c_str()); int c = popup(m, x); if (c >= 100 && c - 100 < (int)g_tasks.size()) { auto& t = g_tasks[c - 100]; if (t.w.empty()) launch(t); else focusWin(t.w[0]); } }
static void barMenu(int x) {
    HMENU m = CreatePopupMenu(); AppendMenuW(m, 0, 1, T(L"Wygląd paska")); AppendMenuW(m, 0, 2, T(L"Menedżer zadań")); AppendMenuW(m, 0, 3, T(L"Pokaż pulpit")); AppendMenuW(m, 0, 7, T(L"Historia schowka")); AppendMenuW(m, MF_SEPARATOR, 0, 0); AppendMenuW(m, 0, 6, T(L"Jak to działa")); AppendMenuW(m, 0, 4, T(L"Prześlij uwagi")); AppendMenuW(m, 0, 5, T(L"Wróć do paska Windows"));
    int c = popup(m, x); if (c == 1) openSettings(); if (c == 2) run(L"taskmgr.exe"); if (c == 3) sendKeys({ VK_LWIN, 'D' }); if (c == 4) act({ 0, 0, 0, 0, A_MAIL, 0 }); if (c == 5) DestroyWindow(g_main); if (c == 6) act({ 0, 0, 0, 0, A_HELP, 0 }); if (c == 7) clOpen();
}
static void clickTask(size_t n, int x, bool fresh) {
    if (n >= g_tasks.size()) return;
    Task& t = g_tasks[n]; t.flash = false; if (t.w.empty() && !fresh && isFolder(t) && plOpen()) return; if (t.w.empty() || fresh) { launch(t); return; } if (t.w.size() > 1) { taskMenu(n, x, false); return; }
    HWND h = t.w[0], f = GetForegroundWindow(); if (f == h || (g_lastFg == h && f == g_pan.h)) ShowWindowAsync(h, SW_MINIMIZE); else focusWin(h);
}
static void dropRaise();
static int itemAt(double x) { for (size_t i = g_it.size(); i--;) if (x >= g_it[i].x && x < g_it[i].x + g_it[i].w) return (int)i; return -1; }
static LRESULT CALLBACK barProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    Na na(barOf(h)); static double dx; double x = GET_X_LPARAM(l) / g_k; static int wheel;
    switch (m) {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE; case WM_CLOSE: return 0;
    case WM_BARCB: if (w == ABN_POSCHANGED && g_st.empty()) SetTimer(g_main, 3, 400, 0); return 0; // przy kilku paskach pilnuje tego workCheck, bo paski zawiadamialyby sie nawzajem bez konca
    case WM_TIMER: if (w == 9) { KillTimer(h, 9); dropRaise(); } if (w == 5) { KillTimer(h, 5); tipShow(); } if (w == 6) { KillTimer(h, 6); barMaybe(); } return 0;
    case WM_MOUSEMOVE: {
        if (g_down >= 0 && g_down < (int)g_it.size() && g_it[g_down].t == B_TASK && (g_dragX >= 0 || fabs(x - dx) > 7)) { // przestawianie przypietych
            int i = g_dragI >= 0 ? g_dragI : g_it[g_down].i; if (i >= (int)g_tasks.size() || !g_tasks[i].pin) return 0;
            if (g_dragI < 0) { SetCapture(h); tipHide(); } g_dragI = i; g_dragX = x; int over = itemAt(x);
            if (over >= 0 && g_it[over].t == B_TASK && g_it[over].i != i && g_tasks[g_it[over].i].pin) { int j = g_it[over].i; auto a = std::find(g_s.pins.begin(), g_s.pins.end(), g_tasks[i].launch), b = std::find(g_s.pins.begin(), g_s.pins.end(), g_tasks[j].launch); if (a != g_s.pins.end() && b != g_s.pins.end()) { ws v = *a; size_t bi = b - g_s.pins.begin(); g_s.pins.erase(a); g_s.pins.insert(g_s.pins.begin() + bi, v); rescan(); for (size_t k = 0; k < g_tasks.size(); k++) if (g_tasks[k].launch == v) g_dragI = (int)k; } }
            barDraw(); return 0; }
        TRACKMOUSEEVENT t = { sizeof t, TME_LEAVE, h, 0 }; TrackMouseEvent(&t); int i = itemAt(x); if (i != g_hot) { g_hot = i; tipHide(); if (i >= 0 && !g_menuOn) SetTimer(h, 5, 450, 0); barDraw(); } return 0; }
    case WM_MOUSELEAVE: g_hot = -1; tipHide(); barDraw(); return 0;
    case WM_LBUTTONDOWN: g_down = itemAt(x); dx = x; tipHide(); return 0; case WM_CAPTURECHANGED: g_dragI = -1; g_dragX = -1; return 0;
    case WM_LBUTTONUP: {
        if (g_dragI >= 0) { g_dragI = -1; g_dragX = -1; g_down = -1; ReleaseCapture(); saveCfg(); barDraw(); return 0; } int n = itemAt(x); bool ok = n >= 0 && n == g_down; g_down = -1; if (!ok) return 0;
        It i = g_it[n]; int cx = (int)(g_mon.left + (i.x + i.w / 2) * g_k);
        switch (i.t) {
        case B_HERO: panelClose(); heroPlay(2 + (GetTickCount64() / 16) % 2); break; case B_START: panelClose(); sendKeys({ VK_LWIN }); break; case B_TIMER: if (g_ring) { tmStop(); barDraw(); } else panelOpen(P_DAY, cx); break; case B_DESK: tipHide(); panelClose(); sendKeys({ VK_LWIN, 'D' }); break; case B_TASK: panelClose(); clickTask(i.i, cx, GetKeyState(VK_SHIFT) < 0); break; case B_MORE: moreMenu(cx); break; case B_CAP: case B_WEA: panelOpen(P_DAY, cx); break; case B_CLOCK: panelOpen(P_DAY, cx); break;
        case B_PLAY: g_mediaCmd = 1; SetEvent(g_sysEv); break; case B_NEXT: g_mediaCmd = 2; SetEvent(g_sysEv); break; case B_TRAYMORE: panelOpen(P_TRAY, cx); break; case B_HW: panelOpen(P_HW, cx); break; case B_QUICK: panelOpen(P_QUICK, cx); break;
        case B_TRAY: if (i.i < (int)g_tray.size()) { panelClose(); POINT p; GetCursorPos(&p); trayClick(TIcon(g_tray[i.i]), WM_LBUTTONDOWN, WM_LBUTTONUP, p); } break;
        } return 0; }
    case WM_MBUTTONUP: { int n = itemAt(x); if (n >= 0 && g_it[n].t == B_TASK) clickTask(g_it[n].i, 0, true); return 0; }
    case WM_RBUTTONUP: { int n = itemAt(x); POINT p; GetCursorPos(&p); if (n >= 0 && g_it[n].t == B_TASK) taskMenu(g_it[n].i, (int)(g_mon.left + (g_it[n].x + g_it[n].w / 2) * g_k), true); else if (n >= 0 && g_it[n].t == B_TRAY && g_it[n].i < (int)g_tray.size()) { panelClose(); trayClick(TIcon(g_tray[g_it[n].i]), WM_RBUTTONDOWN, WM_RBUTTONUP, p); } else if (n >= 0 && g_it[n].t == B_HERO) { HMENU k = CreatePopupMenu(); const wchar_t* s[] = { T(L"Bez postaci"), T(L"Wróżka"), L"Paker" }; for (int j : { 1, 2, 0 }) { if (!j) AppendMenuW(k, MF_SEPARATOR, 0, 0); AppendMenuW(k, g_s.hero == j ? MF_CHECKED : 0, 10 + j, s[j]); } int c = popup(k, p.x); if (c >= 10) act({ 0, 0, 0, 0, A_HERO, c - 10 }); } else if (n >= 0 && g_it[n].t == B_START) { panelClose(); sendKeys({ VK_LWIN, 'X' }); } else barMenu(p.x); return 0; }
    case WM_MOUSEWHEEL: { wheel += GET_WHEEL_DELTA_WPARAM(w); int n = wheel / WHEEL_DELTA; wheel -= n * WHEEL_DELTA; if (n) { g_volAdd += n * 2; SetEvent(g_sysEv); } return 0; }
    case WM_DPICHANGED: SetTimer(g_main, 3, 300, 0); return 0;
    } return DefWindowProcW(h, m, w, l);
}

#include "alttab.h"
#include "upusc.h"

// ==================== okno glowne (ukryte) ====================
static UINT g_shellMsg; static HWINEVENTHOOK g_ev[2];
static void CALLBACK onWin(HWINEVENTHOOK, DWORD e, HWND h, LONG o, LONG c, DWORD, DWORD) { if (o != OBJID_WINDOW || c || !h) return; kolZdarzenie(e, h); if (e != EVENT_SYSTEM_FOREGROUND && (GetWindowLongPtrW(h, GWL_STYLE) & WS_CHILD)) return; if (e == EVENT_SYSTEM_FOREGROUND) { g_lastFg = h == g_pan.h || h == g_main ? g_lastFg : h; swSeen(h); for (auto& t : g_tasks) for (HWND q : t.w) if (q == h) t.flash = false; SetTimer(g_main, 4, 30, 0); } else SetTimer(g_main, 2, 90, 0); }
static void fullCheck() {
    bool any = false, ch = false; barsEach([&] { bool f = fullScreen(); any |= f && g_fullW == GetForegroundWindow(); if (f == g_full) return; g_full = f; ch = true; if (f) { tipHide(); if (g_panBar == g_cur) panelClose(); } ShowWindow(g_bar.h, f ? SW_HIDE : SW_SHOWNA); });
    if (any != g_fgFull) { g_fgFull = any; g_swUse = g_s.alttab && !any; g_clUse = g_s.clip && !any; g_plUse = g_s.pliki && !any && !plExe().empty(); } if (ch) heroDraw();
}
static void takeOver() { hideTaskbar(); SetWindowPos(g_host, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); }
static LRESULT CALLBACK mainProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    Na na(0);
    if (m == moduly::komunikat() && m) { wspolneWez(); saveCfg(); SetWindowTextW(g_pan.h, APPNAME); barsEach([] { SetWindowTextW(g_bar.h, APPNAME); }); setTheme(); menuTheme(); kolSync(); barDraw(); if (g_panel) panelDraw(); return 0; } // zmiana w ustawieniach menu
    if (m == g_tbCreated && m) { HWND t = realTray(); if (t && t != g_real) { takeOver(); } SetTimer(h, 3, 1500, 0); return 0; } // Eksplorator uruchomil sie ponownie
    if (m == g_shellMsg && m && (w & 0x7fff) == 6 /* HSHELL_REDRAW lub FLASH */) { if (w & 0x8000) for (auto& t : g_tasks) for (HWND q : t.w) if (q == (HWND)l && q != GetForegroundWindow() && !t.flash) { t.flash = true; barDraw(); } return 0; }
    switch (m) {
    case WM_TIMER:
        if (w == 1) { static int n = 0; n++; fullCheck(); kolSync(); if (g_kol.on) { HWND f = GetForegroundWindow(); if (f && f != g_kolFg) kolZdarzenie(EVENT_SYSTEM_FOREGROUND, f); if (n % 3 == 0) EnumWindows(kolKazde, 0); } if (g_real && IsWindow(g_real)) { if (IsWindowVisible(g_real)) ShowWindowAsync(g_real, SW_HIDE); } else if (realTray()) { takeOver(); SetTimer(h, 3, 1500, 0); } if (FindWindowW(L"Shell_TrayWnd", 0) != g_host) SetWindowPos(g_host, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); if (n % 3 == 0) { trayPrune(); trayAsk(g_tbCreated); if (g_trayDirty) { g_trayDirty = false; barDraw(); } if (g_s.multi) secTrays(false); barsEach([] { if (!g_full) workCheck(); }); if (rescan()) barDraw(); } if (n % 1800 == 0 && has(W_WEA)) loadWeather(false); static ws clock; ws c = timeText(); if (c != clock) { clock = c; if (g_panel == P_DAY && !g_city) panelDraw(); } tmTick(); barMaybe(); heroTick(); }
        else if (w == 5) heroDraw(); else if (w == 7) clTick(); else if (w == 8) clFocus(); else if (w == 2) { KillTimer(h, 2); if (rescan()) barDraw(); } else if (w == 3) { KillTimer(h, 3); place(); } else if (w == 4) { KillTimer(h, 4); fullCheck(); rescan(); barDraw(); } return 0;
    case WM_ICONOK: { auto* r = (IconRes*)l; g_icons[r->key] = r->bmp; delete r; barDraw(); swDraw(); return 0; }
    case WM_SYS: { if (w == 1) { if (g_trayDirty) { g_trayDirty = false; barDraw(); if (g_panel == P_TRAY) panelDraw(); } return 0; } static int v = -2, mu = -1; if (v != -2 && (v != g_vol || mu != g_mut) && g_vol >= 0) { g_volUntil = GetTickCount64() + 1600; SetTimer(g_bar.h, 6, 1650, 0); } v = g_vol; mu = g_mut; barMaybe(); if (g_panel == P_MIX && g_zdrag < 0) mixTake(); if (g_panel == P_QUICK || g_panel == P_HW || g_panel == P_MIX || (g_panel == P_DAY && !g_city)) if (g_zdrag < 0) panelDraw(); return 0; }
    case WM_AD: { auto* a = (AdRes*)l; g_adBusy = false; if (!a->ad.id.empty()) { delete g_ad.pic; g_ad = *a; } else delete a->pic; delete a; if (g_panel == P_SET) panelDraw(); return 0; }
    case WM_WEATHER: { auto* a = (Wea*)l; g_weaBusy = false; if (g_weaAgain) { g_weaAgain = false; delete a; loadWeather(true); return 0; } if (a->st == 1 || a->st == 3 || g_wea.st != 1) { g_wea = *a; } if (a->st == 1 && (g_s.lat != a->lat || g_s.city != a->city)) { g_s.lat = a->lat; g_s.lon = a->lon; g_s.city = a->city; saveCfg(); } delete a; barDraw(); if (g_panel == P_DAY) panelDraw(); return 0; }
    case WM_HWINFO: { auto* a = (Hw*)l; g_hw = *a; delete a; g_hwBusy = false; if (g_panel == P_HW) panelDraw(); return 0; }
    case WM_CLIP: if (w == 1) { auto* v = (std::vector<Clip>*)l; if (g_s.clip && !g_clReady) { g_cl.insert(g_cl.begin(), v->begin(), v->end()); g_clReady = true; clTrim(); } delete v; } else { auto* c = (Clip*)l; if (g_s.clip) { size_t p = clPins(); bool follow = g_clSel == (int)p; clAdd(*c); if (g_panel == P_CLIP && !follow) { g_clSel++; clShow(); } } delete c; } if (g_test) clTest(); if (g_panel == P_CLIP) panelDraw(); return 0;
    case WM_SWITCH: g_swWait--; swDo((int)w); return 0;
    case WM_KOLOR: if (g_kol.on) EnumWindows(kolKazde, 1); return 0; // po zmianie koloru wyroznienia Windows moze przywrocic zwykle ramki
    case WM_GUARDGONE: Sleep(200); startGuard(); return 0;
    case WM_REMOTE: if (g_menuOn) EndMenu(); if (w == 1) openSettings(); else if (w == 2) DestroyWindow(h); else if (w == 3) panelOpen(P_DAY, anchorOf(B_CAP)); else if (w == 4) panelOpen(P_QUICK, anchorOf(B_QUICK)); else if (w == 5) panelOpen(P_HW, anchorOf(B_HW)); else if (w == 6) panelOpen(P_TRAY, anchorOf(B_TRAYMORE)); else if (w == 9) panelOpen(P_MIX, anchorOf(B_QUICK)); else if (w == 7) { Na n(barNear(GetForegroundWindow())); clOpen(); } else if (w == 8) { if (!plOpen()) run(known(FOLDERID_Windows) + L"\\explorer.exe"); } return 0;
    case WM_DISPLAYCHANGE: if (g_swOn) { g_swAct = false; swEnd(); } panelClose(); SetTimer(h, 3, 500, 0); return 0;
    case WM_SETTINGCHANGE: if (l && !lstrcmpW((LPCWSTR)l, L"ImmersiveColorSet")) { setTheme(); menuTheme(); kolSync(); barDraw(); panelDraw(); } return 0;
    case WM_QUERYENDSESSION: return TRUE; case WM_ENDSESSION: if (w) { noteSave(); saveCfg(); restoreTaskbar(); kolKoniec(); } return 0;
    case WM_DESTROY: {
        g_swUse = false; if (g_swOn) swEnd(); noteClose(); KillTimer(h, 1); if (g_showHook) UnhookWinEvent(g_showHook); g_showHook = 0; barsEach([] { APPBARDATA a = { sizeof a }; a.hWnd = g_bar.h; direct(ABM_REMOVE, a); ShowWindow(g_bar.h, SW_HIDE); }); KillTimer(h, 5); ShowWindow(g_her.h, SW_HIDE); restoreTaskbar(); if (g_host) DestroyWindow(g_host); saveCfg(); kolKoniec(); PostQuitMessage(0); return 0; }
    } return DefWindowProcW(h, m, w, l);
}
#include "test.h"
int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, LPWSTR, int) {
    g_inst = hi; int ac; LPWSTR* av = CommandLineToArgvW(GetCommandLineW(), &ac); bool bg = false; int cmd = 0, force = 0; ws test, shots, media, guide, spot;
    for (int i = 1; i < ac; i++) { ws a = lower(av[i]); if (a == L"/guard" && i + 1 < ac) return guard((DWORD)_wtoi(av[i + 1])); if (a == L"/background") bg = true; if (a == L"/settings") cmd = 1; if (a == L"/exit") cmd = 2; if (a == L"/restore") { restoreTaskbar(); kolKoniec(); return 0; } if (a == L"/day") cmd = 3; if (a == L"/quick") cmd = 4; if (a == L"/hw") cmd = 5; if (a == L"/tray") cmd = 6; if (a == L"/clip") cmd = 7; if (a == L"/mix") cmd = 9; if (a == L"/lokalizacja" && i + 1 < ac) spot = av[i + 1]; if (a == L"/media" && i + 1 < ac) media = av[i + 1]; if (a == L"/test") g_test = g_hostLog = true; if (a == L"/ekrany2") g_split = true; if (a.compare(0, 6, L"/lang=") == 0) for (int j = 0; j < NLANG; j++) if (u8(a.substr(6)) == LCODE[j]) force = j + 1; if (a == L"/selftest" && i + 1 < ac) test = av[i + 1]; if (a == L"/ekrany" && i + 1 < ac) guide = av[i + 1]; if (a == L"/render" && i + 1 < ac) shots = av[i + 1]; }
    GdiplusStartupInput gi; ULONG_PTR gt; GdiplusStartup(&gt, &gi, 0); CoInitializeEx(0, COINIT_APARTMENTTHREADED); g_lang = force ? force - 1 : sysLang();
    if (!test.empty()) return selftest(test);
    if (!shots.empty()) return render(shots);
    if (!guide.empty()) return guideShots(guide);
    if (!spot.empty()) { WinRt r; double x = 0, y = 0; int k = r.place(x, y); writeFile(spot, std::to_string(k) + (k ? "" : " " + deg2(x) + " " + deg2(y)) + "\n"); return 0; } // sprawdzenie, czy Windows podaje polozenie
    if (!media.empty()) { // spis odtwarzaczy, ktore widzi Windows (do sprawdzania innych programow)
        WinRt r; std::string o; auto v = r.sessions(); for (void*& s : v) { Media m = r.info(s); o += u8(m.app) + "|" + std::to_string(r.status(s)) + "|" + u8(m.title) + "|" + u8(m.artist) + "\n"; rel(s); } writeFile(media, o); return 0;
    }
    if (cmd == 2) { HWND o = FindWindowW(L"PakerTaskbarMain", 0); if (o) { PostMessageW(o, WM_REMOTE, 2, 0); for (int i = 0; i < 80 && IsWindow(o); i++) Sleep(100); Sleep(700); } return 0; }
    if (!moduly::start(moduly::PASEK, bg, cmd != 0)) return 0;
    HANDLE mx = CreateMutexW(0, TRUE, L"Local\\PakerTaskbar"); if (GetLastError() == ERROR_ALREADY_EXISTS) { if (HWND o = FindWindowW(L"PakerTaskbarMain", 0)) { if (bg && !cmd) return 0; /* autostart Windows, gdy pasek juz dziala: bez okna ustawien */ AllowSetForegroundWindow(ASFW_ANY); PostMessageW(o, WM_REMOTE, cmd ? cmd : 1, 0); return 0; } DWORD r = WaitForSingleObject(mx, 8000); if (r != WAIT_OBJECT_0 && r != WAIT_ABANDONED) return 0; }
    loadCfg(); wspolneWez(); if (force) { g_s.lang = force; wspolneDaj(); } g_lang = g_s.lang ? g_s.lang - 1 : sysLang(); bool first = g_s.first; if (!g_s.autoSet) { setAutostart(true); g_s.autoSet = 1; } else if (autostart()) setAutostart(true); if (!g_s.pinned) importPins(); setTheme(); menuTheme();
    WNDCLASSEXW c = { sizeof c }; c.hInstance = hi; c.hCursor = LoadCursor(0, IDC_ARROW); c.hIcon = LoadIconW(hi, MAKEINTRESOURCEW(1)); auto reg = [&](WNDPROC p, const wchar_t* n) { c.lpfnWndProc = p; c.lpszClassName = n; RegisterClassExW(&c); }; reg(mainProc, L"PakerTaskbarMain"); reg(barProc, L"PakerTaskbarBar"); reg(panProc, L"PakerTaskbarPanel"); reg(DefWindowProcW, L"PakerTaskbarTip"); reg(DefWindowProcW, L"PakerTaskbarHero"); reg(hostProc, L"Shell_TrayWnd"); reg(DefWindowProcW, L"Shell_SecondaryTrayWnd"); reg(noteProc, L"PakerTaskbarNote"); reg(swProc, L"PakerTaskbarSwitch");
    g_tbCreated = RegisterWindowMessageW(L"TaskbarCreated"); g_shellMsg = RegisterWindowMessageW(L"SHELLHOOK"); g_sysEv = CreateEventW(0, 0, 0, 0); const DWORD EX = WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_LAYERED;
    g_main = CreateWindowExW(WS_EX_TOOLWINDOW, L"PakerTaskbarMain", APPNAME, WS_POPUP, 0, 0, 0, 0, 0, 0, hi, 0); g_bar.h = CreateWindowExW(EX | WS_EX_NOACTIVATE, L"PakerTaskbarBar", APPNAME, WS_POPUP, 0, 0, 10, 10, 0, 0, hi, 0); g_pan.h = CreateWindowExW(EX, L"PakerTaskbarPanel", APPNAME, WS_POPUP, 0, 0, 10, 10, g_bar.h, 0, hi, 0); g_tip.h = CreateWindowExW(EX | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT, L"PakerTaskbarTip", L"", WS_POPUP, 0, 0, 10, 10, g_bar.h, 0, hi, 0);
    g_her.h = CreateWindowExW(EX | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT, L"PakerTaskbarHero", L"", WS_POPUP, 0, 0, 10, 10, g_bar.h, 0, hi, 0);
    g_swL.h = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE, L"PakerTaskbarSwitch", T(L"Podgląd okien (Alt+Tab)"), WS_POPUP, 0, 0, 10, 10, 0, 0, hi, 0);
    OleInitialize(0); dropOn(g_bar.h);
    std::thread(iconWorker).detach(); std::thread(sysWorker).detach(); rescan(); startGuard(); regDw(MYKEY, L"Active", 0); hideTaskbar(); place(); ShowWindow(g_bar.h, SW_SHOWNA);
    g_host = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, L"Shell_TrayWnd", L"", WS_POPUP, 0, 0, 0, 0, 0, 0, hi, 0); hostPlace(); ChangeWindowMessageFilterEx(g_host, WM_COPYDATA, MSGFLT_ALLOW, 0); SendNotifyMessageW(HWND_BROADCAST, g_tbCreated, 0, 0); // programy zglosza swoje ikony jeszcze raz
    RegisterShellHookWindow(g_main); g_ev[0] = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, 0, onWin, 0, 0, WINEVENT_OUTOFCONTEXT); g_ev[1] = SetWinEventHook(EVENT_OBJECT_DESTROY, EVENT_OBJECT_HIDE, 0, onWin, 0, 0, WINEVENT_OUTOFCONTEXT); static HWINEVENTHOOK ck = SetWinEventHook(EVENT_OBJECT_CLOAKED, EVENT_OBJECT_UNCLOAKED, 0, onWin, 0, 0, WINEVENT_OUTOFCONTEXT); (void)ck;
    EnumWindows(enumTask, (LPARAM)&g_mru); clSetup(); swSetup(); kolSync(true); SetTimer(g_main, 1, 1000, 0); if (has(W_WEA)) loadWeather(false); if (cmd > 2) PostMessageW(g_main, WM_REMOTE, cmd, 0); else if (cmd == 1 || (first && !bg)) PostMessageW(g_main, WM_REMOTE, 1, 0); if (!moduly::wlaczony(moduly::MENU)) { static ws nm = APPNAME; ws v = VER; paker_wersja::check(nm.c_str(), "start-menu", u8(v).c_str(), [] { return LCODE[g_lang]; }, true); }
    MSG q; while (GetMessageW(&q, 0, 0, 0) > 0) { TranslateMessage(&q); DispatchMessageW(&q); }
    TerminateProcess(GetCurrentProcess(), 0); return 0; // watki pomocnicze nie maja nic do zapisania
}
