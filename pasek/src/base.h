// Pasek Zadan by Paker - czesc wspolna: tekst, jezyki, ustawienia, siec, ikony, rysowanie (pakersoft.com)
#pragma once
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define NOMINMAX
#define _WIN32_WINNT 0x0A00
#define NTDDI_VERSION 0x0A000006
#include <winsock2.h>
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <shobjidl.h>
#include <propsys.h>
#include <propvarutil.h>
#include <dwmapi.h>
#include <winhttp.h>
#include <mmsystem.h>
#include <algorithm>
using std::max; using std::min;
#include <gdiplus.h>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>
#include "paker-wersja.h"
#include "moduly.h"
typedef std::wstring ws;
using namespace Gdiplus;
#define VER L"0.10.0"

// ---------- jezyki ----------
enum { L_PL, L_EN, NLANG = 14 };
static int g_lang = L_EN;
static const wchar_t* LNAME[NLANG] = { L"Polski", L"English", L"Deutsch", L"Français", L"Español", L"Italiano", L"Português", L"Nederlands", L"Čeština", L"Slovenčina", L"Українська", L"Русский", L"Türkçe", L"中文" };
static const char* LCODE[NLANG] = { "pl", "en", "de", "fr", "es", "it", "pt", "nl", "cs", "sk", "uk", "ru", "tr", "zh" };
static const wchar_t* const TR[][NLANG] = {
#include "i18n.inc"
};
static const wchar_t* T(const wchar_t* pl) { // klucz: tekst polski; brak tlumaczenia = angielski
    static std::map<ws, int> m;
    if (m.empty()) for (size_t i = 0; i < sizeof TR / sizeof *TR; i++) m[TR[i][L_PL]] = (int)i;
    auto i = m.find(pl); return i == m.end() ? pl : TR[i->second][g_lang];
}
static int sysLang() {
    switch (PRIMARYLANGID(GetUserDefaultUILanguage())) {
    case LANG_POLISH: return 0; case LANG_GERMAN: return 2; case LANG_FRENCH: return 3; case LANG_SPANISH: return 4; case LANG_ITALIAN: return 5; case LANG_PORTUGUESE: return 6;
    case LANG_DUTCH: return 7; case LANG_CZECH: return 8; case LANG_SLOVAK: return 9; case LANG_UKRAINIAN: return 10; case LANG_RUSSIAN: return 11; case LANG_TURKISH: return 12; case LANG_CHINESE: return 13;
    } return L_EN;
}

// ---------- tekst i pliki ----------
static HINSTANCE g_inst; static HWND g_main;
static ws lower(ws s) { if (!s.empty()) CharLowerBuffW(&s[0], (DWORD)s.size()); return s; }
static ws known(REFKNOWNFOLDERID id) { PWSTR p = 0; ws r; if (SUCCEEDED(SHGetKnownFolderPath(id, 0, 0, &p))) r = p; CoTaskMemFree(p); return r; }
static std::string u8(const ws& s) { int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), 0, 0, 0, 0); std::string r(n, 0); if (n) WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), &r[0], n, 0, 0); return r; }
static ws u16(const std::string& s) { int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), 0, 0); ws r(n, 0); if (n) MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &r[0], n); return r; }
static ws urlEnc(const ws& s) { ws r; wchar_t b[8]; for (unsigned char c : u8(s)) { if (c < 128 && isalnum(c)) r += c; else { swprintf(b, 8, L"%%%02X", c); r += b; } } return r; }
static ws dataDir() { ws d = known(FOLDERID_RoamingAppData) + L"\\Paker\\Taskbar"; SHCreateDirectoryExW(0, d.c_str(), 0); return d; }
static bool readFile(const ws& p, std::string& d, DWORD cap = 4000000) {
    HANDLE h = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0); if (h == INVALID_HANDLE_VALUE) return false;
    DWORD z = GetFileSize(h, 0), g = 0; bool ok = z <= cap; if (ok) { d.assign(z, 0); ok = !z || ReadFile(h, &d[0], z, &g, 0); d.resize(ok ? g : 0); } CloseHandle(h); return ok;
}
static bool writeFile(const ws& p, const std::string& d) { // zapis przez plik tymczasowy, zeby awaria nie zostawila polowy ustawien
    ws t = p + L".tmp"; HANDLE h = CreateFileW(t.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); if (h == INVALID_HANDLE_VALUE) return false;
    DWORD w = 0; BOOL ok = WriteFile(h, d.data(), (DWORD)d.size(), &w, 0) && w == d.size(); CloseHandle(h);
    return ok && MoveFileExW(t.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING);
}
static DWORD regDw(const wchar_t* k, const wchar_t* v, DWORD d) { DWORD r = d, n = 4; return RegGetValueW(HKEY_CURRENT_USER, k, v, RRF_RT_REG_DWORD, 0, &r, &n) ? d : r; }
static void regSet(const wchar_t* k, const wchar_t* v, DWORD d) { RegSetKeyValueW(HKEY_CURRENT_USER, k, v, REG_DWORD, &d, 4); }

// ---------- ustawienia ----------
enum { ST_ISL, ST_BAR, ST_AIR, ST_LITE };
enum { W_CAP = 1, W_WEA = 2, W_HW = 4, W_TRAY = 8, W_DATE = 16 };
struct Skin { COLORREF d1, d2, l1, l2, ad, al; int hero; }; // motyw: tlo ciemne (dwa kolory przejscia), jasne, kolor wyrozniony w ciemnym i jasnym, postac
enum { SK_CLASSIC, SK_FAIRY, SK_PAKER, SK_OCEAN, SK_FOREST, SK_SUNSET, NSKIN };
static const Skin SKIN[NSKIN] = {
    { RGB(24, 31, 48), RGB(24, 31, 48), RGB(250, 252, 255), RGB(250, 252, 255), RGB(232, 115, 12), RGB(232, 115, 12), 0 },
    { RGB(50, 26, 78), RGB(28, 22, 62), RGB(247, 238, 255), RGB(255, 243, 226), RGB(244, 180, 58), RGB(132, 56, 184), 1 },
    { RGB(40, 40, 43), RGB(24, 24, 26), RGB(243, 242, 240), RGB(229, 228, 226), RGB(247, 128, 24), RGB(190, 76, 8), 2 },
    { RGB(8, 50, 78), RGB(6, 34, 62), RGB(228, 244, 252), RGB(222, 238, 250), RGB(64, 200, 226), RGB(0, 104, 146), 0 },
    { RGB(20, 52, 38), RGB(14, 36, 32), RGB(236, 247, 235), RGB(226, 240, 230), RGB(134, 212, 100), RGB(36, 116, 48), 0 },
    { RGB(82, 28, 56), RGB(42, 24, 66), RGB(255, 238, 226), RGB(252, 230, 240), RGB(255, 136, 98), RGB(190, 54, 66), 0 } };
