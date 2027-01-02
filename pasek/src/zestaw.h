// Zestaw: dwa programy w jednym miejscu paska, otwierane obok siebie. W ustawieniach zapisany jak przypiety program: pin=zestaw:sciezka|sciezka
#pragma once
struct Zestaw { ws p[2]; Task t[2]; HWND h[2] = {}; bool asked = false; int after = 0; ULONGLONG until = 0; RECT work = {}; };
static Zestaw g_ze;
static RECT zestawMiejsce(const RECT& w, int i) { // lewa i prawa polowa, na monitorze ustawionym w pionie gora i dol
    RECT r = w; if (w.right - w.left >= w.bottom - w.top) (i ? r.left : r.right) = (w.left + w.right) / 2; else (i ? r.top : r.bottom) = (w.top + w.bottom) / 2; return r;
}
static HWND zestawOkno(const Task& z) { // okno programu: ostatnio uzywane, a gdy to inne, najnowsze
    for (auto& t : g_tasks) if (!t.zestaw && !t.w.empty() && (t.key == z.key || (!z.exe.empty() && t.exe == z.exe))) return std::find(t.w.begin(), t.w.end(), g_lastFg) != t.w.end() ? g_lastFg : t.w.back();
    return 0;
}
static void zestawUloz(int i) {
    HWND h = g_ze.h[i]; if (!h || !IsWindow(h)) return;
    if (IsIconic(h) || IsZoomed(h)) { ShowWindowAsync(h, SW_RESTORE); if (IsIconic(h) || IsZoomed(h)) return; } // rozmiar ustawi nastepne przejscie
    RECT r = zestawMiejsce(g_ze.work, i), a = {}, b = {}; // niewidoczna ramka okna wystaje poza to, co widac
    if (GetWindowRect(h, &a) && SUCCEEDED(DwmGetWindowAttribute(h, DWMWA_EXTENDED_FRAME_BOUNDS, &b, sizeof b)) && b.right > b.left) { r.left -= b.left - a.left; r.top -= b.top - a.top; r.right += a.right - b.right; r.bottom += a.bottom - b.bottom; }
    SetWindowPos(h, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_ASYNCWINDOWPOS | SWP_NOACTIVATE);
}
static void zestawOtworz(const ws& pin) {
    Zestaw z; if (!zestawCzesci(pin, z.p[0], z.p[1])) return;
    for (int i = 0; i < 2; i++) z.t[i] = pinTask(z.p[i]);
    z.until = GetTickCount64() + 30000; z.work = g_work; rescan();
    for (int i = 0; i < 2; i++) if (!(z.h[i] = zestawOkno(z.t[i]))) run(z.p[i]);
    g_ze = z; SetTimer(g_main, 10, 200, 0);
}
static void zestawTick() { // czeka na okna, uklada je i poprawia, bo programy po starcie same zmieniaja swoje miejsce
    auto& z = g_ze; if (GetTickCount64() > z.until) { KillTimer(g_main, 10); return; }
    bool all = true; for (int i = 0; i < 2; i++) { if (!z.h[i] || !IsWindow(z.h[i])) { rescan(); z.h[i] = zestawOkno(z.t[i]); } all &= z.h[i] != 0; }
    if (!all) return;
    if (z.after == 0) { for (int i = 2; i--;) { zestawUloz(i); SetForegroundWindow(z.h[i]); } }
    else if (z.after == 2 || z.after == 6) for (int i = 2; i--;) zestawUloz(i);
    if (z.after++ >= 6) { KillTimer(g_main, 10); barDraw(); }
}