struct Settings {
    int style = ST_ISL, theme = 0, top = 0, color = 0, show = W_CAP | W_WEA | W_HW | W_TRAY | W_DATE, lang = 0, ad = 0, autoSet = 0, hero = 0, skin = 0, own = 1, alttab = 1, heroWas = 0, tmLen = 10, tmLeft = 0; long long tmEnd = 0; bool first = true, pinned = false;
    int pan[6] = { 1000, 1000, 1000, 1000, 1000, 1000 }, locAuto = -1; // wielkosc okienek w promilach; locAuto: 1 = miasto z lokalizacji Windows, 0 = wpisane
    ws city; std::string lat, lon; std::vector<ws> pins; // przypiete: sciezka skrotu, programu albo shell:AppsFolder\...
};
static Settings g_s; static const int PANMIN = 500, PANMAX = 1600;
static void saveCfg() {
    std::string o; auto n = [&](const char* k, int v) { o += k; o += "=" + std::to_string(v) + "\n"; };
    n("style", g_s.style); n("theme", g_s.theme); n("top", g_s.top); n("color", g_s.color); n("show", g_s.show); n("lang", g_s.lang); n("ad", g_s.ad); n("hero", g_s.hero); n("skin", g_s.skin); n("own", g_s.own); n("alttab", g_s.alttab); n("herowas", g_s.heroWas); n("timer", g_s.tmLen); n("timerleft", g_s.tmLeft); o += "timerend=" + std::to_string(g_s.tmEnd) + "\n"; n("auto", g_s.autoSet); n("pinned", g_s.pinned);
    for (int i = 1; i < 6; i++) n(("panel" + std::to_string(i)).c_str(), g_s.pan[i]);
    n("locauto", g_s.locAuto); o += "city=" + u8(g_s.city) + "\nlat=" + g_s.lat + "\nlon=" + g_s.lon + "\n"; for (auto& p : g_s.pins) o += "pin=" + u8(p) + "\n";
    writeFile(dataDir() + L"\\settings.txt", o);
}
static bool numOk(const std::string& s) { if (s.empty() || s.size() > 24) return false; for (char c : s) if (!isdigit((unsigned char)c) && c != '.' && c != '-') return false; return true; }
static void loadCfg() {
    std::string d; if (!readFile(dataDir() + L"\\settings.txt", d) || d.empty()) { g_s.locAuto = 1; return; }
    g_s.first = false; size_t p = 0; auto lim = [](int v, int hi) { return max(0, min(hi, v)); };
    while (p < d.size()) {
        size_t e = d.find('\n', p); if (e == std::string::npos) e = d.size();
        std::string l = d.substr(p, e - p); p = e + 1; if (!l.empty() && l.back() == '\r') l.pop_back(); size_t q = l.find('='); if (q == std::string::npos) continue;
        std::string k = l.substr(0, q), v = l.substr(q + 1); int i = atoi(v.c_str());
        if (k == "style") g_s.style = lim(i, 3); else if (k == "theme") g_s.theme = lim(i, 2); else if (k == "top") g_s.top = i != 0; else if (k == "color") g_s.color = lim(i, 4); else if (k == "show") g_s.show = i & 31;
        else if (k == "lang") g_s.lang = lim(i, NLANG); else if (k == "ad") g_s.ad = lim(i, 1 << 30); else if (k == "hero") g_s.hero = lim(i, 2); else if (k == "skin") g_s.skin = lim(i, NSKIN - 1); else if (k == "own") g_s.own = i != 0; else if (k == "alttab") g_s.alttab = i != 0; else if (k == "herowas") g_s.heroWas = lim(i, 2); else if (k == "timer") g_s.tmLen = max(1, lim(i, 180)); else if (k == "timerleft") g_s.tmLeft = lim(i, 180 * 60); else if (k == "timerend") g_s.tmEnd = max(0LL, atoll(v.c_str())); else if (k == "auto") g_s.autoSet = i != 0; else if (k == "pinned") g_s.pinned = i != 0;
        else if (k.size() == 6 && k.compare(0, 5, "panel") == 0 && k[5] >= '1' && k[5] <= '5') g_s.pan[k[5] - '0'] = max(PANMIN, lim(i, PANMAX)); else if (k == "locauto") g_s.locAuto = lim(i, 1);
        else if (k == "city") g_s.city = u16(v); else if (k == "lat" && numOk(v)) g_s.lat = v; else if (k == "lon" && numOk(v)) g_s.lon = v; else if (k == "pin" && !v.empty()) g_s.pins.push_back(u16(v));
    }
    if (g_s.locAuto < 0) g_s.locAuto = g_s.city.empty();
}
static const wchar_t* RUNKEY = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", *MYKEY = L"Software\\Paker\\Taskbar";
static ws myExe() { wchar_t e[MAX_PATH] = L""; GetModuleFileNameW(0, e, MAX_PATH); return e; }
static bool autostart() { return RegGetValueW(HKEY_CURRENT_USER, RUNKEY, L"PakerTaskbar", RRF_RT_REG_SZ, 0, 0, 0) == 0; }
static void setAutostart(bool on) {
    if (on) { ws v = L"\"" + myExe() + L"\" /background"; RegSetKeyValueW(HKEY_CURRENT_USER, RUNKEY, L"PakerTaskbar", REG_SZ, v.c_str(), (DWORD)(v.size() + 1) * 2); }
    else RegDeleteKeyValueW(HKEY_CURRENT_USER, RUNKEY, L"PakerTaskbar");
}
static void run(ws file, ws verb = L"", ws args = L"") { // w osobnym watku: wolny dysk nie zatrzyma paska
    AllowSetForegroundWindow(ASFW_ANY);
    std::thread([=] {
        CoInitializeEx(0, COINIT_APARTMENTTHREADED); SHELLEXECUTEINFOW s = { sizeof s }; s.fMask = SEE_MASK_NOASYNC; s.lpFile = file.c_str(); s.nShow = SW_SHOWNORMAL;
        if (!verb.empty()) s.lpVerb = verb.c_str();
        if (!args.empty()) s.lpParameters = args.c_str();
        ws home = known(FOLDERID_Profile); s.lpDirectory = home.c_str(); ShellExecuteExW(&s); CoUninitialize();
    }).detach();
}

// ---------- JSON i siec ----------
struct Js { int t = 0; std::string s; std::vector<Js> a; std::vector<std::pair<std::string, Js>> o; // 0 liczba lub stala, 1 tekst, 2 lista, 3 obiekt
    const Js* get(const char* k) const { for (auto& x : o) if (x.first == k) return &x.second; return 0; }
    double num() const { return atof(s.c_str()); } };
struct JsP {
    const std::string& d; size_t i = 0; bool ok = true; JsP(const std::string& x) : d(x) {}
    void sp() { while (i < d.size() && strchr(" \n\r\t", d[i])) i++; }
    unsigned hex() { unsigned v = 0; if (i + 4 > d.size()) { ok = false; return 0; } for (int k = 0; k < 4; k++) { char c = d[i++]; if (!isxdigit((unsigned char)c)) { ok = false; return 0; } v = v * 16 + (c <= '9' ? c - '0' : (c | 32) - 'a' + 10); } return v; }
    std::string str() {
        std::string r; i++;
        while (i < d.size() && d[i] != '"') {
            if (d[i] != '\\') { r += d[i++]; continue; }
            if (++i >= d.size()) break;
            char c = d[i++];
            if (c == 'u') { ws w(1, (wchar_t)hex()); if (w[0] >= 0xD800 && w[0] < 0xDC00 && i + 1 < d.size() && d[i] == '\\' && d[i + 1] == 'u') { i += 2; w += (wchar_t)hex(); } if (ok) r += u8(w); }
            else r += c == 'n' ? '\n' : c == 't' ? '\t' : c == 'r' ? '\r' : c == 'b' || c == 'f' ? ' ' : c;
        }
        if (i >= d.size()) ok = false; else i++;
        return r;
    }
    Js val(int depth = 0) {
        Js v; sp(); if (!ok || i >= d.size() || depth > 12) { ok = false; return v; } char c = d[i];
        if (c == '"') { v.t = 1; v.s = str(); }
        else if (c == '[' || c == '{') {
            bool ob = c == '{'; v.t = ob ? 3 : 2; i++; sp(); if (i < d.size() && d[i] == (ob ? '}' : ']')) { i++; return v; }
            while (ok) {
                std::string k; if (ob) { sp(); if (i >= d.size() || d[i] != '"') { ok = false; break; } k = str(); sp(); if (i >= d.size() || d[i++] != ':') { ok = false; break; } }
                Js x = val(depth + 1); if (ob) v.o.push_back({ k, x }); else v.a.push_back(x);
                sp(); if (i >= d.size()) { ok = false; break; } char e = d[i++]; if (e == ',') continue; if (e != (ob ? '}' : ']')) ok = false; break;
            }
        } else while (i < d.size() && !strchr(",]} \r\n\t", d[i])) v.s += d[i++];
        return v;
    }
};
static bool download(const wchar_t* host, const ws& path, size_t cap, std::string& out) { // tylko https, bez ciasteczek i bez przekierowan na inne strony
    bool ok = false; out.clear(); HINTERNET s = WinHttpOpen(L"PakerTaskbar/" VER, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, 0, 0, 0); if (!s) return false; WinHttpSetTimeouts(s, 5000, 5000, 5000, 8000);
    HINTERNET c = WinHttpConnect(s, host, INTERNET_DEFAULT_HTTPS_PORT, 0), q = c ? WinHttpOpenRequest(c, L"GET", path.c_str(), 0, 0, 0, WINHTTP_FLAG_SECURE) : 0;
    if (q) {
        DWORD no = WINHTTP_DISABLE_COOKIES; WinHttpSetOption(q, WINHTTP_OPTION_DISABLE_FEATURE, &no, sizeof no); DWORD np = WINHTTP_OPTION_REDIRECT_POLICY_NEVER; WinHttpSetOption(q, WINHTTP_OPTION_REDIRECT_POLICY, &np, sizeof np);
        DWORD st = 0, n = 4;
        if (WinHttpSendRequest(q, 0, 0, 0, 0, 0, 0) && WinHttpReceiveResponse(q, 0) && WinHttpQueryHeaders(q, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, 0, &st, &n, 0) && st == 200) {
            char b[8192]; DWORD g = 0; while ((ok = WinHttpReadData(q, b, sizeof b, &g)) && g) { out.append(b, g); if (out.size() > cap) { ok = false; break; } }
        }
        WinHttpCloseHandle(q);
    }
    if (c) WinHttpCloseHandle(c);
    WinHttpCloseHandle(s); return ok && !out.empty();
}

// ---------- ikony programow ----------
enum { WM_ICONOK = WM_APP + 1, WM_SYS, WM_AD, WM_REMOTE, WM_BARCB, WM_WEATHER, WM_HWINFO, WM_GUARDGONE };
static Bitmap* bmpFrom(HBITMAP b) { // HBITMAP 32 bity -> bitmapa z przezroczystoscia mnozona; 0 = brak
    BITMAP m; if (!b || !GetObjectW(b, sizeof m, &m) || m.bmWidth <= 0) return 0; int w = m.bmWidth, h = abs(m.bmHeight); std::vector<DWORD> v(w * h); BITMAPINFO bi = {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB };
    HDC dc = GetDC(0); GetDIBits(dc, b, 0, h, v.data(), &bi, DIB_RGB_COLORS); ReleaseDC(0, dc);
    bool any = false, straight = false; for (DWORD x : v) { DWORD a = x >> 24; if (a) any = true; if ((x & 255) > a || (x >> 8 & 255) > a || (x >> 16 & 255) > a) straight = true; }
    if (!any) return 0;
    if (straight) for (DWORD& x : v) { DWORD a = x >> 24; x = a << 24 | ((x >> 16 & 255) * a / 255) << 16 | ((x >> 8 & 255) * a / 255) << 8 | (x & 255) * a / 255; }
    Bitmap* r = new Bitmap(w, h, PixelFormat32bppPARGB); BitmapData d; Rect rc(0, 0, w, h);
    if (r->LockBits(&rc, ImageLockModeWrite, PixelFormat32bppPARGB, &d) == Ok) { for (int y = 0; y < h; y++) memcpy((BYTE*)d.Scan0 + y * d.Stride, &v[y * w], w * 4); r->UnlockBits(&d); }
    return r;
}
static int monoKind(Bitmap* b, double need = .93) { // 1 cala jasna, -1 cala ciemna, 0 kolorowa: takie ikony gina na tle w tym samym kolorze
    int n = 0, light = 0, dark = 0, dim = 0, grey = 0; for (UINT y = 0; b && y < b->GetHeight(); y++) for (UINT x = 0; x < b->GetWidth(); x++) { Color c; b->GetPixel(x, y, &c); if (c.GetA() < 100) continue; int hi = max((int)c.GetR(), max((int)c.GetG(), (int)c.GetB())), lo = min((int)c.GetR(), min((int)c.GetG(), (int)c.GetB())); n++; if (hi - lo < 30) grey++; if (hi < 130) dim++; if (lo > 190 && hi - lo < 24) light++; if (hi < (need < .9 ? 110 : 75) && hi - lo < 24) dark++; }
    if (need < .9 && n >= 8 && grey >= n * .9 && dim >= n * .3 && light < n * .35) return -1; // szara i ciemna, bez jasnych miejsc (np. ciemny znak z szara poswiata)
    return n < 8 ? 0 : light >= n * max(need, .9) ? 1 : dark >= n * need ? -1 : 0;
}
static Bitmap* bmpFromIcon(HICON ic, int s) {
    if (!ic) return 0;
    BITMAPINFO bi = {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), s, -s, 1, 32, BI_RGB }; void* bits = 0; HDC dc = CreateCompatibleDC(0); HBITMAP b = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); if (!b) { DeleteDC(dc); return 0; }
    HGDIOBJ o = SelectObject(dc, b); memset(bits, 0, s * s * 4); DrawIconEx(dc, 0, 0, ic, s, s, 0, 0, DI_NORMAL); GdiFlush(); SelectObject(dc, o); DeleteDC(dc);
    DWORD* p = (DWORD*)bits; bool al = false; for (int i = 0; i < s * s; i++) if (p[i] >> 24) { al = true; break; }
    if (!al) for (int i = 0; i < s * s; i++) if (p[i]) p[i] |= 0xFF000000; // stare ikony bez przezroczystosci
    Bitmap* r = bmpFrom(b); DeleteObject(b); return r;
}
static int iconPixels(HICON ic) { ICONINFO i; if (!ic || !GetIconInfo(ic, &i)) return 32; BITMAP m = {}; int r = 32; if (i.hbmColor && GetObjectW(i.hbmColor, sizeof m, &m)) r = m.bmWidth; else if (i.hbmMask && GetObjectW(i.hbmMask, sizeof m, &m)) r = m.bmWidth; if (i.hbmColor) DeleteObject(i.hbmColor); if (i.hbmMask) DeleteObject(i.hbmMask); return max(8, min(256, r)); }
static Bitmap* resample(Bitmap* b, int s, bool own = true) { // jedno dobre przeskalowanie do dokladnego rozmiaru na ekranie
    if (!b || ((int)b->GetWidth() == s && (int)b->GetHeight() == s)) return b;
    Bitmap* r = new Bitmap(s, s, PixelFormat32bppPARGB); Graphics g(r); g.SetInterpolationMode(InterpolationModeHighQualityBicubic); g.SetPixelOffsetMode(PixelOffsetModeHalf); ImageAttributes at; at.SetWrapMode(WrapModeTileFlipXY); double z = (double)s / max(b->GetWidth(), b->GetHeight()), w = b->GetWidth() * z, h = b->GetHeight() * z;
    g.DrawImage(b, RectF((REAL)((s - w) / 2), (REAL)((s - h) / 2), (REAL)w, (REAL)h), 0, 0, (REAL)b->GetWidth(), (REAL)b->GetHeight(), UnitPixel, &at); if (own) delete b;
    return r;
}
struct IconFind { int idx, n; const wchar_t* name; ws text; bool ok; };
static BOOL CALLBACK onGroup(HMODULE, LPCWSTR, LPWSTR n, LONG_PTR l) { auto* f = (IconFind*)l; if (f->idx < 0 ? IS_INTRESOURCE(n) && (int)(ULONG_PTR)n == -f->idx : f->n++ == f->idx) { if (IS_INTRESOURCE(n)) f->name = n; else { f->text = n; f->name = f->text.c_str(); } f->ok = true; return FALSE; } return TRUE; }
static std::vector<int> iconSizes(const wchar_t* file, int idx) { // jakie rozmiary ma ikona w pliku; bez tego Windows brzydko naciaga najblizszy
    std::vector<int> r; auto take = [&](const BYTE* d, size_t len, size_t step) { if (len < 6) return; size_t n = d[4] | d[5] << 8; for (size_t i = 0; i < n && 6 + (i + 1) * step <= len; i++) { int w = d[6 + i * step]; r.push_back(w ? w : 256); } };
    if (lower(PathFindExtensionW(file)) == L".ico") { std::string d; if (readFile(file, d, 8000000)) take((const BYTE*)d.data(), d.size(), 16); return r; }
    HMODULE m = LoadLibraryExW(file, 0, LOAD_LIBRARY_AS_DATAFILE | LOAD_LIBRARY_AS_IMAGE_RESOURCE); if (!m) return r;
    IconFind f = { idx, 0, 0, L"", false }; EnumResourceNamesW(m, RT_GROUP_ICON, onGroup, (LONG_PTR)&f);
    if (f.ok) if (HRSRC q = FindResourceW(m, f.name, RT_GROUP_ICON)) if (HGLOBAL g = LoadResource(m, q)) take((const BYTE*)LockResource(g), SizeofResource(m, q), 14);
    FreeLibrary(m); return r;
}
static Bitmap* extractIcon(const ws& file, int idx, int s) {
    wchar_t f[MAX_PATH]; if (!ExpandEnvironmentStringsW(file.c_str(), f, MAX_PATH)) return 0;
    int z = 0; for (int v : iconSizes(f, idx)) { if (v == s) { z = s; break; } z = max(z, v); } if (!z) z = s;
    HICON ic = 0; UINT id, n = PrivateExtractIconsW(f, idx, z, z, &ic, &id, 1, 0); if (!n || n == 0xFFFFFFFF || !ic) return 0;
    Bitmap* b = bmpFromIcon(ic, z); DestroyIcon(ic); return resample(b, s);
}
static Bitmap* trimmed(Bitmap* b, bool& tiny) { // obcina puste brzegi, zeby wszystkie ikony mialy podobna wielkosc
    int w = b->GetWidth(), h = b->GetHeight(), x0 = w, y0 = h, x1 = -1, y1 = -1; BitmapData d; Rect rc(0, 0, w, h); if (b->LockBits(&rc, ImageLockModeRead, PixelFormat32bppPARGB, &d) != Ok) return b;
    for (int y = 0; y < h; y++) { auto* p = (const DWORD*)((BYTE*)d.Scan0 + y * d.Stride); for (int x = 0; x < w; x++) if (p[x] >> 24 > 12) { x0 = min(x0, x); x1 = max(x1, x); y0 = min(y0, y); y1 = max(y1, y); } } b->UnlockBits(&d);
    if (x1 < 0) return b; int c = max(x1 - x0, y1 - y0) + 1; tiny = c < w * .6; if (c > w * .94 || tiny) return b;
    int cx = max(0, min(w - c, (x0 + x1 + 1 - c) / 2)), cy = max(0, min(h - c, (y0 + y1 + 1 - c) / 2)); Bitmap* r = b->Clone(cx, cy, c, c, PixelFormat32bppPARGB); if (!r || r->GetLastStatus() != Ok) { delete r; return b; } delete b; return r;
}
struct Link { ws target, args, aumid, icon; int idx = 0; };
static const PROPERTYKEY PK_AUMID = { { 0x9F4C2855, 0x9F79, 0x4B39, { 0xA8, 0xD0, 0xE1, 0xD4, 0x2D, 0xE1, 0xD5, 0xF3 } }, 5 };
static ws propStr(IPropertyStore* s, const PROPERTYKEY& k) { ws r; PROPVARIANT v; PropVariantInit(&v); if (SUCCEEDED(s->GetValue(k, &v)) && v.vt == VT_LPWSTR && v.pwszVal) r = v.pwszVal; PropVariantClear(&v); return r; }
static bool readLink(const ws& path, Link& o) {
    IShellLinkW* l = 0; if (FAILED(CoCreateInstance(CLSID_ShellLink, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&l)))) return false; bool ok = false; IPersistFile* f = 0;
    if (SUCCEEDED(l->QueryInterface(IID_PPV_ARGS(&f)))) {
        if (SUCCEEDED(f->Load(path.c_str(), STGM_READ))) {
            ok = true; wchar_t b[1024] = L""; if (l->GetPath(b, 1024, 0, 0) == S_OK) o.target = b; *b = 0; if (SUCCEEDED(l->GetArguments(b, 1024))) o.args = b; *b = 0; if (SUCCEEDED(l->GetIconLocation(b, 1024, &o.idx))) o.icon = b;
            IPropertyStore* s = 0; if (SUCCEEDED(l->QueryInterface(IID_PPV_ARGS(&s)))) { o.aumid = propStr(s, PK_AUMID); s->Release(); }
        } f->Release();
    } l->Release(); return ok;
}
static Bitmap* loadIcon(const ws& path, int s) {
    ws ext = lower(PathFindExtensionW(path.c_str())); Bitmap* r = 0;
    if (ext == L".lnk") { Link l; if (readLink(path, l)) { if (!l.icon.empty()) r = extractIcon(l.icon, l.idx, s); if (!r && lower(PathFindExtensionW(l.target.c_str())) == L".exe") r = extractIcon(l.target, 0, s); } if (r) return r; }
    if (ext == L".exe" && path.find(L"shell:") != 0) if ((r = extractIcon(path, 0, s))) return r;
    IShellItemImageFactory* f = 0; HBITMAP b = 0; bool tiny = false;
    if (SUCCEEDED(SHCreateItemFromParsingName(path.c_str(), 0, IID_PPV_ARGS(&f)))) {
        for (int z : { 256, s }) { if (SUCCEEDED(f->GetImage(SIZE{ z, z }, SIIGBF_ICONONLY, &b))) { r = bmpFrom(b); DeleteObject(b); b = 0; } if (r) { tiny = false; r = trimmed(r, tiny); } if (r && !(tiny && z == 256)) break; delete r; r = 0; } // sama mala ikona na duzym plotnie: prosimy o docelowy rozmiar
        f->Release(); }
    if (r) return resample(r, s);
    SHFILEINFOW fi = {}; if (SHGetFileInfoW(path.c_str(), 0, &fi, sizeof fi, SHGFI_ICON | SHGFI_LARGEICON) && fi.hIcon) { r = bmpFromIcon(fi.hIcon, iconPixels(fi.hIcon)); DestroyIcon(fi.hIcon); }
    return resample(r, s);
}
struct IconReq { ws key, path; int size; }; struct IconRes { ws key; Bitmap* bmp; };
static std::map<ws, Bitmap*> g_icons; static std::set<ws> g_asked; static std::deque<IconReq> g_iq; static std::mutex g_im; static std::condition_variable g_icv;
static void iconWorker() {
    CoInitializeEx(0, COINIT_APARTMENTTHREADED);
    for (;;) {
        IconReq r; { std::unique_lock<std::mutex> l(g_im); g_icv.wait(l, [] { return !g_iq.empty(); }); r = g_iq.front(); g_iq.pop_front(); }
        auto* x = new IconRes{ r.key, loadIcon(r.path, r.size) }; if (!PostMessageW(g_main, WM_ICONOK, 0, (LPARAM)x)) { delete x->bmp; delete x; }
    }
}
static Bitmap* getIcon(const ws& path, int size) {
    ws k = std::to_wstring(size) + L"|" + path; auto i = g_icons.find(k); if (i != g_icons.end()) return i->second;
    if (g_asked.insert(k).second) { { std::lock_guard<std::mutex> l(g_im); g_iq.push_back({ k, path, size }); } g_icv.notify_one(); }
    return 0;
}

// ---------- rysowanie: jednostki logiczne, skala w Graphics ----------
struct Theme { Color ink, dim, glass, solid, tile, line, hov, acc, onAcc; bool dark; int skin; Color glass2; }; static Theme g_t;
static const COLORREF ACC[] = { RGB(232, 115, 12), RGB(37, 99, 201), RGB(192, 42, 107), RGB(15, 124, 128), RGB(106, 75, 196) };
static const wchar_t* PERS = L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";
static Color argb(int a, int r, int g, int b) { return Color((BYTE)a, (BYTE)r, (BYTE)g, (BYTE)b); }
static bool sysDark() { return !regDw(PERS, L"AppsUseLightTheme", 1); }
static bool highContrast() { HIGHCONTRASTW h = { sizeof h, 0, 0 }; return SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof h, &h, 0) && (h.dwFlags & HCF_HIGHCONTRASTON); }
static void setTheme() {
    bool d = g_s.theme == 2 || (!g_s.theme && sysDark()); COLORREF a = ACC[g_s.color]; bool lite = g_s.style == ST_LITE;
    if (d) g_t = { argb(255, 243, 245, 250), argb(255, 179, 189, 208), argb(205, 24, 31, 48), argb(255, 28, 36, 54), argb(24, 255, 255, 255), argb(46, 255, 255, 255), argb(34, 255, 255, 255), Color(), Color(), true, 0, Color() };
    else g_t = { argb(255, 29, 36, 51), argb(255, 70, 81, 106), argb(205, 250, 252, 255), argb(255, 245, 247, 251), argb(lite ? 255 : 165, 255, 255, 255), argb(lite ? 40 : 215, lite ? 40 : 255, lite ? 55 : 255, lite ? 90 : 255), argb(26, 30, 45, 80), Color(), Color(), false, 0, Color() };
    if (g_s.skin && !highContrast()) { // motyw zmienia tlo, linie i kolor wyrozniony; napisy zostaja takie same, wiec sa czytelne
        const Skin& s = SKIN[g_s.skin]; COLORREF x = d ? s.d1 : s.l1, y = d ? s.d2 : s.l2; if (g_s.own) a = d ? s.ad : s.al; auto up = [&](int v) { return d ? v + 5 : v; };
        g_t.skin = g_s.skin; g_t.glass = argb(d ? 214 : 218, GetRValue(x), GetGValue(x), GetBValue(x)); g_t.glass2 = argb(d ? 214 : 218, GetRValue(y), GetGValue(y), GetBValue(y)); g_t.solid = argb(255, up(GetRValue(x)), up(GetGValue(x)), up(GetBValue(x))); if (!lite) g_t.line = argb(d ? 84 : 110, GetRValue(a), GetGValue(a), GetBValue(a));
    } else g_t.glass2 = g_t.glass;
    if (highContrast()) { auto c = [](int i) { COLORREF x = GetSysColor(i); return Color(GetRValue(x), GetGValue(x), GetBValue(x)); }; g_t.ink = g_t.dim = g_t.line = c(COLOR_WINDOWTEXT); g_t.glass = g_t.glass2 = g_t.solid = c(COLOR_WINDOW); g_t.tile = argb(0, 0, 0, 0); a = GetSysColor(COLOR_HIGHLIGHT); }
    g_t.acc = Color(GetRValue(a), GetGValue(a), GetBValue(a)); g_t.onAcc = (GetRValue(a) * 299 + GetGValue(a) * 587 + GetBValue(a) * 114) / 1000 > 135 ? Color(29, 18, 6) : Color(255, 255, 255);
}
static int CALLBACK hasFont(const LOGFONTW*, const TEXTMETRICW*, DWORD, LPARAM l) { *(bool*)l = true; return 0; }
static bool fontOk(const wchar_t* n) { bool ok = false; LOGFONTW q = {}; q.lfCharSet = DEFAULT_CHARSET; lstrcpynW(q.lfFaceName, n, LF_FACESIZE); HDC dc = GetDC(0); EnumFontFamiliesExW(dc, &q, (FONTENUMPROCW)hasFont, (LPARAM)&ok, 0); ReleaseDC(0, dc); return ok; }
struct G { // plotno: rysuje albo tylko mierzy
    Graphics& g; explicit G(Graphics& x) : g(x) {}
    static Font* font(double px, bool bold) {
        static std::map<ws, std::unique_ptr<Font>> m; ws k = std::to_wstring((int)(px * 10)) + (bold ? L"b" : L"n") + (g_lang == 13 ? L"z" : L""); auto& f = m[k];
        if (!f) { static bool semi = fontOk(L"Segoe UI Semibold"); if (g_lang == 13) f.reset(new Font(L"Microsoft YaHei UI", (REAL)px, bold ? FontStyleBold : FontStyleRegular, UnitPixel)); else if (bold && semi) f.reset(new Font(L"Segoe UI Semibold", (REAL)px, FontStyleRegular, UnitPixel)); else f.reset(new Font(L"Segoe UI", (REAL)px, bold ? FontStyleBold : FontStyleRegular, UnitPixel)); if (!f->IsAvailable()) f.reset(new Font(FontFamily::GenericSansSerif(), (REAL)px, bold ? FontStyleBold : FontStyleRegular, UnitPixel)); }
        return f.get();
    }
    static StringFormat& fmt() { static StringFormat* s = 0; if (!s) { s = new StringFormat(StringFormat::GenericTypographic()); s->SetFormatFlags((s->GetFormatFlags() | StringFormatFlagsMeasureTrailingSpaces | StringFormatFlagsNoWrap) & ~StringFormatFlagsLineLimit); s->SetTrimming(StringTrimmingEllipsisCharacter); s->SetLineAlignment(StringAlignmentCenter); } return *s; }
    double tw(const ws& s, double px, bool b = false) { RectF r; g.MeasureString(s.c_str(), -1, font(px, b), PointF(0, 0), &fmt(), &r); return r.Width + 1; }
    void text(const ws& s, double x, double y, double w, double h, double px, Color c, bool b = false, int al = 0) { // al: 0 lewo, 1 srodek, 2 prawo
        if (s.empty() || w <= 0) return; StringFormat f(&fmt()); f.SetAlignment(al == 1 ? StringAlignmentCenter : al == 2 ? StringAlignmentFar : StringAlignmentNear); SolidBrush q(c); g.DrawString(s.c_str(), -1, font(px, b), RectF((REAL)x, (REAL)y, (REAL)w, (REAL)h), &f, &q);
    }
    double fit(const ws& s, double w, double px, bool b, double lo = 9) { while (px > lo && tw(s, px, b) > w) px -= .5; return px; } // zmniejsza litery, az napis sie zmiesci
    double para(const ws& s, double x, double y, double w, double px, Color c, bool draw = true) { // akapit z zawijaniem; zwraca wysokosc
        StringFormat f(StringFormat::GenericTypographic()); RectF r; g.MeasureString(s.c_str(), -1, font(px, false), RectF(0, 0, (REAL)w, 2000), &f, &r); if (draw) { SolidBrush q(c); g.DrawString(s.c_str(), -1, font(px, false), RectF((REAL)x, (REAL)y, (REAL)w, r.Height + 4), &f, &q); } return r.Height;
    }
    void box(const ws& s, double x, double y, double w, double h, double px, Color c) { // kilka wierszy; to, co sie nie miesci, konczy sie wielokropkiem
        StringFormat f(StringFormat::GenericTypographic()); f.SetFormatFlags(f.GetFormatFlags() | StringFormatFlagsLineLimit); f.SetTrimming(StringTrimmingEllipsisWord); SolidBrush q(c); g.DrawString(s.c_str(), -1, font(px, false), RectF((REAL)x, (REAL)y, (REAL)w, (REAL)h), &f, &q);
    }
    static void rpath(GraphicsPath& p, double x, double y, double w, double h, double r) { REAL X = (REAL)x, Y = (REAL)y, W = (REAL)w, H = (REAL)h, D = (REAL)min(2 * r, min(w, h)); if (D < .5) { p.AddRectangle(RectF(X, Y, W, H)); return; } p.AddArc(X, Y, D, D, 180, 90); p.AddArc(X + W - D, Y, D, D, 270, 90); p.AddArc(X + W - D, Y + H - D, D, D, 0, 90); p.AddArc(X, Y + H - D, D, D, 90, 90); p.CloseFigure(); }
    void rr(double x, double y, double w, double h, double r, Color c) { if (!c.GetA() || w <= 0 || h <= 0) return; GraphicsPath p; rpath(p, x, y, w, h, r); SolidBrush q(c); g.FillPath(&q, &p); }
    void ring(double x, double y, double w, double h, double r, Color c, double t = 1) { GraphicsPath p; rpath(p, x + t / 2, y + t / 2, w - t, h - t, r - t / 2); Pen q(c, (REAL)t); g.DrawPath(&q, &p); }
    void img(Bitmap* b, double x, double y, double s) { if (!b) return; g.DrawImage(b, RectF((REAL)x, (REAL)y, (REAL)s, (REAL)s), 0, 0, (REAL)b->GetWidth(), (REAL)b->GetHeight(), UnitPixel); }
    void pix(Bitmap* b, double x, double y, double s, bool native = false, ImageAttributes* at = 0) { // dokladnie na pikselach ekranu, bez rozmycia
        if (!b) return; Matrix m; g.GetTransform(&m); REAL e[6]; m.GetElements(e); int t = max(1, (int)(s * e[0] + .5)), w = t, bw = (int)b->GetWidth(); if (native && bw <= t && bw >= t * .72) w = bw;
        int X = (int)floor((x + s / 2) * e[0] + e[4] - w / 2. + .5), Y = (int)floor((y + s / 2) * e[3] + e[5] - w / 2. + .5); GraphicsState st = g.Save(); g.ResetTransform(); g.SetInterpolationMode(w == bw ? InterpolationModeNearestNeighbor : InterpolationModeHighQualityBicubic); g.DrawImage(b, Rect(X, Y, w, w), 0, 0, bw, (int)b->GetHeight(), UnitPixel, at); g.Restore(st);
    }
    void mono(Bitmap* b, double x, double y, double s, Color c) { // jednobarwna ikona w kolorze napisow
        if (!b) return; ColorMatrix m = { { { 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0 }, { 0, 0, 0, 1, 0 }, { c.GetR() / 255.f, c.GetG() / 255.f, c.GetB() / 255.f, 0, 1 } } }; ImageAttributes a; a.SetColorMatrix(&m); pix(b, x, y, s, true, &a);
    }
    void icon(const char* d, double x, double y, double s, Color c, bool fill = false, double t = 2.1);
};
// Male rysunki zapisane jak w SVG, pole 24 x 24
static void svgArc(GraphicsPath& p, double x1, double y1, double rx, double ry, bool large, bool sweep, double x2, double y2) {
    if (rx <= 0 || ry <= 0) { p.AddLine((REAL)x1, (REAL)y1, (REAL)x2, (REAL)y2); return; }
    double dx = (x1 - x2) / 2, dy = (y1 - y2) / 2, l = dx * dx / (rx * rx) + dy * dy / (ry * ry); if (l > 1) { rx *= sqrt(l); ry *= sqrt(l); }
    double n = rx * rx * ry * ry - rx * rx * dy * dy - ry * ry * dx * dx, m = rx * rx * dy * dy + ry * ry * dx * dx, q = m > 0 ? sqrt(max(0., n / m)) : 0; if (large == sweep) q = -q;
    double cx = q * rx * dy / ry, cy = -q * ry * dx / rx, a1 = atan2((dy - cy) / ry, (dx - cx) / rx), a2 = atan2((-dy - cy) / ry, (-dx - cx) / rx), da = a2 - a1; const double PI2 = 6.283185307179586;
    if (sweep && da < 0) da += PI2;
    if (!sweep && da > 0) da -= PI2;
    p.AddArc((REAL)(cx + (x1 + x2) / 2 - rx), (REAL)(cy + (y1 + y2) / 2 - ry), (REAL)(2 * rx), (REAL)(2 * ry), (REAL)(a1 * 360 / PI2), (REAL)(da * 360 / PI2));
}
static void svgPath(GraphicsPath& p, const char* d) {
    double x = 0, y = 0, sx = 0, sy = 0; char c = 0; auto num = [&] { while (*d == ' ' || *d == ',') d++; char* e; double v = strtod(d, &e); if (e == d) { d += *d != 0; } else d = e; return v; };
    while (*d) {
        while (*d == ' ' || *d == ',') d++;
        if (!*d) break;
        if (isalpha((unsigned char)*d)) c = *d++;
        bool r = c >= 'a'; double ox = r ? x : 0, oy = r ? y : 0, nx = x, ny = y;
        switch (c | 32) {
        case 'm': nx = ox + num(); ny = oy + num(); p.StartFigure(); sx = nx; sy = ny; c = r ? 'l' : 'L'; break;
        case 'l': nx = ox + num(); ny = oy + num(); p.AddLine((REAL)x, (REAL)y, (REAL)nx, (REAL)ny); break;
        case 'h': nx = ox + num(); p.AddLine((REAL)x, (REAL)y, (REAL)nx, (REAL)ny); break;
        case 'v': ny = oy + num(); p.AddLine((REAL)x, (REAL)y, (REAL)nx, (REAL)ny); break;
        case 'c': { double a = ox + num(), b = oy + num(), e = ox + num(), f = oy + num(); nx = ox + num(); ny = oy + num(); p.AddBezier((REAL)x, (REAL)y, (REAL)a, (REAL)b, (REAL)e, (REAL)f, (REAL)nx, (REAL)ny); break; }
        case 'a': { double rx = num(), ry = num(); num(); bool la = num() != 0, sw = num() != 0; nx = ox + num(); ny = oy + num(); svgArc(p, x, y, rx, ry, la, sw, nx, ny); break; }
        case 'z': p.CloseFigure(); nx = sx; ny = sy; break;
        default: return;
        } x = nx; y = ny;
    }
}
inline void G::icon(const char* d, double x, double y, double s, Color c, bool fill, double t) {
    GraphicsState st = g.Save(); g.TranslateTransform((REAL)x, (REAL)y); g.ScaleTransform((REAL)(s / 24), (REAL)(s / 24)); GraphicsPath p; svgPath(p, d);
    if (fill) { SolidBrush b(c); g.FillPath(&b, &p); }
    Pen q(c, (REAL)(fill ? .8 : t)); q.SetStartCap(LineCapRound); q.SetEndCap(LineCapRound); q.SetLineJoin(LineJoinRound); g.DrawPath(&q, &p); g.Restore(st);
}
#define DOT(x, y) "M" x " " y "h.01"
static const char
    *I_SUN = "M8 12a4 4 0 1 0 8 0a4 4 0 1 0 -8 0zM12 2v2M12 20v2M2 12h2M20 12h2M5 5l1.4 1.4M17.6 17.6L19 19M5 19l1.4 -1.4M17.6 6.4L19 5", *I_CLOUD = "M7 18.5a4.5 4.5 0 0 1 0 -9a6 6 0 0 1 11.3 2a3.6 3.6 0 0 1 -.3 7z",
    *I_MOON = "M20 14.5A8.5 8.5 0 0 1 9.5 4A8.5 8.5 0 1 0 20 14.5z", *I_RAIN = "M7 15a4.5 4.5 0 0 1 0 -9a6 6 0 0 1 11.3 2a3.6 3.6 0 0 1 -.3 7zM8 18.5l-1 2.5M12.500 18.5l-1 2.5M17 18.5l-1 2.5", *I_SNOW = "M7 15a4.5 4.5 0 0 1 0 -9a6 6 0 0 1 11.3 2a3.6 3.6 0 0 1 -.3 7z" DOT("8", "19") DOT("12", "21") DOT("16", "19"),
    *I_STORM = "M7 15a4.5 4.5 0 0 1 0 -9a6 6 0 0 1 11.3 2a3.6 3.6 0 0 1 -.3 7zM13 14l-3 4h3.500l-2 4", *I_FOG = "M4 8h13M7 12h13M4 16h11M8 20h9",
    *I_WIFI = "M2.5 9a14 14 0 0 1 19 0M6 12.800a9 9 0 0 1 12 0M9.300 16.300a4 4 0 0 1 5.400 0M12 20h.01", *I_LAN = "M4 5h16v11h-16zM9 20h6M12 16v4", *I_NONET = "M4 4L20 20M6 12.800a9 9 0 0 1 5 -2.600M14.500 10.600a9 9 0 0 1 3.500 2.200M9.300 16.300a4 4 0 0 1 5.400 0M12 20h.01",
    *I_BT = "M7 7L17 17L12 21V3L17 7L7 17", *I_VOL = "M4 9.5v5h3.500L12 18.500v-13L7.500 9.500zM15.500 9a4.200 4.200 0 0 1 0 6M18.300 6.500a8 8 0 0 1 0 11", *I_VOL1 = "M4 9.5v5h3.500L12 18.500v-13L7.500 9.500zM15.500 9a4.200 4.200 0 0 1 0 6", *I_MUTE = "M4 9.5v5h3.500L12 18.500v-13L7.500 9.500zM15.500 9.500l5 5M20.500 9.500l-5 5",
    *I_HALF = "M12 5a7 7 0 1 0 0 14a7 7 0 1 0 0 -14zM12 5v14M14.200 6v12M16.500 7.800v8.400", *I_GEAR = "M4 7h8.800M17.200 7h2.800M4 17h2.800M11.200 17h8.800M12.800 7a2.200 2.200 0 1 0 4.400 0a2.200 2.200 0 1 0 -4.400 0zM6.800 17a2.200 2.200 0 1 0 4.400 0a2.200 2.200 0 1 0 -4.400 0z",
    *I_PLAY = "M8 5.500v13l10.500 -6.500z", *I_PAUSE = "M9 6v12M15 6v12", *I_NEXT = "M6 6v12l9 -6zM18 6v12", *I_PREV = "M18 6v12l-9 -6zM6 6v12", *I_UP = "M6 15l6 -6l6 6", *I_DOWN = "M6 9l6 6l6 -6", *I_LEFT = "M15 6l-6 6l6 6", *I_RIGHT = "M9 6l6 6l-6 6",
    *I_EYE = "M2.500 12C5 7.500 8.500 5.500 12 5.500C15.500 5.500 19 7.500 21.500 12C19 16.500 15.500 18.500 12 18.500C8.500 18.500 5 16.500 2.500 12zM9.500 12a2.500 2.500 0 1 0 5 0a2.500 2.500 0 1 0 -5 0z", *I_SHOT = "M4 8v-4h4M16 4h4v4M20 16v4h-4M8 20h-4v-4M9 12a3 3 0 1 0 6 0a3 3 0 1 0 -6 0z", *I_LOCK = "M6 11h12v9h-12zM8.500 11v-3a3.500 3.500 0 0 1 7 0v3", *I_BELL = "M6 16.500c1.500 -1.500 1.500 -3 1.500 -6a4.500 4.500 0 0 1 9 0c0 3 0 4.500 1.500 6zM10 19.500a2.200 2.200 0 0 0 4 0",
    *I_WIN = "M4 4h7v7h-7zM13 4h7v7h-7zM4 13h7v7h-7zM13 13h7v7h-7z", *I_CAL = "M4 6h16v14h-16zM4 10h16M8 3.500v4M16 3.500v4", *I_PIN = "M12 21c-4 -5 -6 -7.500 -6 -11a6 6 0 0 1 12 0c0 3.500 -2 6 -6 11zM9.800 10a2.200 2.200 0 1 0 4.400 0a2.200 2.200 0 1 0 -4.400 0z", *I_MAIL = "M3.500 6h17v12h-17zM3.500 7l8.500 6l8.500 -6", *I_NOTE = "M9 18v-12l10 -2v12M4 18a2.500 2.500 0 1 0 5 0a2.500 2.500 0 1 0 -5 0zM14 16a2.500 2.500 0 1 0 5 0a2.500 2.500 0 1 0 -5 0z",
    *I_GLOBE = "M3.500 12a8.500 8.500 0 1 0 17 0a8.500 8.500 0 1 0 -17 0zM3.500 12h17M12 3.500c-5 5 -5 12 0 17c5 -5 5 -12 0 -17z", *I_CHECK = "M5 12.500l4.500 4.500l9.500 -10", *I_TIMER = "M4.500 13.500a7.500 7.500 0 1 0 15 0a7.500 7.500 0 1 0 -15 0zM12 13.500v-4M9.500 2.500h5M12 2.500v3.500", *I_PEN = "M4 20l1 -4.500l11 -11l3.500 3.500l-11 11zM13.500 7l3.500 3.500", *I_MINUS = "M6 12h12", *I_PLUS = "M6 12h12M12 6v12", *I_HELP = "M3.500 12a8.500 8.500 0 1 0 17 0a8.500 8.500 0 1 0 -17 0zM9.500 9.500a2.600 2.600 0 1 1 3.700 2.400c-.8 .4 -1.200 .9 -1.200 1.800M12 17h.01", *I_CHIP = "M7 7h10v10h-10zM10 3.500v3.500M14 3.500v3.500M10 17v3.500M14 17v3.500M3.500 10h3.500M3.500 14h3.500M17 10h3.500M17 14h3.500", *I_DOTS = DOT("6", "12") DOT("12", "12") DOT("18", "12");

// Okno z przezroczystoscia na piksel
struct Layer {
    HWND h = 0; int w = 0, ht = 0; HDC dc = 0; HBITMAP bm = 0; void* bits = 0;
    bool size(int W, int H) {
        W = max(1, W); H = max(1, H); if (bm && W == w && H == ht) return true;
        if (dc) DeleteDC(dc);
        if (bm) DeleteObject(bm);
        w = W; ht = H; dc = CreateCompatibleDC(0); BITMAPINFO bi = {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), w, -ht, 1, 32, BI_RGB }; bits = 0; bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); if (!bm) return false; SelectObject(dc, bm); return true;
    }
    void draw(double k, const std::function<void(G&)>& f) {
        GdiFlush(); Bitmap b(w, ht, w * 4, PixelFormat32bppPARGB, (BYTE*)bits); Graphics g(&b); g.Clear(Color(0, 0, 0, 0)); prep(g, k); G q(g); f(q); g.Flush(FlushIntentionSync);
    }
    static void prep(Graphics& g, double k) { g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetPixelOffsetMode(PixelOffsetModeHalf); g.SetInterpolationMode(InterpolationModeHighQualityBicubic); g.SetTextRenderingHint(TextRenderingHintAntiAlias); g.ScaleTransform((REAL)k, (REAL)k); }
    void show(int x, int y, int alpha = 255) { POINT p = { x, y }, z = {}; SIZE s = { w, ht }; BLENDFUNCTION bf = { AC_SRC_OVER, 0, (BYTE)alpha, AC_SRC_ALPHA }; UpdateLayeredWindow(h, 0, &p, &s, dc, &z, 0, &bf, ULW_ALPHA); }
};
