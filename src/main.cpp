// Menu Start by Paker - klasyczne menu Start dla Windows 11 (pakersoft.com)
// Osobny proces: nie wstrzykuje kodu do explorer.exe i nie zmienia plikow systemu.
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define NOMINMAX
#define _WIN32_WINNT 0x0A00
#define NTDDI_VERSION 0x0A000006
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <shobjidl.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <powrprof.h>
#include <uiautomationclient.h>
#include <winhttp.h>
#include <mmsystem.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <sddl.h>
#include <algorithm>
using std::min; using std::max;
#include <gdiplus.h>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <memory>
#include <mutex>
#include <thread>
#include <atomic>
#include <deque>
#include <condition_variable>
#include <functional>
#include <unordered_map>
#include <cstdio>
#include <climits>
#include "paker-wersja.h"
#include "moduly.h"
#include "motywy.h"
typedef std::wstring ws;
#define VER L"0.15.0"

// ---------- jezyk ----------
enum { L_PL, L_EN, L_DE, NLANG = 14 }; // dalej jak w tools/teksty.txt; brak jezyka = angielski
static int g_lang = L_EN;
static const wchar_t* LNAME[NLANG] = { L"Polski", L"English", L"Deutsch", L"Français", L"Español", L"Italiano", L"Português", L"Nederlands", L"Čeština", L"Slovenčina", L"Українська", L"Русский", L"Türkçe", L"中文" };
static const char* LCODE[NLANG] = { "pl", "en", "de", "fr", "es", "it", "pt", "nl", "cs", "sk", "uk", "ru", "tr", "zh" };
struct Tr { const wchar_t* en; const wchar_t* t[NLANG - 2]; };
static const Tr TR[] = {
#include "i18n.inc"
};
static const wchar_t* T(const wchar_t* pl, const wchar_t* en) {
    if (g_lang == L_PL) return pl;
    if (g_lang == L_EN) return en;
    static std::unordered_map<std::wstring, const Tr*> m; if (m.empty()) for (auto& t : TR) m[t.en] = &t;
    auto i = m.find(en); return i == m.end() ? en : i->second->t[g_lang - 2];
}
static int sysLang() { switch (PRIMARYLANGID(GetUserDefaultUILanguage())) { case LANG_POLISH: return 0; case LANG_GERMAN: return 2; case LANG_FRENCH: return 3; case LANG_SPANISH: return 4; case LANG_ITALIAN: return 5; case LANG_PORTUGUESE: return 6; case LANG_DUTCH: return 7; case LANG_CZECH: return 8; case LANG_SLOVAK: return 9; case LANG_UKRAINIAN: return 10; case LANG_RUSSIAN: return 11; case LANG_TURKISH: return 12; case LANG_CHINESE: return 13; } return L_EN; }
#define APPNAME T(L"Menu Start by Paker", L"Start Menu by Paker")

enum { WM_TOGGLE = WM_APP + 1, WM_CATALOG, WM_ICON, WM_TRAY, WM_REMOTE, WM_AD, WM_RECENT, WM_RADIAL, WM_WINMENU, WM_CAPTICK };
static const ULONG_PTR INJ = 0x50414B52;

static HINSTANCE g_inst; static HWND g_main, g_menu, g_edit, g_set;
static std::atomic<bool> g_paused{ false };

// ---------- ustawienia ----------
struct Settings {
    std::atomic<int> style{ 0 }, theme{ 0 }, pos{ 0 }, big{ 1 }, winKey{ 1 }, click{ 1 }, frequent{ 1 }, store{ 1 }, size{ 0 }, allFirst{ 0 }, pwr{ 1 }, icon{ 0 }, radial{ 1 }, winMenu{ 1 }, capsule{ 0 }, zoom{ 100 }, skin{ 0 }, color{ 1 }, own{ 1 }; /* motyw i kolor: moduly.h */ // icon: ikona przy zegarze, domyslnie ukryta
    int capX = INT_MIN, capY = 0; /* srodek i gora kapsuly; INT_MIN = u gory na srodku */ int lang = 0, ad = 0, autoSet = 0; // lang: 0 = jezyk systemu, dalej numer + 1; ad = ktory program na pasku
    int right = 0x7FFF, cw = 0, ch = 0; ULONGLONG since = 0; // wlasny rozmiar; od kiedy oznaczac nowe programy
    std::vector<ws> pins; std::map<ws, int> runs; std::set<ws> hidden; bool first = true;
} g_s; static const int ZMIN = 50, ZMAX = 160; // zoom: wielkosc calego menu w procentach, zmieniana za rog

static ws lower(ws s) { if (!s.empty()) CharLowerBuffW(&s[0], (DWORD)s.size()); return s; }
static ws known(REFKNOWNFOLDERID id) { PWSTR p = 0; ws r; if (SUCCEEDED(SHGetKnownFolderPath(id, 0, 0, &p))) r = p; CoTaskMemFree(p); return r; }
static ws cfgPath() {
    ws d = known(FOLDERID_RoamingAppData) + L"\\Paker\\MenuStart";
    SHCreateDirectoryExW(0, d.c_str(), 0); return d + L"\\settings.txt";
}
static std::string u8(const ws& s) { int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), 0, 0, 0, 0); std::string r(n, 0); if (n) WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), &r[0], n, 0, 0); return r; }
static ws u16(const std::string& s) { int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), 0, 0); ws r(n, 0); if (n) MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &r[0], n); return r; }
static void saveCfg() {
    std::string o; char b[64];
    auto n = [&](const char* k, int v) { snprintf(b, 64, "%s=%d\n", k, v); o += b; };
    n("style", g_s.style); n("theme", g_s.theme); n("pos", g_s.pos); n("big", g_s.big); n("winkey", g_s.winKey); n("click", g_s.click);
    n("frequent", g_s.frequent); n("store", g_s.store); n("right", g_s.right); n("lang", g_s.lang); n("ad", g_s.ad);
    n("size", g_s.size); n("zoom", g_s.zoom); n("cw", g_s.cw); n("ch", g_s.ch); n("allfirst", g_s.allFirst); n("power", g_s.pwr); n("auto", g_s.autoSet); n("icon", g_s.icon); n("radial", g_s.radial); n("winmenu", g_s.winMenu); n("capsule", g_s.capsule); if (g_s.capX != INT_MIN) { n("capx", g_s.capX); n("capy", g_s.capY); } o += "since=" + std::to_string(g_s.since) + "\n";
    for (auto& p : g_s.pins) o += "pin=" + u8(p) + "\n";
    for (auto& p : g_s.hidden) o += "hide=" + u8(p) + "\n";
    for (auto& p : g_s.runs) { snprintf(b, 64, "run=%d|", p.second); o += b + u8(p.first) + "\n"; }
    ws path = cfgPath(), tmp = path + L".tmp"; // zapis atomowy
    HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); if (h == INVALID_HANDLE_VALUE) return;
    DWORD w = 0; BOOL ok = WriteFile(h, o.data(), (DWORD)o.size(), &w, 0) && w == o.size(); CloseHandle(h);
    if (ok) MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING);
}
static void loadCfg() {
    HANDLE h = CreateFileW(cfgPath().c_str(), GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0); if (h == INVALID_HANDLE_VALUE) return;
    std::string d(GetFileSize(h, 0), 0); DWORD r = 0; if (!d.empty()) ReadFile(h, &d[0], (DWORD)d.size(), &r, 0); CloseHandle(h);
    g_s.first = false; size_t p = 0;
    while (p < d.size()) {
        size_t e = d.find('\n', p); if (e == std::string::npos) e = d.size();
        std::string l = d.substr(p, e - p); p = e + 1; size_t q = l.find('='); if (q == std::string::npos) continue;
        std::string k = l.substr(0, q), v = l.substr(q + 1); int i = atoi(v.c_str());
        if (k == "capsule") g_s.capsule = i != 0; else if (k == "capx") g_s.capX = i; else if (k == "capy") g_s.capY = i; else if (k == "radial") g_s.radial = i != 0; else if (k == "winmenu") g_s.winMenu = i != 0; else if (k == "style") g_s.style = i == 1; else if (k == "theme") g_s.theme = max(0, min(2, i)); else if (k == "pos") g_s.pos = i == 1; else if (k == "big") g_s.big = i != 0;
        else if (k == "winkey") g_s.winKey = i != 0; else if (k == "click") g_s.click = i != 0; else if (k == "frequent") g_s.frequent = i != 0; else if (k == "store") g_s.store = i != 0;
        else if (k == "zoom") g_s.zoom = max(ZMIN, min(ZMAX, i)); else if (k == "size") g_s.size = max(0, min(2, i)); else if (k == "cw") g_s.cw = max(0, min(5000, i)); else if (k == "ch") g_s.ch = max(0, min(5000, i)); else if (k == "allfirst") g_s.allFirst = i != 0; else if (k == "power") g_s.pwr = i >= 1 && i <= 6 ? i : 1; else if (k == "auto") g_s.autoSet = i != 0; else if (k == "icon") g_s.icon = i != 0; else if (k == "since") g_s.since = strtoull(v.c_str(), 0, 10);
        else if (k == "right") g_s.right = i; else if (k == "lang") g_s.lang = max(0, min((int)NLANG, i)); else if (k == "ad") g_s.ad = max(0, i); else if (k == "pin") g_s.pins.push_back(u16(v)); else if (k == "hide") g_s.hidden.insert(u16(v));
        else if (k == "run") { size_t b = v.find('|'); if (b != std::string::npos) g_s.runs[u16(v.substr(b + 1))] = i; }
    }
}
static const wchar_t* RUNKEY = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static bool autostart() { return RegGetValueW(HKEY_CURRENT_USER, RUNKEY, L"PakerMenuStart", RRF_RT_REG_SZ, 0, 0, 0) == 0; }
static void setAutostart(bool on) {
    if (on) { wchar_t e[MAX_PATH]; GetModuleFileNameW(0, e, MAX_PATH); ws v = ws(L"\"") + e + L"\" /background"; RegSetKeyValueW(HKEY_CURRENT_USER, RUNKEY, L"PakerMenuStart", REG_SZ, v.c_str(), (DWORD)(v.size() + 1) * 2); }
    else RegDeleteKeyValueW(HKEY_CURRENT_USER, RUNKEY, L"PakerMenuStart");
}

// ---------- tekst i wyszukiwanie ----------
static ws fold(const ws& in) { // male litery, bez znakow diakrytycznych
    ws s = lower(in), o; if (s.empty()) return s;
    int n = FoldStringW(MAP_COMPOSITE, s.c_str(), (int)s.size(), 0, 0); ws t(max(n, 0), 0);
    if (n > 0) FoldStringW(MAP_COMPOSITE, s.c_str(), (int)s.size(), &t[0], n); else t = s;
    for (wchar_t c : t) { if (c >= 0x300 && c < 0x370) continue; o += c == 0x142 ? L'l' : c == 0xF8 ? L'o' : c == 0x111 ? L'd' : c; }
    return o;
}
static bool wordStart(const ws& s, size_t i) { return i == 0 || !iswalnum(s[i - 1]); }
// 0 = brak dopasowania; im wiecej, tym lepiej
static int score(const ws& name, const ws& q) {
    if (q.empty()) return 0;
    if (name == q) return 100;
    if (name.compare(0, q.size(), q) == 0) return 80;
    int best = 0;
    for (size_t p = name.find(q); p != ws::npos; p = name.find(q, p + 1)) best = max(best, wordStart(name, p) ? 60 : (q.size() > 1 ? 30 : 0));
    if (best) return best;
    ws ini; for (size_t i = 0; i < name.size(); i++) if (iswalnum(name[i]) && wordStart(name, i)) ini += name[i];
    if (q.size() > 1 && ini.compare(0, q.size(), q) == 0) return 50;
    size_t a = 0; int words = 0; // kazde slowo zapytania osobno
    while (a < q.size()) { size_t b = q.find(L' ', a); if (b == ws::npos) b = q.size(); if (b > a) { words++; if (name.find(q.substr(a, b - a)) == ws::npos) return 0; } a = b + 1; }
    return words > 1 ? 25 : 0;
}
static ws rot13(ws s) { for (auto& c : s) { if (c >= 'a' && c <= 'z') c = (c - 'a' + 13) % 26 + 'a'; else if (c >= 'A' && c <= 'Z') c = (c - 'A' + 13) % 26 + 'A'; } return s; }
static ws urlEnc(const ws& s) { std::string u = u8(s); ws r; wchar_t b[8]; for (unsigned char c : u) { if (isalnum(c)) r += c; else { swprintf(b, 8, L"%%%02X", c); r += b; } } return r; }

// ---------- katalog programow ----------
struct App { ws name, path, key, fld, aid; bool store = false; int use = 0; ULONGLONG born = 0; };
struct Node { ws name, key; std::vector<int> apps; std::vector<std::unique_ptr<Node>> sub; };
struct Catalog { std::vector<App> apps; Node root; std::map<ws, int> byKey; };
static std::shared_ptr<Catalog> g_cat = std::make_shared<Catalog>();
static std::atomic<bool> g_scanning{ false }; static DWORD g_scanTime = 0;

static ULONGLONG ft(FILETIME f) { return (ULONGLONG)f.dwHighDateTime << 32 | f.dwLowDateTime; }
static ULONGLONG nowFt() { FILETIME f; GetSystemTimeAsFileTime(&f); return ft(f); }
static bool less(const ws& a, const ws& b) { return CompareStringEx(LOCALE_NAME_USER_DEFAULT, NORM_IGNORECASE | SORT_DIGITSASNUMBERS, a.c_str(), -1, b.c_str(), -1, 0, 0, 0) == CSTR_LESS_THAN; }
static ws dispName(const ws& path, const wchar_t* fallback) {
    ws r; IShellItem* it = 0;
    if (SUCCEEDED(SHCreateItemFromParsingName(path.c_str(), 0, IID_PPV_ARGS(&it)))) { PWSTR n = 0; if (SUCCEEDED(it->GetDisplayName(SIGDN_NORMALDISPLAY, &n)) && n) r = n; CoTaskMemFree(n); it->Release(); }
    if (r.empty()) r = fallback;
    if (r.size() > 4) { ws e = lower(r.substr(r.size() - 4)); if (e == L".lnk" || e == L".url") r.resize(r.size() - 4); }
    return r;
}
static void scanDir(Catalog& c, Node& n, const ws& dir, int depth) {
    WIN32_FIND_DATAW f; HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &f); if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (f.cFileName[0] == '.' || (f.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN)) continue;
        ws p = dir + L"\\" + f.cFileName;
        if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (depth > 6 || (f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) continue;
            ws k = n.key + L"\\" + lower(f.cFileName); Node* t = 0;
            for (auto& s : n.sub) if (s->key == k) t = s.get();
            if (!t) { n.sub.push_back(std::make_unique<Node>()); t = n.sub.back().get(); t->key = k; t->name = dispName(p, f.cFileName); }
            scanDir(c, *t, p, depth + 1);
        } else {
            ws e = lower(PathFindExtensionW(f.cFileName)); if (e != L".lnk" && e != L".url" && e != L".appref-ms" && e != L".exe") continue;
            App a; a.name = dispName(p, f.cFileName); a.path = p; a.key = lower(p); a.born = ft(f.ftCreationTime); bool dup = false;
            for (int i : n.apps) if (lower(c.apps[i].name) == lower(a.name)) dup = true;
            if (dup) continue;
            n.apps.push_back((int)c.apps.size()); c.apps.push_back(a);
        }
    } while (FindNextFileW(h, &f)); FindClose(h);
}
static bool tidy(Catalog& c, Node& n) { // sortowanie, usuwanie pustych folderow
    for (size_t i = 0; i < n.sub.size();) if (!tidy(c, *n.sub[i])) n.sub.erase(n.sub.begin() + i); else i++;
    std::sort(n.sub.begin(), n.sub.end(), [](auto& a, auto& b) { return less(a->name, b->name); });
    std::sort(n.apps.begin(), n.apps.end(), [&](int a, int b) { return less(c.apps[a].name, c.apps[b].name); });
    return !n.sub.empty() || !n.apps.empty();
}
static void userAssist(Catalog& c) { // systemowe liczniki uruchomien (tylko odczyt, lokalnie)
    std::map<ws, int> m;
    const wchar_t* ks[] = { L"{F4E57C4B-2036-45F0-A9AB-443BCFE33D9F}", L"{CEBFF5CD-ACE2-4F4F-9178-9926F41749EA}" };
    for (auto k : ks) {
        HKEY h; if (RegOpenKeyExW(HKEY_CURRENT_USER, (ws(L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\UserAssist\\") + k + L"\\Count").c_str(), 0, KEY_READ, &h)) continue;
        for (DWORD i = 0;; i++) {
            wchar_t n[1024]; DWORD nl = 1024, t, dl = 256; BYTE d[256]; LONG r = RegEnumValueW(h, i, n, &nl, 0, &t, d, &dl);
            if (r == ERROR_MORE_DATA) continue;
            if (r) break;
            if (dl < 8) continue;
            int cnt; memcpy(&cnt, d + 4, 4); if (cnt <= 0 || cnt > 1000000) continue;
            ws s = lower(rot13(n)); size_t b = s.rfind(L'\\'); if (s.find(L'!') == ws::npos && b != ws::npos) s = s.substr(b + 1);
            m[s] = max(m[s], cnt);
        } RegCloseKey(h);
    }
    for (auto& a : c.apps) { ws k = a.store ? lower(a.path) : lower(PathFindFileNameW(a.path.c_str())); auto i = m.find(k); if (i != m.end()) a.use = i->second; }
}
static std::shared_ptr<Catalog> scan() {
    auto c = std::make_shared<Catalog>();
    ws u = known(FOLDERID_Programs), a = known(FOLDERID_CommonPrograms);
    if (!u.empty()) scanDir(*c, c->root, u, 0);
    if (!a.empty() && lower(a) != lower(u)) scanDir(*c, c->root, a, 0);
    std::map<ws, ws> ids; IShellItem* f = 0; // aplikacje ze Sklepu i identyfikatory programow
    if (SUCCEEDED(SHCreateItemFromParsingName(L"shell:AppsFolder", 0, IID_PPV_ARGS(&f)))) {
        IEnumShellItems* e = 0;
        if (SUCCEEDED(f->BindToHandler(0, BHID_EnumItems, IID_PPV_ARGS(&e))) && e) {
            IShellItem* it; while (e->Next(1, &it, 0) == S_OK) {
                PWSTR n = 0, p = 0; it->GetDisplayName(SIGDN_NORMALDISPLAY, &n); it->GetDisplayName(SIGDN_PARENTRELATIVEPARSING, &p);
                if (n && p && wcschr(p, L'!')) { App x; x.name = n; x.path = p; x.key = L"app:" + lower(p); x.store = true; c->root.apps.push_back((int)c->apps.size()); c->apps.push_back(x); }
                else if (n && p) ids[fold(n)] = p;
                CoTaskMemFree(n); CoTaskMemFree(p); it->Release();
            } e->Release();
        } f->Release();
    }
    tidy(*c, c->root); userAssist(*c);
    for (size_t i = 0; i < c->apps.size(); i++) { auto& q = c->apps[i]; q.fld = fold(q.name); if (q.store) q.aid = q.path; else { auto d = ids.find(q.fld); if (d != ids.end()) q.aid = d->second; } c->byKey[c->apps[i].key] = (int)i; }
    return c;
}
static void startScan() {
    if (g_scanning.exchange(true)) return; g_scanTime = GetTickCount();
    std::thread([] { CoInitializeEx(0, COINIT_APARTMENTTHREADED); auto* p = new std::shared_ptr<Catalog>(scan()); CoUninitialize(); if (!PostMessageW(g_main, WM_CATALOG, 0, (LPARAM)p)) delete p; }).detach();
}

// ---------- ikony ----------
struct IconReq { ws key, path; int size; }; struct IconRes { ws key; HBITMAP bmp; };
static std::map<ws, HBITMAP> g_icons; static std::set<ws> g_asked;
static std::deque<IconReq> g_iq; static std::mutex g_im; static std::condition_variable g_icv;
static HBITMAP iconToBmp(HICON ic, int s) {
    BITMAPINFO bi = {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), s, -s, 1, 32, BI_RGB }; void* bits = 0;
    HDC dc = CreateCompatibleDC(0); HBITMAP b = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); if (!b) { DeleteDC(dc); return 0; }
    HGDIOBJ o = SelectObject(dc, b); memset(bits, 0, s * s * 4); DrawIconEx(dc, 0, 0, ic, s, s, 0, 0, DI_NORMAL); GdiFlush(); SelectObject(dc, o); DeleteDC(dc);
    DWORD* p = (DWORD*)bits; bool al = false; for (int i = 0; i < s * s; i++) if (p[i] >> 24) { al = true; break; }
    if (!al) for (int i = 0; i < s * s; i++) if (p[i]) p[i] |= 0xFF000000;
    return b;
}
static int bmpKind(HBITMAP b) { // 0 pusta, 1 bez kanalu alfa, 2 prawidlowa, -1 nie 32-bitowa
    BITMAP m; if (!GetObjectW(b, sizeof m, &m)) return 0; if (m.bmBitsPixel != 32) return -1; int w = m.bmWidth, h = abs(m.bmHeight); std::vector<DWORD> v(w * h); BITMAPINFO bi = {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB };
    HDC dc = GetDC(0); GetDIBits(dc, b, 0, h, v.data(), &bi, DIB_RGB_COLORS); ReleaseDC(0, dc); int k = 0; for (DWORD x : v) { if (x >> 24) return 2; if (x) k = 1; } return k;
}
static bool iconOk(HBITMAP b) { // czy cos na niej widac; niektore pliki oddaja ikone prawie calkiem przezroczysta
    BITMAP m; if (!b || !GetObjectW(b, sizeof m, &m) || m.bmBitsPixel != 32) return false; int w = m.bmWidth, h = abs(m.bmHeight), n = 0; std::vector<DWORD> v(w * h); BITMAPINFO bi = {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB };
    HDC dc = GetDC(0); GetDIBits(dc, b, 0, h, v.data(), &bi, DIB_RGB_COLORS); ReleaseDC(0, dc); for (DWORD x : v) n += x >> 24 > 40; return n * 50 >= w * h;
}
static HBITMAP premul(HBITMAP b) { // Windows oddaje czesc ikon z prosta alfa; bez przeliczenia krawedzie sa poszarpane
    BITMAP m; if (!b || !GetObjectW(b, sizeof m, &m) || m.bmBitsPixel != 32) return b; int w = m.bmWidth, h = abs(m.bmHeight); std::vector<DWORD> v(w * h); BITMAPINFO bi = {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB };
    HDC dc = GetDC(0); GetDIBits(dc, b, 0, h, v.data(), &bi, DIB_RGB_COLORS); bool straight = false; for (DWORD x : v) { DWORD al = x >> 24; if ((x & 255) > al || (x >> 8 & 255) > al || (x >> 16 & 255) > al) { straight = true; break; } }
    if (straight) { for (DWORD& x : v) { DWORD al = x >> 24; x = al << 24 | ((x >> 16 & 255) * al / 255) << 16 | ((x >> 8 & 255) * al / 255) << 8 | (x & 255) * al / 255; } void* bits = 0; HBITMAP n = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); if (n) { memcpy(bits, v.data(), v.size() * 4); DeleteObject(b); b = n; } }
    ReleaseDC(0, dc); return b;
}
static HBITMAP extractIcon(const ws& file, int idx, int s) { // najlepszy rozmiar prosto z pliku
    wchar_t f[MAX_PATH]; if (!ExpandEnvironmentStringsW(file.c_str(), f, MAX_PATH)) return 0; HICON ic = 0; UINT id; UINT n = PrivateExtractIconsW(f, idx, s, s, &ic, &id, 1, 0); if (n == 0 || n == 0xFFFFFFFF || !ic) return 0;
    ICONINFO ii = {}; HBITMAP b = 0; if (GetIconInfo(ic, &ii)) { if (ii.hbmColor && bmpKind(ii.hbmColor) == 2) { b = (HBITMAP)CopyImage(ii.hbmColor, IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION); b = premul(b); } if (ii.hbmColor) DeleteObject(ii.hbmColor); if (ii.hbmMask) DeleteObject(ii.hbmMask); }
    if (!b) b = iconToBmp(ic, s); DestroyIcon(ic); return b;
}
static HBITMAP goodIcon(const ws& file, int idx, int s) { // gdy ikona w zadanym rozmiarze jest pusta, bierzemy inny rozmiar z pliku i zmniejszamy
    HBITMAP b = extractIcon(file, idx, s); if (iconOk(b)) return b;
    if (b) DeleteObject(b);
    for (int z : { 48, 256, 32, 16 }) { b = extractIcon(file, idx, z); if (!iconOk(b)) { if (b) DeleteObject(b); continue; }
        BITMAPINFO bi = {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), s, -s, 1, 32, BI_RGB }; void *to = 0; HDC dc = GetDC(0); HBITMAP r = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &to, 0, 0); BITMAP m; GetObjectW(b, sizeof m, &m); int w = m.bmWidth, h = abs(m.bmHeight); std::vector<DWORD> v(w * h); BITMAPINFO bv = bi; bv.bmiHeader.biWidth = w; bv.bmiHeader.biHeight = -h; GetDIBits(dc, b, 0, h, v.data(), &bv, DIB_RGB_COLORS); ReleaseDC(0, dc); DeleteObject(b); if (!r) return 0;
        { using namespace Gdiplus; Bitmap a(w, h, w * 4, PixelFormat32bppPARGB, (BYTE*)v.data()), c(s, s, s * 4, PixelFormat32bppPARGB, (BYTE*)to); Graphics g(&c); g.SetInterpolationMode(InterpolationModeHighQualityBicubic); g.SetPixelOffsetMode(PixelOffsetModeHalf); g.DrawImage(&a, Rect(0, 0, s, s), 0, 0, w, h, UnitPixel); } return r; }
    return 0;
}
static HBITMAP linkIcon(const ws& path, int s) {
    HBITMAP b = 0; IShellLinkW* l = 0; if (FAILED(CoCreateInstance(CLSID_ShellLink, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&l)))) return 0;
    IPersistFile* f = 0; if (SUCCEEDED(l->QueryInterface(IID_PPV_ARGS(&f)))) { if (SUCCEEDED(f->Load(path.c_str(), STGM_READ))) { wchar_t ip[MAX_PATH] = {}, tg[MAX_PATH] = {}; int ix = 0; l->GetIconLocation(ip, MAX_PATH, &ix); if (ip[0]) b = goodIcon(ip, ix, s); if (!b && l->GetPath(tg, MAX_PATH, 0, 0) == S_OK && lower(PathFindExtensionW(tg)) == L".exe") b = goodIcon(tg, 0, s); } f->Release(); } l->Release(); return b;
}
static HBITMAP loadIcon(const ws& path, int s) {
    if (path.compare(0, 4, L"res:") == 0) { size_t q = path.find(L'|'); return extractIcon(L"%SystemRoot%\\System32\\" + path.substr(4, q - 4), _wtoi(path.c_str() + q + 1), s); }
    if (lower(PathFindExtensionW(path.c_str())) == L".lnk") if (HBITMAP l = linkIcon(path, s)) return l;
    IShellItemImageFactory* f = 0; HBITMAP b = 0;
    if (SUCCEEDED(SHCreateItemFromParsingName(path.c_str(), 0, IID_PPV_ARGS(&f)))) { if (FAILED(f->GetImage(SIZE{ s, s }, SIIGBF_ICONONLY, &b))) b = 0; f->Release(); }
    if (b && bmpKind(b) == 2 && iconOk(b)) return premul(b);
    if (b) DeleteObject(b); // stare ikony bez przezroczystosci rysujemy inna droga
    b = 0; SHFILEINFOW fi = {}; if (SHGetFileInfoW(path.c_str(), 0, &fi, sizeof fi, SHGFI_ICON | (s > 20 ? SHGFI_LARGEICON : SHGFI_SMALLICON)) && fi.hIcon) { b = iconToBmp(fi.hIcon, s); DestroyIcon(fi.hIcon); }
    return b;
}
static void iconWorker() {
    CoInitializeEx(0, COINIT_APARTMENTTHREADED);
    for (;;) {
        IconReq r; { std::unique_lock<std::mutex> l(g_im); g_icv.wait(l, [] { return !g_iq.empty(); }); r = g_iq.front(); g_iq.pop_front(); }
        auto* x = new IconRes{ r.key, loadIcon(r.path, r.size) }; if (!PostMessageW(g_main, WM_ICON, 0, (LPARAM)x)) { if (x->bmp) DeleteObject(x->bmp); delete x; }
    }
}
static HBITMAP getIcon(const ws& path, int size) {
    ws k = std::to_wstring(size) + L"|" + path; auto i = g_icons.find(k); static std::map<ws, ULONGLONG> again;
    if (i != g_icons.end() && !i->second) { ULONGLONG &t = again[k], now = GetTickCount64(); if (now - t > 15000) { t = now; g_icons.erase(i); g_asked.erase(k); i = g_icons.end(); } } // nie udalo sie, np. program sie wlasnie aktualizowal: probujemy jeszcze raz
    if (i != g_icons.end()) return i->second;
    if (g_asked.insert(k).second) { { std::lock_guard<std::mutex> l(g_im); g_iq.push_back({ k, path, size }); } g_icv.notify_one(); }
    return 0;
}
static ws iconPath(const App& a) { return a.store ? L"shell:AppsFolder\\" + a.path : a.path; }

// ---------- uruchamianie ----------
static void run(ws file, ws verb = L"", ws args = L"") {
    AllowSetForegroundWindow(ASFW_ANY);
    std::thread([=] {
        CoInitializeEx(0, COINIT_APARTMENTTHREADED);
        SHELLEXECUTEINFOW s = { sizeof s }; s.fMask = SEE_MASK_NOASYNC; s.lpFile = file.c_str(); s.nShow = SW_SHOWNORMAL;
        if (!verb.empty()) s.lpVerb = verb.c_str();
        if (!args.empty()) s.lpParameters = args.c_str();
        ws home = known(FOLDERID_Profile); s.lpDirectory = home.c_str();
        ShellExecuteExW(&s); CoUninitialize(); }).detach();
}
static void runApp(const App& a, bool admin = false) { g_s.runs[a.key]++; g_s.hidden.erase(a.key); saveCfg(); run(iconPath(a), admin && !a.store ? L"runas" : L""); }
static void openLocation(ws lnk) {
    std::thread([=] {
        CoInitializeEx(0, COINIT_APARTMENTTHREADED); ws t = lnk; IShellLinkW* l = 0;
        if (SUCCEEDED(CoCreateInstance(CLSID_ShellLink, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&l)))) {
            IPersistFile* f = 0; if (SUCCEEDED(l->QueryInterface(IID_PPV_ARGS(&f)))) { wchar_t b[MAX_PATH] = {}; if (SUCCEEDED(f->Load(lnk.c_str(), STGM_READ)) && l->GetPath(b, MAX_PATH, 0, 0) == S_OK && PathFileExistsW(b)) t = b; f->Release(); } l->Release();
        }
        PIDLIST_ABSOLUTE p = ILCreateFromPathW(t.c_str()); if (p) { SHOpenFolderAndSelectItems(p, 0, 0, 0); ILFree(p); } CoUninitialize(); }).detach();
}
// ---------- ostatnie pliki (tylko odczyt list Windows) ----------
struct Rec { ws name, path; }; static std::vector<Rec> g_rec; // watek glowny
static bool localFile(const ws& p) { return p.size() > 2 && p[1] == L':' && GetDriveTypeW(p.substr(0, 2).append(L"\\").c_str()) == DRIVE_FIXED; } // dyskow sieciowych nie sprawdzamy: moga zawiesic menu
static ws fileIcon(const ws& p) { return localFile(p) ? p : L"res:shell32.dll|0"; }
static ws shortName(ws n) { if (n.size() > 56) n = n.substr(0, 36) + L"…" + n.substr(n.size() - 18); return n; }
static bool readLink(const ws& lnk, ws& path, bool& dir, ws* args = 0) {
    IShellLinkW* l = 0; bool ok = false; if (FAILED(CoCreateInstance(CLSID_ShellLink, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&l)))) return false;
    IPersistFile* f = 0; if (SUCCEEDED(l->QueryInterface(IID_PPV_ARGS(&f)))) { wchar_t b[MAX_PATH] = {}; WIN32_FIND_DATAW d = {}; if (SUCCEEDED(f->Load(lnk.c_str(), STGM_READ)) && l->GetPath(b, MAX_PATH, &d, 0) == S_OK && b[0]) { path = b; dir = d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY; ok = true; if (args) { wchar_t a[1024] = {}; l->GetArguments(a, 1024); *args = a; } } f->Release(); } l->Release(); return ok;
}
static std::vector<Rec> readRecent(size_t lim) {
    std::vector<Rec> r; std::vector<std::pair<ULONGLONG, ws>> v; ws d = known(FOLDERID_Recent); if (d.empty()) return r; WIN32_FIND_DATAW f; HANDLE h = FindFirstFileW((d + L"\\*.lnk").c_str(), &f); if (h == INVALID_HANDLE_VALUE) return r;
    do v.push_back({ ft(f.ftLastWriteTime), d + L"\\" + f.cFileName }); while (FindNextFileW(h, &f)); FindClose(h); std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.first > b.first; });
    std::set<ws> seen; for (size_t i = 0; i < v.size() && i < 200 && r.size() < lim; i++) { ws p; bool dir = false; if (!readLink(v[i].second, p, dir) || dir || !seen.insert(lower(p)).second || (localFile(p) && !PathFileExistsW(p.c_str()))) continue; r.push_back({ PathFindFileNameW(p.c_str()), p }); }
    return r;
}
static void startRecent() {
    static std::atomic<bool> busy{ false }; if (busy.exchange(true)) return;
    std::thread([] { CoInitializeEx(0, COINIT_APARTMENTTHREADED); auto* p = new std::vector<Rec>(readRecent(40)); CoUninitialize(); busy = false; if (!PostMessageW(g_main, WM_RECENT, 0, (LPARAM)p)) delete p; }).detach();
}
static void jumpList(const ws& aid, std::vector<Rec>& r) { // lista szybkiego dostepu programu
    IApplicationDocumentLists* l = 0; if (aid.empty() || FAILED(CoCreateInstance(CLSID_ApplicationDocumentLists, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&l)))) return; IObjectArray* o = 0; UINT n = 0;
    if (SUCCEEDED(l->SetAppID(aid.c_str())) && SUCCEEDED(l->GetList(ADLT_RECENT, 12, IID_PPV_ARGS(&o))) && o) {
        o->GetCount(&n); for (UINT i = 0; i < n; i++) { IShellItem* t = 0; if (FAILED(o->GetAt(i, IID_PPV_ARGS(&t))) || !t) continue; PWSTR p = 0; if (SUCCEEDED(t->GetDisplayName(SIGDN_FILESYSPATH, &p)) && p && (!localFile(p) || PathFileExistsW(p))) { const wchar_t* q = PathFindFileNameW(p); r.push_back({ *q ? q : p, p }); } CoTaskMemFree(p); t->Release(); } o->Release(); } l->Release();
}
static std::vector<Rec> appRecent(const App& a, ws& exe) { // exe: czym otworzyc plik; puste = programem domyslnym
    std::vector<Rec> r; bool dir = false; ws args; exe.clear(); if (!a.store && (!readLink(a.path, exe, dir, &args) || dir || lower(PathFindExtensionW(exe.c_str())) != L".exe")) exe.clear();
    jumpList(a.aid, r); std::set<ws> seen; for (auto& x : r) seen.insert(lower(x.path)); std::map<ws, bool> mine;
    for (auto& x : g_rec) { // ostatnie pliki, dla ktorych ten program jest domyslny
        if (r.size() >= 8) break; ws e = lower(PathFindExtensionW(x.path.c_str())); if (e.empty() || seen.count(lower(x.path))) continue; auto i = mine.find(e);
        if (i == mine.end()) { wchar_t b[1024]; DWORD n = 1024; bool m = a.store ? SUCCEEDED(AssocQueryStringW(0, ASSOCSTR_APPID, e.c_str(), 0, b, &n)) && lower(b) == lower(a.path) : !exe.empty() && SUCCEEDED(AssocQueryStringW(0, ASSOCSTR_EXECUTABLE, e.c_str(), L"open", b, &n)) && lower(b) == lower(exe); i = mine.insert({ e, m }).first; }
        if (i->second) r.push_back(x); }
    if (r.size() > 8) r.resize(8); if (!args.empty() || lower(PathFindFileNameW(exe.c_str())) == L"explorer.exe") exe.clear(); return r;
}
static bool shutPriv() {
    HANDLE t; if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &t)) return false;
    TOKEN_PRIVILEGES p = {}; p.PrivilegeCount = 1; LookupPrivilegeValueW(0, SE_SHUTDOWN_NAME, &p.Privileges[0].Luid); p.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
    BOOL ok = AdjustTokenPrivileges(t, 0, &p, 0, 0, 0) && GetLastError() == 0; CloseHandle(t); return ok;
}
enum { P_OFF = 1, P_RESTART, P_SLEEP, P_HIB, P_LOCK, P_LOGOFF };
static const wchar_t* actName(int a) { return a == P_OFF ? T(L"Zamknij system", L"Shut down") : a == P_RESTART ? T(L"Uruchom ponownie", L"Restart") : a == P_SLEEP ? T(L"Uśpij", L"Sleep") : a == P_HIB ? T(L"Hibernuj", L"Hibernate") : a == P_LOCK ? T(L"Zablokuj", L"Lock") : T(L"Wyloguj się", L"Sign out"); }
static ws powerName(int a) { return ws(T(L"Windows nie wykonał polecenia", L"Windows did not carry out the command")) + L": " + actName(a); } // tresc komunikatu, gdy Windows odmowi
static ws powerFail(const ws& r, DWORD e) { // bez T(), bo dziala tez poza glownym watkiem
    if (!e) return r;
    wchar_t b[512] = {}; DWORD k = FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, 0, e, 0, b, 512, 0); while (k && b[k - 1] <= L' ') b[--k] = 0;
    return r + L"\n\n" + b + (k ? L" (" : L"(") + std::to_wstring(e) + L")";
}
static void powerBox(const ws& t, const ws& title) { MessageBoxW(0, t.c_str(), title.c_str(), MB_OK | MB_ICONWARNING | MB_SETFOREGROUND | MB_TOPMOST); }
static void power(int a) {
    const DWORD why = SHTDN_REASON_MAJOR_OTHER | SHTDN_REASON_FLAG_PLANNED; BOOL ok = TRUE; ws title = APPNAME, name = powerName(a);
    if (a == P_OFF || a == P_RESTART || a == P_SLEEP || a == P_HIB) shutPriv();
    if (a == P_SLEEP || a == P_HIB) { // wraca dopiero po wybudzeniu
        std::thread([=] { if (!SetSuspendState(a == P_HIB, FALSE, FALSE)) { DWORD e = GetLastError(); powerBox(powerFail(name, e), title); } }).detach(); return;
    }
    SetLastError(0);
    if (a == P_LOCK) ok = LockWorkStation();
    if (a == P_LOGOFF) ok = ExitWindowsEx(EWX_LOGOFF, why);
    if (a == P_OFF) ok = ExitWindowsEx(EWX_POWEROFF | 0x00400000 /*EWX_HYBRID_SHUTDOWN*/, why);
    if (a == P_RESTART) ok = ExitWindowsEx(EWX_REBOOT, why);
    if (!ok) { ws t = powerFail(name, GetLastError()); std::thread([=] { powerBox(t, title); }).detach(); }
}

// ---------- prawa kolumna i ustawienia systemu ----------
struct Place { const wchar_t *pl, *en, *cmd; int grp; const wchar_t* icon; };
#define SETICON L"shell:AppsFolder\\windows.immersivecontrolpanel_cw5n1h2txyewy!microsoft.windows.immersivecontrolpanel"
static const Place PLACES[] = {
    { L"Dokumenty", L"Documents", L"shell:Personal", 0, 0 }, { L"Pobrane", L"Downloads", L"shell:Downloads", 0, 0 }, { L"Obrazy", L"Pictures", L"shell:My Pictures", 0, 0 },
    { L"Muzyka", L"Music", L"shell:My Music", 0, 0 }, { L"Wideo", L"Videos", L"shell:My Video", 0, 0 },
    { L"Ten komputer", L"This PC", L"shell:MyComputerFolder", 1, 0 }, { L"Sieć", L"Network", L"shell:NetworkPlacesFolder", 1, 0 },
    { L"Ustawienia", L"Settings", L"ms-settings:", 2, SETICON }, { L"Panel sterowania", L"Control Panel", L"shell:ControlPanelFolder", 2, 0 }, { L"Drukarki", L"Printers", L"ms-settings:printers", 2, L"res:shell32.dll|16" },
    { L"Menedżer zadań", L"Task Manager", L"taskmgr.exe", 3, L"res:taskmgr.exe|0" }, { L"Uruchom...", L"Run...", L"shell:::{2559a1f3-21d7-11d4-bdaf-00c04f60b9f0}", 3, L"res:shell32.dll|24" },
    { L"Ostatnie pliki", L"Recent files", L"recent:", 0, L"shell:Recent" } };
static const int NPLACES = sizeof PLACES / sizeof *PLACES; static const int PORD[] = { 0, 1, 2, 3, 4, 12, 5, 6, 7, 8, 9, 10, 11 }; // kolejnosc na ekranie; numery sa zapisane w ustawieniach
static_assert(sizeof PORD / sizeof *PORD == NPLACES, "PORD");
static const wchar_t* SYS[][4] = { // pl, en, polecenie, dodatkowe slowa
    { L"Ekran", L"Display", L"ms-settings:display", L"rozdzielczosc jasnosc monitor resolution brightness" }, { L"Dźwięk", L"Sound", L"ms-settings:sound", L"glosnosc mikrofon volume microphone" },
    { L"Powiadomienia", L"Notifications", L"ms-settings:notifications", L"" }, { L"Zasilanie i bateria", L"Power & battery", L"ms-settings:powersleep", L"uspienie sleep" },
    { L"Pamięć", L"Storage", L"ms-settings:storagesense", L"dysk miejsce disk space" }, { L"Informacje o systemie", L"About this PC", L"ms-settings:about", L"wersja nazwa komputera version" },
    { L"Bluetooth i urządzenia", L"Bluetooth & devices", L"ms-settings:bluetooth", L"" }, { L"Drukarki i skanery", L"Printers & scanners", L"ms-settings:printers", L"" },
    { L"Mysz", L"Mouse", L"ms-settings:mousetouchpad", L"" }, { L"Wi-Fi", L"Wi-Fi", L"ms-settings:network-wifi", L"siec internet" }, { L"Sieć i Internet", L"Network & internet", L"ms-settings:network", L"vpn ethernet" },
    { L"Tło pulpitu", L"Desktop background", L"ms-settings:personalization-background", L"tapeta wallpaper" }, { L"Kolory", L"Colors", L"ms-settings:colors", L"ciemny motyw dark mode" }, { L"Pasek zadań", L"Taskbar", L"ms-settings:taskbar", L"" },
    { L"Zainstalowane aplikacje", L"Installed apps", L"ms-settings:appsfeatures", L"odinstaluj programy uninstall" }, { L"Aplikacje domyślne", L"Default apps", L"ms-settings:defaultapps", L"" }, { L"Autostart", L"Startup apps", L"ms-settings:startupapps", L"" },
    { L"Data i godzina", L"Date & time", L"ms-settings:dateandtime", L"czas zegar clock" }, { L"Język i region", L"Language & region", L"ms-settings:regionlanguage", L"klawiatura keyboard" },
    { L"Twoje konto", L"Your account", L"ms-settings:yourinfo", L"" }, { L"Opcje logowania", L"Sign-in options", L"ms-settings:signinoptions", L"haslo pin password" },
    { L"Windows Update", L"Windows Update", L"ms-settings:windowsupdate", L"aktualizacje updates" }, { L"Zabezpieczenia Windows", L"Windows Security", L"windowsdefender:", L"antywirus defender firewall" },
    { L"Kopia zapasowa", L"Backup", L"ms-settings:backup", L"" }, { L"Odzyskiwanie", L"Recovery", L"ms-settings:recovery", L"reset" },
    { L"Menedżer urządzeń", L"Device Manager", L"devmgmt.msc", L"sterowniki drivers" }, { L"Zarządzanie dyskami", L"Disk Management", L"diskmgmt.msc", L"partycje partitions" },
    { L"Usługi", L"Services", L"services.msc", L"" }, { L"Podgląd zdarzeń", L"Event Viewer", L"eventvwr.msc", L"" }, { L"Połączenia sieciowe", L"Network connections", L"ncpa.cpl", L"karta sieciowa ip adapter" },
    { L"Edytor rejestru", L"Registry Editor", L"regedit.exe", L"" }, { L"Wiersz polecenia", L"Command Prompt", L"cmd.exe", L"" } };

// ---------- rysowanie ----------
struct Theme { COLORREF bg, bg2, text, dim, hover, line, accent; bool dark; } g_t;
static double g_k = 1; static int S(double v) { return (int)(v * g_k + .5); }
static HFONT g_f, g_fb, g_fs;
static DWORD regDw(const wchar_t* k, const wchar_t* v, DWORD d) { DWORD r = d, n = 4; RegGetValueW(HKEY_CURRENT_USER, k, v, RRF_RT_REG_DWORD, 0, &r, &n); return r; }
static COLORREF mix(COLORREF a, COLORREF b, double t) { auto f = [&](int x, int y) { return (int)(x + (y - x) * t + .5); }; return RGB(f(GetRValue(a), GetRValue(b)), f(GetGValue(a), GetGValue(b)), f(GetBValue(a), GetBValue(b))); }
static int g_skin; // motyw naprawde uzyty (0 przy wysokim kontrascie)
static void setTheme() {
    bool d = g_s.theme == 2 || (g_s.theme == 0 && !regDw(L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"SystemUsesLightTheme", 1));
    HIGHCONTRASTW hc = { sizeof hc, 0, 0 }; bool con = SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof hc, &hc, 0) && (hc.dwFlags & HCF_HIGHCONTRASTON); int sk = con ? 0 : (int)g_s.skin; const Skin& z = SKIN[sk];
    COLORREF ac = sk && g_s.own ? d ? z.ad : z.al : g_s.color == 1 && !sk ? d ? RGB(64, 138, 240) : RGB(29, 111, 216) : ACC[g_s.color]; g_skin = sk;
    if (d) g_t = { RGB(30,37,50), RGB(43,52,68), RGB(255,255,255), RGB(160,170,186), RGB(48,59,78), RGB(54,64,82), ac, true };
    else g_t = { RGB(255,255,255), RGB(236,240,246), RGB(30,36,43), RGB(94,106,124), RGB(233,241,251), RGB(221,227,236), ac, false };
    if (sk) { const COLORREF W = RGB(255, 255, 255); COLORREF x = d ? z.d1 : z.l1; // karta troche jasniejsza od tla motywu, napisy bez zmian
        if (d) { g_t.bg = mix(x, W, .05); g_t.bg2 = mix(x, W, .13); g_t.dim = RGB(190, 198, 212); g_t.hover = mix(g_t.bg, ac, .16); g_t.line = mix(g_t.bg, ac, .3); }
        else { g_t.bg = mix(x, W, .55); g_t.bg2 = mix(x, ac, .08); g_t.dim = RGB(78, 88, 106); g_t.hover = mix(g_t.bg, ac, .13); g_t.line = mix(x, ac, .22); } }
    else if (g_s.color != 1) { g_t.hover = mix(g_t.bg, ac, d ? .16 : .1); }
    // natywne menu (styl klasyczny, menu kontekstowe) w tym samym motywie
    static HMODULE ux = LoadLibraryExW(L"uxtheme.dll", 0, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (ux) { auto f = (int(WINAPI*)(int))(void*)GetProcAddress(ux, MAKEINTRESOURCEA(135)); auto g = (void(WINAPI*)())(void*)GetProcAddress(ux, MAKEINTRESOURCEA(136)); if (f) f(d ? 2 : 3); if (g) g(); }
}
static int CALLBACK hasFont(const LOGFONTW*, const TEXTMETRICW*, DWORD, LPARAM l) { *(bool*)l = true; return 0; }
static const wchar_t* uiFont() { static const wchar_t* f = 0; if (!f) { bool ok = false; LOGFONTW q = {}; q.lfCharSet = DEFAULT_CHARSET; lstrcpyW(q.lfFaceName, L"Segoe UI Variable Text"); HDC dc = GetDC(0); EnumFontFamiliesExW(dc, &q, hasFont, (LPARAM)&ok, 0); ReleaseDC(0, dc); f = ok ? L"Segoe UI Variable Text" : L"Segoe UI"; } return f; }
static HFONT mkFont(double px, int w) { return CreateFontW(-S(px), 0, 0, 0, w, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, g_lang == 13 ? L"Microsoft YaHei UI" : uiFont()); }
static UINT g_dpi = 96; static void setScale(UINT dpi, int zoom = 100) { g_dpi = dpi; g_k = dpi / 96.0 * zoom / 100; for (HFONT f : { g_f, g_fb, g_fs }) if (f) DeleteObject(f); g_f = mkFont(14, 400); g_fb = mkFont(15, 600); g_fs = mkFont(12, 400); }
static void rr(HDC dc, RECT r, int rad, COLORREF c) {
    using namespace Gdiplus; Graphics g(dc); g.SetSmoothingMode(SmoothingModeAntiAlias); GraphicsPath p; int d = rad * 2; REAL x = r.left, y = r.top, w = r.right - r.left - 1, h = r.bottom - r.top - 1;
    d = min(d, (int)min(w, h));
    if (d < 1) { FillRect(dc, &r, (HBRUSH)GetStockObject(DC_BRUSH)); return; }
    p.AddArc(x, y, (REAL)d, (REAL)d, 180, 90); p.AddArc(x + w - d, y, (REAL)d, (REAL)d, 270, 90); p.AddArc(x + w - d, y + h - d, (REAL)d, (REAL)d, 0, 90); p.AddArc(x, y + h - d, (REAL)d, (REAL)d, 90, 90); p.CloseFigure();
    SolidBrush b(Color(GetRValue(c), GetGValue(c), GetBValue(c))); g.FillPath(&b, &p);
}
static void lines(HDC dc, std::initializer_list<POINT> pts, COLORREF c, double w = 1.4) {
    using namespace Gdiplus; Graphics g(dc); g.SetSmoothingMode(SmoothingModeAntiAlias); Pen p(Color(GetRValue(c), GetGValue(c), GetBValue(c)), (REAL)(w * g_k)); p.SetStartCap(LineCapRound); p.SetEndCap(LineCapRound);
    std::vector<Point> v; for (auto& q : pts) v.push_back(Point(q.x, q.y)); g.DrawLines(&p, v.data(), (int)v.size());
}
static void arrow(HDC dc, int x, int y, int dir, COLORREF c) { int a = S(3), b = S(4); // 0 prawo, 1 lewo, 2 dol
    if (dir == 0) lines(dc, { {x - a / 2,y - b},{x + a,y},{x - a / 2,y + b} }, c); else if (dir == 1) lines(dc, { {x + a / 2,y - b},{x - a,y},{x + a / 2,y + b} }, c); else lines(dc, { {x - b,y - a / 2},{x,y + a},{x + b,y - a / 2} }, c); }
static void fill(HDC dc, RECT r, COLORREF c) { SetDCBrushColor(dc, c); FillRect(dc, &r, (HBRUSH)GetStockObject(DC_BRUSH)); }
static void text(HDC dc, const ws& s, RECT r, COLORREF c, HFONT f, UINT fl = DT_LEFT) { SelectObject(dc, f); SetTextColor(dc, c); SetBkMode(dc, TRANSPARENT); DrawTextW(dc, s.c_str(), (int)s.size(), &r, fl | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX); }
static int textW(HDC dc, const ws& s, HFONT f) { SelectObject(dc, f); SIZE z; GetTextExtentPoint32W(dc, s.c_str(), (int)s.size(), &z); return z.cx; }
static void bmp(HDC dc, HBITMAP b, int x, int y, int s) {
    BITMAP m; if (!b || !GetObjectW(b, sizeof m, &m)) return; HDC d = CreateCompatibleDC(dc); HGDIOBJ o = SelectObject(d, b); BLENDFUNCTION f = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    double q = min(1.0, min(s / (double)m.bmWidth, s / (double)abs(m.bmHeight))); int w = (int)(m.bmWidth * q), h = (int)(abs(m.bmHeight) * q);
    AlphaBlend(dc, x + (s - w) / 2, y + (s - h) / 2, w, h, d, 0, 0, m.bmWidth, abs(m.bmHeight), f); SelectObject(d, o); DeleteDC(d);
}
static COLORREF onAccent(COLORREF c) { return (GetRValue(c) * 299 + GetGValue(c) * 587 + GetBValue(c) * 114) / 1000 > 135 ? RGB(0, 0, 0) : RGB(255, 255, 255); }
static void paintBuf(HWND h, std::function<void(HDC, RECT)> f) {
    PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); RECT r; GetClientRect(h, &r); HDC m = CreateCompatibleDC(dc); HBITMAP b = CreateCompatibleBitmap(dc, r.right, r.bottom); HGDIOBJ o = SelectObject(m, b), fo = GetCurrentObject(m, OBJ_FONT);
    f(m, r); BitBlt(dc, 0, 0, r.right, r.bottom, m, 0, 0, SRCCOPY); SelectObject(m, fo); SelectObject(m, o); DeleteObject(b); DeleteDC(m); EndPaint(h, &ps);
}

static COLORREF accText() { return g_t.dark ? mix(g_t.accent, RGB(255, 255, 255), .55) : mix(g_t.accent, RGB(0, 0, 0), .3); } // kolor akcentu czytelny jako tekst
static void card(HDC dc, RECT r, int rad, COLORREF c) { rr(dc, r, rad, mix(g_t.line, c, .15)); int b = max(1, S(1)); InflateRect(&r, -b, -b); rr(dc, r, rad - b, c); }
static void backdrop(HDC dc, RECT r) { // miekki gradient z poswiatami; liczony raz na rozmiar i motyw
    static HBITMAP bm = 0; static int bw, bh, bd = -1; int key = g_t.dark | g_skin << 1 | (int)g_t.accent << 5; int w = r.right, h = r.bottom; HDC m = CreateCompatibleDC(dc);
    if (!bm || bw != w || bh != h || bd != key) {
        if (bm) DeleteObject(bm); bm = CreateCompatibleBitmap(dc, w, h); bw = w; bh = h; bd = key; HGDIOBJ o = SelectObject(m, bm);
        if (g_skin) { using namespace Gdiplus; Graphics g(m); g.SetSmoothingMode(SmoothingModeAntiAlias); bool d = g_t.dark; const Skin& z = SKIN[g_skin]; auto c = [](COLORREF x, int a = 255) { return Color((BYTE)a, GetRValue(x), GetGValue(x), GetBValue(x)); };
            LinearGradientBrush lb(Rect(-1, -1, w + 2, h + 2), c(d ? z.d1 : z.l1), c(d ? z.d2 : z.l2), LinearGradientModeForwardDiagonal); g.FillRectangle(&lb, 0, 0, w, h);
            { REAL R = (REAL)(.6 * max(w, h)); GraphicsPath p; p.AddEllipse((REAL)w - R, -R, 2 * R, 2 * R); PathGradientBrush b(&p); b.SetCenterColor(c(g_t.accent, d ? 56 : 48)); Color e = c(g_t.accent, 0); int n = 1; b.SetSurroundColors(&e, &n); g.FillPath(&b, &p); }
            double q = max(.5, g_k), lw = w / q, lh = h / q; g.ScaleTransform((REAL)q, (REAL)q); // wzor: gwiazdki i pasy na calosci, krajobraz na dole
            if (g_skin == SK_FAIRY) for (int i = 0; i * 84 < lh; i++) { GraphicsState st = g.Save(); g.TranslateTransform((REAL)(-i * 1040), (REAL)(i * 84)); motywWzor(g, g_skin, d, i * 1040, 0, lw, 84, lw, false); g.Restore(st); }
            else if (g_skin == SK_PAKER) motywWzor(g, g_skin, d, 0, 0, lw, lh, lw, false); else motywWzor(g, g_skin, d, 0, lh - 120, lw, 120, lw, false); }
        else { using namespace Gdiplus; Graphics g(m); bool d = g_t.dark; LinearGradientBrush lb(Rect(-1, -1, w + 2, h + 2), d ? Color(255, 22, 29, 41) : Color(255, 247, 249, 252), d ? Color(255, 17, 22, 31) : Color(255, 233, 240, 249), LinearGradientModeVertical); g.FillRectangle(&lb, 0, 0, w, h);
            auto glow = [&](double cx, double cy, double rad, Color c) { REAL R = (REAL)(rad * max(w, h)); GraphicsPath p; p.AddEllipse((REAL)(cx * w) - R, (REAL)(cy * h) - R, 2 * R, 2 * R); PathGradientBrush b(&p); b.SetCenterColor(c); Color e(0, c.GetR(), c.GetG(), c.GetB()); int n = 1; b.SetSurroundColors(&e, &n); REAL f[] = { 0, .35f, 1 }, q[] = { 0, .22f, 1 }; b.SetBlend(f, q, 3); g.FillPath(&b, &p); };
            glow(.98, .02, .55, d ? Color(120, 24, 112, 124) : Color(200, 178, 238, 236)); glow(1.0, .75, .6, d ? Color(130, 32, 74, 150) : Color(190, 186, 212, 252)); glow(.02, 1.0, .45, d ? Color(105, 160, 84, 30) : Color(170, 255, 208, 170)); glow(.0, .1, .4, d ? Color(80, 40, 84, 160) : Color(130, 196, 218, 252)); }
        SelectObject(m, o);
    }
    HGDIOBJ o = SelectObject(m, bm); BitBlt(dc, 0, 0, w, h, m, 0, 0, SRCCOPY); SelectObject(m, o); DeleteDC(m);
}

// ---------- pasek zadan ----------
struct Bar { HWND h; RECT start; }; static std::vector<Bar> g_bars; static std::mutex g_bm; static HANDLE g_bev;
static std::atomic<DWORD> g_barAsk{ 0 };
static BOOL CALLBACK enumBars(HWND h, LPARAM l) { wchar_t c[64]; GetClassNameW(h, c, 64); if (!wcscmp(c, L"Shell_TrayWnd") || !wcscmp(c, L"Shell_SecondaryTrayWnd")) ((std::vector<Bar>*)l)->push_back({ h,{} }); return TRUE; }
static void barWorker() { // szuka przycisku Start przez publiczne UI Automation
    CoInitializeEx(0, COINIT_MULTITHREADED); IUIAutomation* u = 0; CoCreateInstance(CLSID_CUIAutomation, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&u)); IUIAutomationCondition* cond = 0;
    if (u) { VARIANT v; v.vt = VT_BSTR; v.bstrVal = SysAllocString(L"StartButton"); if (FAILED(u->CreatePropertyCondition(UIA_AutomationIdPropertyId, v, &cond))) cond = 0; VariantClear(&v); }
    for (;;) {
        std::vector<Bar> n; EnumWindows(enumBars, (LPARAM)&n);
        for (auto& b : n) {
            IUIAutomationElement *e = 0, *s = 0;
            if (cond && SUCCEEDED(u->ElementFromHandle(b.h, &e)) && e) { if (SUCCEEDED(e->FindFirst(TreeScope_Descendants, cond, &s)) && s) { s->get_CurrentBoundingRectangle(&b.start); s->Release(); } e->Release(); }
            if (IsRectEmpty(&b.start)) { HWND w = FindWindowExW(b.h, 0, L"Start", 0); if (w && IsWindowVisible(w)) GetWindowRect(w, &b.start); }
            RECT t; if (!IsRectEmpty(&b.start) && GetWindowRect(b.h, &t)) { // caly naroznik ma dzialac jak przycisk
                bool hz = t.right - t.left > t.bottom - t.top;
                if (hz) { b.start.top = t.top; b.start.bottom = t.bottom; if (b.start.left - t.left < 24) b.start.left = t.left; } else { b.start.left = t.left; b.start.right = t.right; if (b.start.top - t.top < 24) b.start.top = t.top; }
            }
        }
        { std::lock_guard<std::mutex> l(g_bm); g_bars = n; }
        WaitForSingleObject(g_bev, 60000);
    }
}
// ---------- klawisz Win i klikniecia ----------
static HHOOK g_hk, g_hm; static bool g_wd, g_other, g_eatUp, g_eatMid;
static bool active() { return !g_paused && !IsHungAppWindow(g_main); } // gdy program zawiesi sie, wraca systemowe Start
static bool game() { QUERY_USER_NOTIFICATION_STATE q; return SUCCEEDED(SHQueryUserNotificationState(&q)) && q == QUNS_RUNNING_D3D_FULL_SCREEN; }
static bool dn(int v) { return GetAsyncKeyState(v) & 0x8000; }
static LRESULT CALLBACK kbHook(int c, WPARAM w, LPARAM l) {
    auto* k = (KBDLLHOOKSTRUCT*)l; if (c != HC_ACTION || k->dwExtraInfo == INJ) return CallNextHookEx(0, c, w, l);
    bool win = k->vkCode == VK_LWIN || k->vkCode == VK_RWIN, down = w == WM_KEYDOWN || w == WM_SYSKEYDOWN;
    if (win && down) { if (!dn(k->vkCode)) { g_wd = true; g_other = dn(VK_SHIFT) || dn(VK_CONTROL) || dn(VK_MENU); } }
    else if (win) {
        bool solo = g_wd && !g_other; g_wd = false;
        if (solo && g_s.winKey && active() && !dn(VK_SHIFT) && !dn(VK_CONTROL) && !dn(VK_MENU) && !game()) {
            // neutralny klawisz przed puszczeniem Win: system nie otwiera wlasnego Start
            INPUT i[3] = {}; for (auto& x : i) { x.type = INPUT_KEYBOARD; x.ki.dwExtraInfo = INJ; }
            i[0].ki.wVk = 0xE8; i[1].ki.wVk = 0xE8; i[1].ki.dwFlags = KEYEVENTF_KEYUP; i[2].ki.wVk = (WORD)k->vkCode; i[2].ki.dwFlags = KEYEVENTF_KEYUP | KEYEVENTF_EXTENDEDKEY;
            if (SendInput(3, i, sizeof(INPUT)) == 3) { PostMessageW(g_main, WM_TOGGLE, 0, 0); return 1; }
        }
    } else if (down) {
        g_other = true;
        if (k->vkCode == VK_ESCAPE && g_s.winKey && active() && dn(VK_CONTROL) && !dn(VK_SHIFT) && !dn(VK_MENU) && !dn(VK_LWIN) && !dn(VK_RWIN)) { PostMessageW(g_main, WM_TOGGLE, 0, 0); return 1; }
    }
    return CallNextHookEx(0, c, w, l);
}
static bool onStart(POINT p) {
    std::unique_lock<std::mutex> l(g_bm, std::try_to_lock); if (!l) return false;
    for (auto& b : g_bars) { RECT t; if (PtInRect(&b.start, p) && GetWindowRect(b.h, &t) && PtInRect(&t, p) && GetAncestor(WindowFromPoint(p), GA_ROOT) == b.h) return true; } return false;
}
static LRESULT CALLBACK msHook(int c, WPARAM w, LPARAM l) {
    if (c == HC_ACTION) {
        POINT p = ((MSLLHOOKSTRUCT*)l)->pt;
        if (w == WM_MOUSEMOVE) { DWORD t = GetTickCount(); if (t - g_barAsk > 400) { std::unique_lock<std::mutex> k(g_bm, std::try_to_lock); if (k) for (auto& b : g_bars) { RECT r; if (GetWindowRect(b.h, &r) && PtInRect(&r, p)) { g_barAsk = t; SetEvent(g_bev); break; } } } }
        else {
            if (w != WM_LBUTTONUP && w != WM_RBUTTONUP && w != WM_MBUTTONUP) g_other = true;
            if (w == WM_LBUTTONDOWN) { g_eatUp = false; if (g_s.click && active() && !dn(VK_SHIFT) && onStart(p)) { g_eatUp = true; PostMessageW(g_main, WM_TOGGLE, 1, MAKELPARAM(p.x, p.y)); return 1; } }
            if (w == WM_LBUTTONUP && g_eatUp) { g_eatUp = false; return 1; }
            if (w == WM_MBUTTONDOWN) { g_eatMid = false; if (g_s.radial && active() && onStart(p)) { g_eatMid = true; PostMessageW(g_main, WM_RADIAL, 0, 0); return 1; } }
            if (w == WM_MBUTTONUP && g_eatMid) { g_eatMid = false; return 1; }
        }
    } return CallNextHookEx(0, c, w, l);
}
static void hookThread() { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL); g_hk = SetWindowsHookExW(WH_KEYBOARD_LL, kbHook, g_inst, 0); g_hm = SetWindowsHookExW(WH_MOUSE_LL, msHook, g_inst, 0); MSG m; while (GetMessageW(&m, 0, 0, 0) > 0) DispatchMessageW(&m); }

// ---------- menu ----------
enum { R_APP, R_FOLDER, R_CMD, R_HEAD, R_SEP, R_NOTE };
struct Row { int kind; int app = -1; int depth = 0; ws text, cmd; Node* node = 0; int y = 0, h = 0; bool pin = false, freq = false, fresh = false; ws key, icon; };
enum { A_LIST, A_ALL, A_RIGHT, A_PWR, A_PWRMENU, A_NONE };
struct RItem { ws text, cmd; int y, h; bool head; int gapBefore; ws icon; };
static std::vector<Row> g_rows; static std::vector<RItem> g_right; static int g_area = A_NONE, g_idx, g_scroll, g_total; static bool g_all; static std::set<ws> g_open; static ws g_q;
static int W, H, LW, g_listB; static bool g_popup; static POINT g_lastPt; static DWORD g_closed; static int g_drag = -1, g_dragS;
static int g_edge = 3, g_rs; static RECT g_wa; static ws g_pk; static POINT g_pp; static bool g_pm, g_anyNew; // zmiana rozmiaru, przeciaganie przypietych
static int g_ax, g_ay, g_ad0; static DWORD g_at; // wysuwanie menu
static void hideMenu() { if (IsWindowVisible(g_menu)) { ShowWindow(g_menu, SW_HIDE); g_closed = GetTickCount(); } }
static int LT() { return S(16); } // gora listy
static bool selectable(const Row& r) { return r.kind == R_APP || r.kind == R_FOLDER || r.kind == R_CMD; }

static bool fresh(const App& a) { return a.born && g_s.since && a.born > g_s.since && nowFt() - a.born < 7ULL * 864000000000ULL && !a.use && !g_s.runs.count(a.key); } // zainstalowany w ostatnim tygodniu i jeszcze nieuruchomiony
static bool freshIn(Node& n) { for (int a : n.apps) if (fresh(g_cat->apps[a])) return true; for (auto& s : n.sub) if (freshIn(*s)) return true; return false; }
static Node* findNode(Node& n, const ws& k) { for (auto& s : n.sub) { if (s->key == k) return s.get(); if (Node* r = findNode(*s, k)) return r; } return 0; }
static void addTree(Node& n, int d) {
    for (auto& s : n.sub) { Row r{ R_FOLDER }; r.text = s->name; r.depth = d; r.node = s.get(); r.key = L"dir:" + s->key; r.fresh = freshIn(*s); g_rows.push_back(r); if (g_open.count(s->key)) addTree(*s, d + 1); }
    for (int a : n.apps) { if (g_cat->apps[a].store && !g_s.store) continue; Row r{ R_APP }; r.app = a; r.depth = d; r.text = g_cat->apps[a].name; r.key = g_cat->apps[a].key; r.fresh = fresh(g_cat->apps[a]); g_rows.push_back(r); }
}
static bool junk(const App& a) { static const wchar_t* w[] = { L"uninstall", L"odinstaluj", L"readme", L"usun " }; for (auto x : w) if (a.fld.find(x) != ws::npos) return true; return lower(a.path).find(L".url") != ws::npos; }
static ws programPath(const ws& q) { // pelna sciezka programu wpisanego w wyszukiwarke albo narzedzia Windows ("cmd", "devmgmt.msc"); pusta dla stron, folderow i stron Ustawien
    wchar_t b[MAX_PATH]; ws p; if (q.empty()) return p;
    if (q.size() > 2 && q[1] == L':' && q[2] == L'\\') { if (localFile(q) && PathFileExistsW(q.c_str()) && !PathIsDirectoryW(q.c_str())) p = q; }
    else if (q.find_first_of(L" /\\:") == ws::npos) { DWORD n = SearchPathW(0, q.c_str(), L".exe", MAX_PATH, b, 0); if (!n && q.find(L'.') != ws::npos) n = SearchPathW(0, q.c_str(), 0, MAX_PATH, b, 0); if (n && n < MAX_PATH) p = b; }
    return p;
}
static bool canAdmin(const ws& p) { static const wchar_t* x[] = { L".exe", L".bat", L".cmd", L".com", L".msc", L".cpl", L".lnk" }; ws e = lower(PathFindExtensionW(p.c_str())); for (auto i : x) if (e == i) return true; return false; } // tylko te rodzaje maja w Windows polecenie "runas"
static bool looksRunnable(const ws& q) {
    if (q.size() > 2 && q[1] == L':' && q[2] == L'\\') return PathFileExistsW(q.c_str());
    if (q.compare(0, 2, L"\\\\") == 0 || q.compare(0, 7, L"http://") == 0 || q.compare(0, 8, L"https://") == 0 || q.compare(0, 4, L"www.") == 0) return true;
    wchar_t b[MAX_PATH]; return q.find_first_of(L" /\\") == ws::npos && (SearchPathW(0, q.c_str(), L".exe", MAX_PATH, b, 0) || (q.find(L'.') != ws::npos && SearchPathW(0, q.c_str(), 0, MAX_PATH, b, 0)));
}
static void rebuild(bool keep = false) {
    ws sel = keep && g_area == A_LIST && g_idx < (int)g_rows.size() ? g_rows[g_idx].key : L""; g_rows.clear(); auto& C = *g_cat; g_anyNew = freshIn(C.root);
    if (!g_q.empty()) {
        ws q = fold(g_q); while (!q.empty() && q.back() == L' ') q.pop_back(); std::vector<std::pair<int, int>> v; std::set<ws> seen;
        for (size_t i = 0; i < C.apps.size(); i++) { auto& a = C.apps[i]; if (a.store && !g_s.store) continue; int s = score(a.fld, q); if (!s) continue; auto r = g_s.runs.find(a.key); int u = a.use + (r == g_s.runs.end() ? 0 : r->second * 3); v.push_back({ s * 100 + min(u, 900) - (junk(a) ? 3000 : 0), (int)i }); }
        std::stable_sort(v.begin(), v.end(), [&](auto& a, auto& b) { return a.first != b.first ? a.first > b.first : less(C.apps[a.second].name, C.apps[b.second].name); });
        if (!v.empty()) { Row h{ R_HEAD }; h.text = T(L"Programy", L"Programs"); g_rows.push_back(h); }
        int n = 0; for (auto& x : v) { if (!seen.insert(C.apps[x.second].fld).second) continue; Row r{ R_APP }; r.app = x.second; r.text = C.apps[x.second].name; r.key = C.apps[x.second].key; g_rows.push_back(r); if (++n == 12) break; }
        std::vector<std::pair<int, int>> m; for (int i = 0; i < (int)(sizeof SYS / sizeof *SYS); i++) { int s = score(fold(T(SYS[i][0], SYS[i][1])), q); if (!s) { int e = max(score(SYS[i][3], q), score(fold(SYS[i][1]), q)); s = e >= 60 ? 20 : 0; } if (s) m.push_back({ -s, i }); }
        std::sort(m.begin(), m.end()); if (!m.empty()) { Row h{ R_HEAD }; h.text = T(L"Ustawienia i narzędzia", L"Settings and tools"); g_rows.push_back(h); }
        for (size_t i = 0; i < m.size() && i < 6; i++) { Row r{ R_CMD }; r.text = T(SYS[m[i].second][0], SYS[m[i].second][1]); r.cmd = r.key = SYS[m[i].second][2]; g_rows.push_back(r); }
        int k = 0; for (auto& f : g_rec) { if (score(fold(f.name), q) < 25) continue; if (!k) { Row h{ R_HEAD }; h.text = T(L"Ostatnie pliki", L"Recent files"); g_rows.push_back(h); } Row r{ R_CMD }; r.text = f.name; r.cmd = f.path; r.key = L"file:" + f.path; r.icon = fileIcon(f.path); g_rows.push_back(r); if (++k == 5) break; }
        Row h{ R_HEAD }; h.text = T(L"Więcej", L"More"); g_rows.push_back(h);
        ws raw = g_q; while (!raw.empty() && raw.back() == L' ') raw.pop_back();
        if (!raw.empty() && looksRunnable(raw)) { Row r{ R_CMD }; r.text = ws(T(L"Uruchom: ", L"Run: ")) + raw; r.cmd = r.key = raw; g_rows.push_back(r); }
        Row r{ R_CMD }; r.text = ws(T(L"Szukaj w plikach: ", L"Search files: ")) + raw; r.cmd = r.key = L"search-ms:query=" + urlEnc(raw); g_rows.push_back(r);
    } else if (g_all) addTree(C.root, 0);
    else {
        std::set<ws> used;
        for (auto& p : g_s.pins) {
            if (p.compare(0, 4, L"dir:") == 0) { Node* d = findNode(C.root, p.substr(4)); if (!d) continue; Row r{ R_FOLDER }; r.text = d->name; r.node = d; r.key = p; r.pin = true; g_rows.push_back(r); if (g_open.count(d->key)) addTree(*d, 1); continue; }
            if (p.compare(0, 5, L"file:") == 0) { Row r{ R_CMD }; r.cmd = p.substr(5); r.text = PathFindFileNameW(r.cmd.c_str()); if (r.text.empty()) r.text = r.cmd; r.key = p; r.pin = true; r.icon = fileIcon(r.cmd); g_rows.push_back(r); continue; }
            auto i = C.byKey.find(p); if (i == C.byKey.end()) continue; Row r{ R_APP }; r.app = i->second; r.text = C.apps[r.app].name; r.key = p; r.pin = true; used.insert(p); g_rows.push_back(r); }
        if (g_s.frequent) {
            std::vector<std::pair<int, int>> v; for (size_t i = 0; i < C.apps.size(); i++) { auto& a = C.apps[i]; if (used.count(a.key) || g_s.hidden.count(a.key) || junk(a) || (a.store && !g_s.store)) continue; auto r = g_s.runs.find(a.key); int u = a.use + (r == g_s.runs.end() ? 0 : r->second * 3); if (u) v.push_back({ -u, (int)i }); }
            std::sort(v.begin(), v.end()); int rh = S(g_s.big ? 42 : 30), room = (g_listB - LT()) / rh - (int)g_rows.size() - 1;
            if (!v.empty() && room > 0 && !g_rows.empty()) g_rows.push_back(Row{ R_SEP });
            std::set<ws> names; for (auto& x : v) { if (room <= 0) break; if (!names.insert(C.apps[x.second].fld).second) continue; Row r{ R_APP }; r.app = x.second; r.text = C.apps[r.app].name; r.key = C.apps[r.app].key; r.freq = true; g_rows.push_back(r); room--; }
        }
        if (g_rows.empty()) { Row r{ R_NOTE }; r.text = g_scanning ? T(L"Wczytuję programy...", L"Loading programs...") : T(L"Przypnij programy prawym przyciskiem myszy.", L"Right-click a program to pin it."); g_rows.push_back(r); }
    }
    int y = 0; bool sm = !g_s.big || g_all || !g_q.empty(); for (auto& r : g_rows) { r.y = y; r.h = r.kind == R_SEP ? S(9) : r.kind == R_HEAD ? S(28) : S(sm ? 30 : 42); y += r.h; } g_total = y;
    if (!keep) { g_scroll = 0; g_area = A_NONE; if (!g_q.empty()) for (size_t i = 0; i < g_rows.size(); i++) if (selectable(g_rows[i])) { g_area = A_LIST; g_idx = (int)i; break; } }
    else if (g_area == A_LIST && !sel.empty()) { if (g_idx >= (int)g_rows.size() || g_rows[g_idx].key != sel) { g_area = A_NONE; for (size_t i = 0; i < g_rows.size(); i++) if (g_rows[i].key == sel) { g_area = A_LIST; g_idx = (int)i; break; } } } // zaznaczenie nie przeskakuje na inny program
    else if (g_area == A_LIST && (g_idx >= (int)g_rows.size() || !selectable(g_rows[g_idx]))) g_area = A_NONE;
    g_scroll = max(0, min(g_scroll, g_total - (g_listB - LT()))); InvalidateRect(g_menu, 0, 0);
}
static RECT rcAll() { return { S(14), g_listB + S(5), LW - S(10), g_listB + S(39) }; }
static RECT rcSearch() { return { S(18), H - S(56), LW - S(14), H - S(18) }; }
static RECT rcPwr() { return { LW + S(12), H - S(52), W - S(54), H - S(14) }; }
static RECT rcPwrM() { return { W - S(50), H - S(52), W - S(14), H - S(14) }; }
static RECT rcRow(const Row& r) { int y = LT() + r.y - g_scroll; return { S(14), y, LW - S(10), y + r.h }; }
static RECT rcRight(const RItem& r) { return { LW + S(10), r.y, W - S(10), r.y + r.h }; }
static void buildRight() {
    g_right.clear(); wchar_t u[256]; DWORD n = 256; ws name; HMODULE sec = LoadLibraryExW(L"secur32.dll", 0, LOAD_LIBRARY_SEARCH_SYSTEM32); // pelna nazwa uzytkownika
    if (sec) { auto f = (BOOLEAN(WINAPI*)(int, LPWSTR, PULONG))(void*)GetProcAddress(sec, "GetUserNameExW"); ULONG m = 256; if (f && f(3, u, &m) && m) name = u; FreeLibrary(sec); }
    if (name.empty()) { n = 256; if (GetUserNameW(u, &n)) name = u; }
    int y = S(12), last = 0; g_right.push_back({ name, L"shell:Profile", y, S(44), true, 0, L"" }); y += S(52);
    int cnt = 0; for (int i = 0; i < NPLACES; i++) cnt += g_s.right >> i & 1; int rh = max(S(24), min(S(32), (H - S(60) - y - S(27)) / max(1, cnt)));
    for (int i : PORD) { if (!(g_s.right >> i & 1)) continue; bool gap = PLACES[i].grp != last; last = PLACES[i].grp; if (gap) y += S(9); if (y + rh > H - S(56)) break; g_right.push_back({ T(PLACES[i].pl, PLACES[i].en), PLACES[i].cmd, y, rh, false, gap, PLACES[i].icon ? PLACES[i].icon : PLACES[i].cmd }); y += rh; }
}
static Gdiplus::Bitmap* avatar() { // zdjecie konta Windows, jesli jest
    static bool done = false; static Gdiplus::Bitmap* b = 0; if (done) return b; done = true; HANDLE t; if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &t)) return 0; BYTE u[256]; DWORD n = 0;
    if (GetTokenInformation(t, TokenUser, u, sizeof u, &n)) { LPWSTR sid = 0; if (ConvertSidToStringSidW(((TOKEN_USER*)u)->User.Sid, &sid)) { wchar_t p[MAX_PATH]; DWORD z = sizeof p; if (!RegGetValueW(HKEY_LOCAL_MACHINE, (ws(L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\AccountPicture\\Users\\") + sid).c_str(), L"Image96", RRF_RT_REG_SZ | RRF_SUBKEY_WOW6464KEY, 0, p, &z)) { auto* x = new Gdiplus::Bitmap(p); if (x->GetLastStatus() == Gdiplus::Ok && x->GetWidth()) b = x; else delete x; } LocalFree(sid); } }
    CloseHandle(t); return b;
}
static COLORREF newText() { return g_t.dark ? RGB(255, 176, 96) : g_skin ? RGB(158, 64, 0) : RGB(178, 74, 0); } // pomarancz czytelny jako tekst
static void selRow(HDC dc, RECT q, COLORREF c) { rr(dc, q, S(8), c); RECT b = { q.left + S(1), (q.top + q.bottom) / 2 - S(8), q.left + S(4), (q.top + q.bottom) / 2 + S(8) }; rr(dc, b, S(1.5), g_t.accent); }
static ws cmdIcon(const ws& c) { if (c.compare(0, 9, L"search-ms") == 0) return L"res:shell32.dll|22"; if (c.compare(0, 12, L"ms-settings:") == 0 || c == L"windowsdefender:") return SETICON; wchar_t b[MAX_PATH]; if (SearchPathW(0, c.c_str(), L".exe", MAX_PATH, b, 0)) return b; return PathFileExistsW(c.c_str()) ? c : L"res:shell32.dll|24"; }
static void paintMenu(HDC dc, RECT rc) {
    backdrop(dc, rc); card(dc, { S(8), S(8), LW - S(4), H - S(8) }, S(12), g_t.bg); COLORREF glass = mix(g_t.accent, g_t.dark ? RGB(64, 70, 86) : RGB(255, 255, 255), g_t.dark ? .8 : .82);
    IntersectClipRect(dc, 0, LT(), LW, g_listB); bool sm = !g_s.big || g_all || !g_q.empty(); int is = S(sm ? 20 : 28);
    for (size_t i = 0; i < g_rows.size(); i++) {
        auto& r = g_rows[i]; RECT q = rcRow(r); if (q.bottom < LT() || q.top > g_listB) continue; bool sel = g_area == A_LIST && g_idx == (int)i;
        if (r.kind == R_SEP) { RECT l = { S(26), q.top + r.h / 2, LW - S(22), q.top + r.h / 2 + 1 }; fill(dc, l, g_t.line); continue; }
        if (r.kind == R_HEAD) { q.left += S(10); q.top += S(4); text(dc, r.text, q, g_t.dim, g_fs); continue; }
        if (r.kind == R_NOTE) { q.left += S(10); text(dc, r.text, q, g_t.dim, g_f); continue; }
        if (sel) selRow(dc, q, g_t.hover);
        int x = q.left + S(12) + r.depth * S(18), iy = q.top + (r.h - is) / 2;
        if (r.kind == R_FOLDER) { arrow(dc, x + S(4), q.top + r.h / 2, g_open.count(r.node->key) ? 2 : 0, g_t.dim); x += S(16); static ws wf = known(FOLDERID_Windows); bmp(dc, getIcon(wf, is), x, iy, is); }
        else bmp(dc, getIcon(r.kind == R_APP ? iconPath(g_cat->apps[r.app]) : r.icon.empty() ? cmdIcon(r.cmd) : r.icon, is), x, iy, is);
        q.left = x + is + S(12); q.right -= S(8); if (r.fresh) { ws nw = T(L"Nowy", L"New"); RECT z = q; z.right -= S(6); text(dc, nw, z, newText(), g_fs, DT_RIGHT); q.right -= textW(dc, nw, g_fs) + S(14); } text(dc, r.text, q, g_t.text, g_f);
    }
    SelectClipRgn(dc, 0); int vh = g_listB - LT();
    if (g_total > vh) { int bh = max(S(30), vh * vh / g_total), by = LT() + (int)((double)(vh - bh) * g_scroll / (g_total - vh)); RECT b = { LW - S(11), by, LW - S(7), by + bh }; rr(dc, b, S(2), mix(g_t.dim, g_t.bg, .45)); }
    RECT l = { S(26), g_listB + 1, LW - S(22), g_listB + 2 }; fill(dc, l, g_t.line);
    RECT a = rcAll(); if (g_area == A_ALL) selRow(dc, a, g_t.hover); arrow(dc, a.left + S(20), (a.top + a.bottom) / 2, g_all || !g_q.empty() ? 1 : 0, g_t.text); a.left += S(38); text(dc, g_all || !g_q.empty() ? T(L"Wstecz", L"Back") : T(L"Wszystkie programy", L"All programs"), a, g_t.text, g_f); if (g_anyNew && !g_all && g_q.empty()) { a.right -= S(14); text(dc, T(L"Nowy", L"New"), a, newText(), g_fs, DT_RIGHT); }
    RECT s = rcSearch(); rr(dc, s, S(10), mix(g_t.accent, g_t.bg, .25)); RECT si = s; int bw = max(1, S(1.5)); InflateRect(&si, -bw, -bw); rr(dc, si, S(9), g_t.bg);
    { using namespace Gdiplus; Graphics g(dc); g.SetSmoothingMode(SmoothingModeAntiAlias); COLORREF c = accText(); Pen p(Color(GetRValue(c), GetGValue(c), GetBValue(c)), (REAL)(1.7 * g_k)); p.SetEndCap(LineCapRound); int cy = (s.top + s.bottom) / 2, x = s.left + S(13); g.DrawEllipse(&p, x, cy - S(6), S(10), S(10)); g.DrawLine(&p, x + S(9), cy + S(3), x + S(13), cy + S(7)); }
    for (size_t i = 0; i < g_right.size(); i++) {
        auto& r = g_right[i]; RECT q = rcRight(r); if (r.gapBefore) { RECT m = { q.left + S(10), q.top - S(5), q.right - S(10), q.top - S(5) + 1 }; fill(dc, m, mix(g_t.line, g_t.accent, .12)); }
        if (g_area == A_RIGHT && g_idx == (int)i) selRow(dc, q, glass); q.left += S(12); q.right -= S(6);
        if (r.head) {
            RECT c = { q.left - S(2), q.top + S(5), q.left + S(32), q.top + S(39) }; int d = c.right - c.left; rr(dc, { c.left - S(2), c.top - S(2), c.right + S(2), c.bottom + S(2) }, S(19), g_t.bg);
            if (auto* v = avatar()) { using namespace Gdiplus; Graphics g(dc); g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetInterpolationMode(InterpolationModeHighQualityBicubic); Bitmap t(d, d, PixelFormat32bppARGB); { Graphics k(&t); k.SetInterpolationMode(InterpolationModeHighQualityBicubic); k.DrawImage(v, Rect(0, 0, d, d)); } TextureBrush tb(&t); tb.TranslateTransform((REAL)c.left, (REAL)c.top); g.FillEllipse(&tb, c.left, c.top, d - 1, d - 1); }
            else { rr(dc, c, d / 2, g_t.accent); text(dc, r.text.empty() ? L"?" : ws(1, towupper(r.text[0])), c, onAccent(g_t.accent), g_fb, DT_CENTER); } q.left += S(42); }
        else { int z = S(20); bmp(dc, getIcon(r.icon, z), q.left, q.top + (r.h - z) / 2, z); q.left += S(32); }
        text(dc, r.text, q, g_t.text, r.head ? g_fb : g_f);
    }
    RECT p = rcPwr(), pm = rcPwrM(); bool h1 = g_area == A_PWR, h2 = g_area == A_PWRMENU; COLORREF pc = h1 ? RGB(255, 255, 255) : g_t.text; card(dc, p, S(10), h1 ? RGB(242, 101, 34) : g_t.bg); card(dc, pm, S(10), h2 ? g_t.accent : g_t.bg);
    ws pt = actName(g_s.pwr); int tw = textW(dc, pt, g_f), iw = S(14), room = p.right - p.left - S(16), gx = p.left + max(S(8), (int)(p.right - p.left - tw - iw - S(8)) / 2), cy = (p.top + p.bottom) / 2; (void)room;
    { using namespace Gdiplus; Graphics g(dc); g.SetSmoothingMode(SmoothingModeAntiAlias); COLORREF c = h1 ? pc : RGB(242, 101, 34); Pen q(Color(GetRValue(c), GetGValue(c), GetBValue(c)), (REAL)(1.7 * g_k)); q.SetStartCap(LineCapRound); q.SetEndCap(LineCapRound); g.DrawArc(&q, gx, cy - S(6), S(12), S(12), -55, 290); g.DrawLine(&q, gx + S(6), cy - S(8), gx + S(6), cy - S(1)); }
    text(dc, pt, { gx + iw + S(8), p.top, p.right - S(6), p.bottom }, pc, g_f); arrow(dc, (pm.left + pm.right) / 2, (pm.top + pm.bottom) / 2, 0, h2 ? onAccent(g_t.accent) : g_t.text);
}
static void hit(POINT p, int& ar, int& ix) {
    ar = A_NONE; ix = 0; RECT a = rcAll(), b = rcPwr(), c = rcPwrM(); if (PtInRect(&a, p)) { ar = A_ALL; return; } if (PtInRect(&b, p)) { ar = A_PWR; return; } if (PtInRect(&c, p)) { ar = A_PWRMENU; return; }
    if (p.x < LW && p.y >= LT() && p.y < g_listB) for (size_t i = 0; i < g_rows.size(); i++) { RECT r = rcRow(g_rows[i]); if (PtInRect(&r, p) && selectable(g_rows[i])) { ar = A_LIST; ix = (int)i; return; } }
    for (size_t i = 0; i < g_right.size(); i++) { RECT r = rcRight(g_right[i]); if (PtInRect(&r, p)) { ar = A_RIGHT; ix = (int)i; return; } }
}
static void ensure() { if (g_area != A_LIST) return; auto& r = g_rows[g_idx]; int v = g_listB - LT(); if (r.y < g_scroll) g_scroll = g_idx <= 1 ? 0 : r.y; if (r.y + r.h > g_scroll + v) g_scroll = r.y + r.h - v; }
static int popup(HMENU m, POINT p, UINT f = 0) { g_popup = true; int r = TrackPopupMenuEx(m, TPM_RETURNCMD | TPM_NONOTIFY | f, p.x, p.y, g_menu, 0); g_popup = false; return r; }
static HMENU powerItems() {
    HMENU m = CreatePopupMenu(); AppendMenuW(m, 0, P_LOGOFF, T(L"Wyloguj się", L"Sign out")); AppendMenuW(m, 0, P_LOCK, T(L"Zablokuj", L"Lock")); AppendMenuW(m, MF_SEPARATOR, 0, 0); AppendMenuW(m, 0, P_SLEEP, T(L"Uśpij", L"Sleep"));
    if (IsPwrHibernateAllowed()) AppendMenuW(m, 0, P_HIB, T(L"Hibernuj", L"Hibernate")); AppendMenuW(m, 0, P_RESTART, T(L"Uruchom ponownie", L"Restart")); AppendMenuW(m, 0, P_OFF, T(L"Zamknij system", L"Shut down")); return m;
}
static void powerMenu() { RECT r = rcPwrM(); MapWindowPoints(g_menu, 0, (POINT*)&r, 2); HMENU m = powerItems(); int c = popup(m, { r.left, r.top - S(4) }, TPM_BOTTOMALIGN); DestroyMenu(m); if (c) { hideMenu(); power(c); } }
static void openSettings();
static void addItem(HMENU m, UINT id, const ws& t, HMENU sub = 0, HBITMAP b = 0);
static void pinItems(HMENU m, const ws& key) {
    auto it = std::find(g_s.pins.begin(), g_s.pins.end(), key); bool pin = it != g_s.pins.end(); AppendMenuW(m, 0, 4, pin ? T(L"Odepnij od menu", L"Unpin from menu") : T(L"Przypnij do menu", L"Pin to menu"));
    if (pin && it != g_s.pins.begin()) AppendMenuW(m, 0, 5, T(L"Przenieś w górę", L"Move up")); if (pin && it + 1 != g_s.pins.end()) AppendMenuW(m, 0, 6, T(L"Przenieś w dół", L"Move down"));
}
static void pinApply(int c, const ws& key) {
    auto it = std::find(g_s.pins.begin(), g_s.pins.end(), key); bool pin = it != g_s.pins.end(); if (c == 4) { if (pin) g_s.pins.erase(it); else g_s.pins.push_back(key); } if (c == 5 && pin && it != g_s.pins.begin()) std::iter_swap(it, it - 1); if (c == 6 && pin && it + 1 != g_s.pins.end()) std::iter_swap(it, it + 1);
}
static bool appMenu(const App a, POINT pt, bool isFreq, UINT extra) { // true = menu ma sie zamknac
    ws exe; auto rec = appRecent(a, exe); HMENU m = CreatePopupMenu();
    AppendMenuW(m, 0, 1, T(L"Otwórz", L"Open")); SetMenuDefaultItem(m, 1, 0); if (!a.store) { AppendMenuW(m, 0, 2, T(L"Uruchom jako administrator", L"Run as administrator")); AppendMenuW(m, 0, 3, T(L"Otwórz lokalizację pliku", L"Open file location")); }
    if (!rec.empty()) { AppendMenuW(m, MF_SEPARATOR, 0, 0); AppendMenuW(m, MF_GRAYED, 0, T(L"Ostatnie pliki", L"Recent files")); for (size_t i = 0; i < rec.size(); i++) addItem(m, 100 + (UINT)i, shortName(rec[i].name), 0, getIcon(fileIcon(rec[i].path), S(20))); }
    AppendMenuW(m, MF_SEPARATOR, 0, 0); pinItems(m, a.key); if (isFreq) AppendMenuW(m, 0, 7, T(L"Usuń z tej listy", L"Remove from this list"));
    AppendMenuW(m, MF_SEPARATOR, 0, 0); AppendMenuW(m, 0, 8, T(L"Odinstaluj...", L"Uninstall..."));
    int c = popup(m, pt, extra); DestroyMenu(m);
    pinApply(c, a.key); if (c == 7) { g_s.hidden.insert(a.key); g_s.runs.erase(a.key); }
    if (c >= 4 && c <= 7) { saveCfg(); rebuild(true); } if (c == 1) runApp(a); if (c == 2) runApp(a, true); if (c == 3) openLocation(a.path); if (c == 8) run(L"ms-settings:appsfeatures");
    if (c >= 100) { auto& f = rec[c - 100]; if (exe.empty()) run(f.path); else run(exe, L"", L"\"" + f.path + L"\""); } return (c >= 1 && c <= 3) || c >= 8;
}
static bool rowMenu(const Row r, POINT p) {
    if (r.kind == R_APP) return appMenu(g_cat->apps[r.app], p, r.freq, 0); if (r.kind != R_FOLDER && r.kind != R_CMD) return false;
    bool file = r.kind == R_CMD && r.key.compare(0, 5, L"file:") == 0; ws path = r.kind != R_CMD ? L"" : file ? r.cmd : programPath(r.cmd), pin = r.kind == R_CMD && !file && !path.empty() ? L"file:" + path : r.key; bool adm = !path.empty() && canAdmin(path);
    HMENU m = CreatePopupMenu(); if (r.kind == R_CMD) { AppendMenuW(m, 0, 1, T(L"Otwórz", L"Open")); SetMenuDefaultItem(m, 1, 0); if (adm) AppendMenuW(m, 0, 2, T(L"Uruchom jako administrator", L"Run as administrator")); if (!path.empty()) AppendMenuW(m, 0, 3, T(L"Otwórz lokalizację pliku", L"Open file location")); }
    if (r.kind == R_FOLDER || !path.empty()) { if (r.kind == R_CMD) AppendMenuW(m, MF_SEPARATOR, 0, 0); pinItems(m, pin); } int c = popup(m, p); DestroyMenu(m);
    pinApply(c, pin); if (c >= 4) { saveCfg(); rebuild(true); } if (c == 1) run(r.cmd); if (c == 2) run(r.cmd, L"runas"); if (c == 3) openLocation(path); return c >= 1 && c <= 3;
}
// ---------- prawy przycisk na miejscach: to samo menu, ktore pokazuje Eksplorator ----------
static IContextMenu2* g_cm2; static IContextMenu3* g_cm3; // podmenu rysowane przez Windows dostaja komunikaty z menuProc
static ws menuVerb(IContextMenu* c, UINT id) { wchar_t v[128] = {}; return SUCCEEDED(c->GetCommandString(id, GCS_VERBW, 0, (LPSTR)v, 127)) ? lower(v) : L""; }
static IContextMenu* shellItems(const ws& name, HMENU m, UINT first, UINT last) {
    PIDLIST_ABSOLUTE id = 0; if (FAILED(SHParseDisplayName(name.c_str(), 0, &id, 0, 0))) return 0;
    IShellFolder* f = 0; PCUITEMID_CHILD ch = 0; IContextMenu* c = 0;
    if (SUCCEEDED(SHBindToParent(id, IID_IShellFolder, (void**)&f, &ch))) { if (FAILED(f->GetUIObjectOf(g_main, 1, &ch, IID_IContextMenu, 0, (void**)&c))) c = 0; f->Release(); } ILFree(id); if (!c) return 0;
    if (FAILED(c->QueryContextMenu(m, 0, first, last, CMF_NORMAL | (dn(VK_SHIFT) ? CMF_EXTENDEDVERBS : 0)))) { c->Release(); return 0; }
    for (int i = GetMenuItemCount(m) - 1; i >= 0; i--) { UINT x = GetMenuItemID(m, i); if (x == (UINT)-1 || x < first || x > last || (GetMenuState(m, i, MF_BYPOSITION) & MF_SEPARATOR)) continue; ws v = menuVerb(c, x - first); if (v == L"delete" || v == L"cut" || v == L"rename") DeleteMenu(m, i, MF_BYPOSITION); } // Dokumentow ani Pobranych nie usuwa sie z menu Start
    auto sep = [&](int i) { return (GetMenuState(m, i, MF_BYPOSITION) & (MF_SEPARATOR | MF_POPUP)) == MF_SEPARATOR; };
    for (int i = GetMenuItemCount(m) - 1; i >= 0; i--) if (sep(i) && (i == GetMenuItemCount(m) - 1 || i == 0 || sep(i - 1))) DeleteMenu(m, i, MF_BYPOSITION);
    return c;
}
static void recentMenu();
static bool placeMenu(const ws cmd, POINT p, UINT extra = 0) { // true = menu ma sie zamknac
    int pl = -1; for (int i = 0; i < NPLACES; i++) if (cmd == PLACES[i].cmd) pl = i; ws path = programPath(cmd); bool adm = !path.empty() && canAdmin(path), shift = dn(VK_SHIFT);
    HMENU m = CreatePopupMenu(); IContextMenu* cm = cmd.compare(0, 6, L"shell:") == 0 && cmd.compare(0, 8, L"shell:::") != 0 ? shellItems(cmd, m, 1, 0x6fff) : 0; if (cm && !GetMenuItemCount(m)) { cm->Release(); cm = 0; }
    enum { OPEN = 0x7001, ADMIN, WHERE, REMOVE };
    if (!cm) { AppendMenuW(m, 0, OPEN, T(L"Otwórz", L"Open")); SetMenuDefaultItem(m, OPEN, 0); if (adm) AppendMenuW(m, 0, ADMIN, T(L"Uruchom jako administrator", L"Run as administrator")); if (!path.empty()) AppendMenuW(m, 0, WHERE, T(L"Otwórz lokalizację pliku", L"Open file location")); }
    if (pl >= 0) { AppendMenuW(m, MF_SEPARATOR, 0, 0); AppendMenuW(m, 0, REMOVE, T(L"Usuń z tej listy", L"Remove from this list")); }
    if (cm) { cm->QueryInterface(IID_IContextMenu3, (void**)&g_cm3); if (!g_cm3) cm->QueryInterface(IID_IContextMenu2, (void**)&g_cm2); }
    int c = popup(m, p, extra); if (g_cm3) { g_cm3->Release(); g_cm3 = 0; } if (g_cm2) { g_cm2->Release(); g_cm2 = 0; }
    if (cm && c >= 1 && c <= 0x6fff) {
        hideMenu(); AllowSetForegroundWindow(ASFW_ANY); CMINVOKECOMMANDINFOEX i = {}; i.cbSize = sizeof i; i.fMask = CMIC_MASK_UNICODE | CMIC_MASK_ASYNCOK | CMIC_MASK_PTINVOKE | (shift ? CMIC_MASK_SHIFT_DOWN : 0); i.hwnd = g_main; i.lpVerb = MAKEINTRESOURCEA(c - 1); i.lpVerbW = MAKEINTRESOURCEW(c - 1); i.nShow = SW_SHOWNORMAL; i.ptInvoke = p;
        cm->InvokeCommand((CMINVOKECOMMANDINFO*)&i);
    }
    DestroyMenu(m); if (cm) cm->Release();
    if (c == OPEN) { if (cmd == L"recent:") { if (IsWindowVisible(g_menu)) { recentMenu(); return false; } run(L"shell:Recent"); } else run(cmd); } if (c == ADMIN) run(cmd, L"runas"); if (c == WHERE) openLocation(path);
    if (c == REMOVE) { g_s.right &= ~(1 << pl); saveCfg(); buildRight(); if (g_area == A_RIGHT) g_area = A_NONE; InvalidateRect(g_menu, 0, 0); if (g_set) InvalidateRect(g_set, 0, 0); return false; }
    return c != 0;
}
static void recentItems(HMENU m) { for (size_t i = 0; i < g_rec.size() && i < 15; i++) addItem(m, 500 + (UINT)i, shortName(g_rec[i].name), 0, getIcon(fileIcon(g_rec[i].path), S(20))); if (g_rec.empty()) AppendMenuW(m, MF_GRAYED, 0, T(L"(pusto)", L"(empty)")); }
static void recentMenu() {
    RECT r = rcRight(g_right[g_idx]); POINT p = { r.right, r.top }; ClientToScreen(g_menu, &p); HMENU m = CreatePopupMenu(); recentItems(m); auto rec = g_rec; int c = popup(m, p); DestroyMenu(m); if (c >= 500 && c < 500 + (int)rec.size()) { hideMenu(); run(rec[c - 500].path); }
}
static void addOwn(bool folder) { // wlasny plik lub folder w menu
    static bool busy = false; if (busy) return; busy = true; IFileOpenDialog* d = 0;
    if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&d)))) {
        DWORD o = 0; d->GetOptions(&o); d->SetOptions(o | FOS_FORCEFILESYSTEM | FOS_NODEREFERENCELINKS | (folder ? (DWORD)FOS_PICKFOLDERS : 0)); IShellItem* t = 0;
        if (d->Show(0) == S_OK && SUCCEEDED(d->GetResult(&t)) && t) { PWSTR p = 0; if (SUCCEEDED(t->GetDisplayName(SIGDN_FILESYSPATH, &p)) && p) { ws k = ws(L"file:") + p; if (std::find(g_s.pins.begin(), g_s.pins.end(), k) == g_s.pins.end()) g_s.pins.push_back(k); saveCfg(); } CoTaskMemFree(p); t->Release(); PostMessageW(g_main, WM_TOGGLE, 0, 0); } d->Release(); } busy = false;
}
static void goBack() { bool had = !g_q.empty(); g_all = had && g_s.allFirst; if (had) SetWindowTextW(g_edit, L""); rebuild(); }
static void activate(bool admin) {
    if (g_area == A_LIST) {
        Row r = g_rows[g_idx]; if (r.kind == R_FOLDER) { if (!g_open.erase(r.node->key)) g_open.insert(r.node->key); rebuild(true); return; }
        hideMenu(); if (r.kind == R_APP) runApp(g_cat->apps[r.app], admin); else run(r.cmd, admin && canAdmin(r.key.compare(0, 5, L"file:") == 0 ? r.cmd : programPath(r.cmd)) ? L"runas" : L"");
    } else if (g_area == A_ALL) { if (g_all || !g_q.empty()) goBack(); else { g_all = true; rebuild(); } }
    else if (g_area == A_RIGHT) { ws c = g_right[g_idx].cmd; if (c == L"recent:") { recentMenu(); return; } hideMenu(); run(c); } else if (g_area == A_PWR) { hideMenu(); power(g_s.pwr); } else if (g_area == A_PWRMENU) powerMenu();
}
static void move(int d) {
    if (g_area == A_RIGHT || g_area == A_PWR || g_area == A_PWRMENU) { int n = (int)g_right.size(), i = g_area == A_RIGHT ? g_idx : n; i = (i + d + n + 1) % (n + 1); if (i == n) g_area = A_PWR; else { g_area = A_RIGHT; g_idx = i; } }
    else { int n = (int)g_rows.size(), i = g_area == A_LIST ? g_idx : g_area == A_ALL ? n : (d > 0 ? -1 : n + 1); for (int k = 0; k <= n + 1; k++) { i += d; if (i < 0) i = n; if (i > n) i = 0; if (i == n) { g_area = A_ALL; break; } if (selectable(g_rows[i])) { g_area = A_LIST; g_idx = i; break; } } ensure(); }
    InvalidateRect(g_menu, 0, 0);
}
static LRESULT CALLBACK editProc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR) {
    if (m == WM_KEYDOWN) {
        bool empty = !GetWindowTextLengthW(h);
        switch (w) {
        case VK_ESCAPE: if (!empty || (g_all && !g_s.allFirst)) goBack(); else if (!g_all && g_s.allFirst) { g_all = true; rebuild(); } else hideMenu(); return 0;
        case VK_RETURN: if (g_area == A_NONE) move(1); activate(dn(VK_CONTROL) && dn(VK_SHIFT)); return 0;
        case VK_UP: move(-1); return 0; case VK_DOWN: move(1); return 0;
        case VK_PRIOR: case VK_NEXT: for (int i = 0; i < 8; i++) { int o = g_idx; if (g_area == A_LIST && ((w == VK_NEXT && o + 1 >= (int)g_rows.size()) || (w == VK_PRIOR && o == 0))) break; move(w == VK_NEXT ? 1 : -1); if (g_area == A_ALL) break; } return 0;
        case VK_TAB: g_area = g_area == A_RIGHT || g_area == A_PWR || g_area == A_PWRMENU ? A_NONE : A_RIGHT; g_idx = 0; if (g_area == A_NONE) move(1); InvalidateRect(g_menu, 0, 0); return 0;
        case VK_APPS: if (g_area == A_LIST) { RECT r = rcRow(g_rows[g_idx]); POINT p = { r.left + S(60), r.bottom }; ClientToScreen(g_menu, &p); if (rowMenu(g_rows[g_idx], p)) hideMenu(); } else if (g_area == A_RIGHT) { RECT r = rcRight(g_right[g_idx]); POINT p = { r.left + S(44), r.bottom }; ClientToScreen(g_menu, &p); if (placeMenu(g_right[g_idx].cmd, p)) hideMenu(); } return 0;
        case VK_RIGHT: if (!empty && g_area != A_PWR) break; if (g_area == A_PWR) { g_area = A_PWRMENU; InvalidateRect(g_menu, 0, 0); return 0; } if (g_area == A_LIST && g_rows[g_idx].kind == R_FOLDER && !g_open.count(g_rows[g_idx].node->key)) activate(false); else if (g_area == A_LIST || g_area == A_NONE) { g_area = A_RIGHT; g_idx = 0; } InvalidateRect(g_menu, 0, 0); return 0;
        case VK_LEFT: if (!empty) break; if (g_area == A_PWRMENU) g_area = A_PWR; else if (g_area == A_RIGHT || g_area == A_PWR) { g_area = A_NONE; move(1); } else if (g_area == A_LIST && g_rows[g_idx].kind == R_FOLDER && g_open.count(g_rows[g_idx].node->key)) activate(false); InvalidateRect(g_menu, 0, 0); return 0;
        }
    }
    if (m == WM_PAINT && !GetWindowTextLengthW(h)) { // podpowiedz czytelna takze w ciemnym motywie
        LRESULT z = DefSubclassProc(h, m, w, l); HDC dc = GetDC(h); RECT r; GetClientRect(h, &r); r.left += S(2); HideCaret(h); text(dc, T(L"Wyszukaj programy i ustawienia", L"Search programs and settings"), r, g_t.dim, g_f); SelectObject(dc, GetStockObject(SYSTEM_FONT)); ShowCaret(h); ReleaseDC(h, dc); return z; }
    if (m == WM_CHAR && (w == VK_RETURN || w == VK_ESCAPE || w == VK_TAB)) return 0;
    if (m == WM_CHAR && w == 127) { SetWindowTextW(h, L""); return 0; } // Ctrl+Backspace
    if (m == WM_MOUSEWHEEL) return SendMessageW(g_menu, m, w, l);
    return DefSubclassProc(h, m, w, l);
}
static void layoutMenu() {
    LW = W * 352 / 590; g_listB = H - S(106); RECT s = rcSearch(); int eh = S(20); SetWindowPos(g_edit, 0, s.left + S(34), (s.top + s.bottom - eh) / 2, s.right - s.left - S(44), eh, SWP_NOZORDER); buildRight();
}
static int g_lw = 590, g_lh = 640; static HBITMAP g_shot; static int g_sw0, g_sh0; static double g_z0, g_z1; static POINT g_zo; // g_lw, g_lh: wymiary bez skali; g_shot: obraz menu na czas zmiany wielkosci za rog
static int gripAt(POINT p) { int c = S(14); if ((g_edge == 2 ? p.x < c : p.x >= W - c) && (g_edge == 3 ? p.y < c : p.y >= H - c)) return 3; int b = S(6), r = 0; if (g_edge == 2 ? p.x < b : p.x >= W - b) r |= 1; if (g_edge == 3 ? p.y < b : p.y >= H - b) r |= 2; return r; } // krawedzie dalsze od paska zadan
static void zoomBegin() { // na czas przeciagania skaluje sie gotowy obraz, wiec okno idzie plynnie za mysza
    HDC sc = GetDC(g_menu), m = CreateCompatibleDC(sc); g_shot = CreateCompatibleBitmap(sc, W, H); HGDIOBJ o = SelectObject(m, g_shot), f = GetCurrentObject(m, OBJ_FONT); paintMenu(m, { 0, 0, W, H });
    { RECT s = rcSearch(); s.left += S(36); s.right -= S(10); text(m, g_q.empty() ? ws(T(L"Wyszukaj programy i ustawienia", L"Search programs and settings")) : g_q, s, g_q.empty() ? g_t.dim : g_t.text, g_f); } SelectObject(m, f); SelectObject(m, o); DeleteDC(m); ReleaseDC(g_menu, sc);
    g_sw0 = W; g_sh0 = H; g_z0 = g_z1 = g_s.zoom; GetCursorPos(&g_zo); g_zo = { (g_edge == 2 ? g_ax : g_ax + W) - g_zo.x, (g_edge == 3 ? g_ay : g_ay + H) - g_zo.y }; ShowWindow(g_edit, SW_HIDE);
}
static void zoomSet(int z) { // zawartosc rysowana od nowa w docelowej wielkosci
    int g = MulDiv(10, g_dpi, 96), r = g_ax + W, b = g_ay + H; g_s.zoom = max(ZMIN, min(ZMAX, z)); setScale(g_dpi, g_s.zoom); SendMessageW(g_edit, WM_SETFONT, (WPARAM)g_f, 0); W = min(S(g_lw), (int)(g_wa.right - g_wa.left) - 2 * g); H = min(S(g_lh), (int)(g_wa.bottom - g_wa.top) - 2 * g);
    if (g_edge == 2) g_ax = r - W; else g_ax = max((int)g_wa.left + g, min(g_ax, (int)g_wa.right - g - W)); if (g_edge == 3) g_ay = b - H; SetWindowPos(g_menu, 0, g_ax, g_ay, W, H, SWP_NOZORDER | SWP_NOACTIVATE); layoutMenu(); rebuild(true); saveCfg();
}
static void zoomEnd() { if (!g_shot) return; DeleteObject(g_shot); g_shot = 0; zoomSet((int)(g_z1 + .5)); ShowWindow(g_edit, SW_SHOWNA); if (GetForegroundWindow() == g_menu) SetFocus(g_edit); }
static void zoomTo(int w, int h, int mw, int mh) { // proporcje zostaja; liczy sie ruch wzdluz przekatnej
    double f = ((double)w * g_sw0 + (double)h * g_sh0) / ((double)g_sw0 * g_sw0 + (double)g_sh0 * g_sh0); f = min(f, min((double)mw / g_sw0, (double)mh / g_sh0)); g_z1 = max((double)ZMIN, min((double)ZMAX, g_z0 * f)); f = g_z1 / g_z0; int r = g_ax + W, b = g_ay + H;
    W = (int)(g_sw0 * f + .5); H = (int)(g_sh0 * f + .5); if (g_edge == 2) g_ax = r - W; if (g_edge == 3) g_ay = b - H; SetWindowPos(g_menu, 0, g_ax, g_ay, W, H, SWP_NOZORDER | SWP_NOACTIVATE); InvalidateRect(g_menu, 0, 0); UpdateWindow(g_menu);
}
static void zoomPaint(HDC dc, RECT r) { HDC m = CreateCompatibleDC(dc); HGDIOBJ o = SelectObject(m, g_shot); SetStretchBltMode(dc, HALFTONE); SetBrushOrgEx(dc, 0, 0, 0); StretchBlt(dc, 0, 0, r.right, r.bottom, m, 0, 0, g_sw0, g_sh0, SRCCOPY); SelectObject(m, o); DeleteDC(m); }
static void gripMark(HDC dc) { using namespace Gdiplus; bool l = g_edge == 2, t = g_edge == 3; Graphics g(dc); g.SetSmoothingMode(SmoothingModeAntiAlias); Pen p(Color(170, GetRValue(g_t.dim), GetGValue(g_t.dim), GetBValue(g_t.dim)), (REAL)(2 * g_k)); p.SetStartCap(LineCapRound); p.SetEndCap(LineCapRound); int d = S(20), i = S(4); g.DrawArc(&p, l ? i : W - i - d, t ? i : H - i - d, d, d, t ? (l ? 200 : 290) : (l ? 110 : 20), 50); }
static void resizeTo(POINT c) {
    if (g_rs == 3 && !g_shot) return; /* drugie klikniecie rogu: puszczenie przycisku niczego nie wybiera */
    if (g_rs == 3) { c.x += g_zo.x; c.y += g_zo.y; int g = MulDiv(10, g_dpi, 96), r = g_ax + W, b = g_ay + H; zoomTo(g_edge == 2 ? r - (int)c.x : (int)c.x - g_ax, g_edge == 3 ? b - (int)c.y : (int)c.y - g_ay, g_edge == 2 ? r - g_wa.left - g : g_wa.right - g - g_ax, g_edge == 3 ? b - g_wa.top - g : g_wa.bottom - g - g_ay); return; }
    int g = S(10), r = g_ax + W, b = g_ay + H, mw = g_edge == 2 ? r - g_wa.left - g : g_wa.right - g - g_ax, mh = g_edge == 3 ? b - g_wa.top - g : g_wa.bottom - g - g_ay, w = W, h = H;
    if (g_rs & 1) w = min(mw, max(S(500), g_edge == 2 ? r - (int)c.x : (int)c.x - g_ax)); if (g_rs & 2) h = min(mh, max(S(570), g_edge == 3 ? b - (int)c.y : (int)c.y - g_ay)); if (w == W && h == H) return;
    W = w; H = h; if (g_edge == 2) g_ax = r - W; if (g_edge == 3) g_ay = b - H; SetWindowPos(g_menu, 0, g_ax, g_ay, W, H, SWP_NOZORDER | SWP_NOACTIVATE); layoutMenu(); rebuild(true);
}
static bool dragPin(POINT p) { // przeciaganie przypietych pozycji mysza
    if (g_pk.empty()) return false; if (!g_pm && abs(p.x - g_pp.x) < S(5) && abs(p.y - g_pp.y) < S(5)) return true; g_pm = true; SetCursor(LoadCursorW(0, IDC_SIZENS));
    for (auto& r : g_rows) { RECT q = rcRow(r); if (!r.pin || p.y < q.top || p.y >= q.bottom || r.key == g_pk) continue; auto a = std::find(g_s.pins.begin(), g_s.pins.end(), g_pk), b = std::find(g_s.pins.begin(), g_s.pins.end(), r.key); if (a == g_s.pins.end() || b == g_s.pins.end()) break; if (a < b) std::rotate(a, a + 1, b + 1); else std::rotate(b, a, a + 1); rebuild(true); break; } return true;
}
static LRESULT CALLBACK menuProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    static HBRUSH br;
    if (m == WM_INITMENUPOPUP || m == WM_DRAWITEM || m == WM_MEASUREITEM || m == WM_MENUCHAR) { LRESULT z = 0; if (g_cm3 && SUCCEEDED(g_cm3->HandleMenuMsg2(m, w, l, &z))) return m == WM_MENUCHAR ? z : m != WM_INITMENUPOPUP; if (g_cm2 && m != WM_MENUCHAR && SUCCEEDED(g_cm2->HandleMenuMsg(m, w, l))) return m != WM_INITMENUPOPUP; }
    switch (m) {
    case WM_PAINT: paintBuf(h, [](HDC dc, RECT r) { if (g_shot) { zoomPaint(dc, r); return; } paintMenu(dc, r); gripMark(dc); }); return 0; case WM_ERASEBKGND: return 1;
    case WM_ACTIVATE: if (LOWORD(w) == WA_INACTIVE) { if (!g_popup) hideMenu(); } else SetFocus(g_edit); return 0;
    case WM_COMMAND: if (HIWORD(w) == EN_CHANGE) { wchar_t b[256]; GetWindowTextW(g_edit, b, 256); g_q = b; size_t i = g_q.find_first_not_of(L' '); g_q = i == ws::npos ? L"" : g_q.substr(i); InvalidateRect(g_edit, 0, 1); rebuild(); } return 0;
    case WM_CTLCOLOREDIT: SetTextColor((HDC)w, g_t.text); SetBkColor((HDC)w, g_t.bg); if (br) DeleteObject(br); br = CreateSolidBrush(g_t.bg); return (LRESULT)br;
    case WM_MOUSEMOVE: {
        POINT p = { GET_X_LPARAM(l), GET_Y_LPARAM(l) }; if (g_drag >= 0) { int vh = g_listB - LT(), bh = max(S(30), vh * vh / g_total); g_scroll = max(0, min(g_total - vh, g_dragS + (int)((double)(p.y - g_drag) * (g_total - vh) / max(1, vh - bh)))); InvalidateRect(h, 0, 0); return 0; }
        if (g_rs) { POINT c; GetCursorPos(&c); resizeTo(c); return 0; } if (dragPin(p)) return 0;
        if (p.x == g_lastPt.x && p.y == g_lastPt.y) return 0; bool first = g_lastPt.x == -9999; g_lastPt = p; if (first) return 0; // nieruchoma mysz nie zmienia zaznaczenia
        int a, i; hit(p, a, i); if (a != g_area || i != g_idx) { if (a == A_NONE && !g_q.empty()) return 0; g_area = a; g_idx = i; InvalidateRect(h, 0, 0); } TRACKMOUSEEVENT t = { sizeof t, TME_LEAVE, h, 0 }; TrackMouseEvent(&t); return 0; }
    case WM_MOUSELEAVE: if (!g_popup && g_q.empty()) { g_area = A_NONE; InvalidateRect(h, 0, 0); } return 0;
    case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT && (HWND)w == h) { POINT p; GetCursorPos(&p); ScreenToClient(h, &p); if (int g = g_rs ? g_rs : gripAt(p)) { SetCursor(LoadCursorW(0, g == 1 ? IDC_SIZEWE : g == 2 ? IDC_SIZENS : g_edge == 3 || g_edge == 2 ? IDC_SIZENESW : IDC_SIZENWSE)); return TRUE; } } break;
    case WM_LBUTTONDOWN: { int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l); if (int g = gripAt({ x, y })) { KillTimer(h, 5); SetLayeredWindowAttributes(h, 0, 255, LWA_ALPHA); SetWindowPos(h, 0, g_ax, g_ay, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE); if (g == 3) { static DWORD at = 0; DWORD t = GetTickCount(); if (at && t - at < GetDoubleClickTime()) { at = 0; zoomSet(100); SetCapture(h); g_rs = 3; return 0; } at = t; zoomBegin(); } SetCapture(h); g_rs = g; return 0; } /* dwa klikniecia rogu: zwykla wielkosc */ int a, i; hit({ x, y }, a, i); if (a == A_LIST && g_rows[i].pin && !(x > LW - S(16) && g_total > g_listB - LT())) { SetCapture(h); g_pk = g_rows[i].key; g_pp = { x, y }; g_pm = false; return 0; }
        if (x > LW - S(16) && x < LW && y < g_listB && g_total > g_listB - LT()) { g_drag = y; g_dragS = g_scroll; SetCapture(h); } return 0; }
    case WM_CAPTURECHANGED: zoomEnd(); g_drag = -1; g_rs = 0; g_pk.clear(); g_pm = false; return 0;
    case WM_LBUTTONUP: { if (g_drag >= 0) { ReleaseCapture(); g_drag = -1; return 0; } if (g_rs == 3) { ReleaseCapture(); return 0; } if (g_rs) { ReleaseCapture(); g_lw = (int)(W / g_k + .5); g_lh = (int)(H / g_k + .5); g_s.size = 2; g_s.cw = (int)(W / g_k + .5); g_s.ch = (int)(H / g_k + .5); saveCfg(); if (g_set) InvalidateRect(g_set, 0, 0); return 0; }
        if (!g_pk.empty()) { bool moved = g_pm; ReleaseCapture(); if (moved) { saveCfg(); return 0; } } int a, i; hit({ GET_X_LPARAM(l), GET_Y_LPARAM(l) }, a, i); if (a != A_NONE) { g_area = a; g_idx = i; activate(dn(VK_CONTROL) && dn(VK_SHIFT)); } return 0; }
    case WM_RBUTTONUP: { POINT p = { GET_X_LPARAM(l), GET_Y_LPARAM(l) }; int a, i; hit(p, a, i); ClientToScreen(h, &p);
        if (a == A_LIST) { g_area = a; g_idx = i; InvalidateRect(h, 0, 0); if (rowMenu(g_rows[i], p)) hideMenu(); }
        else if (a == A_RIGHT) { g_area = a; g_idx = i; InvalidateRect(h, 0, 0); UpdateWindow(h); if (placeMenu(g_right[i].cmd, p)) hideMenu(); }
        else if (a == A_NONE || a == A_ALL) { HMENU k = CreatePopupMenu(); AppendMenuW(k, 0, 2, T(L"Dodaj plik do menu...", L"Add file to menu...")); AppendMenuW(k, 0, 3, T(L"Dodaj folder do menu...", L"Add folder to menu...")); AppendMenuW(k, MF_SEPARATOR, 0, 0); AppendMenuW(k, 0, 5, T(L"Menu kołowe", L"Radial menu")); AppendMenuW(k, 0, 1, T(L"Ustawienia menu...", L"Menu settings...")); AppendMenuW(k, 0, 4, T(L"Zakończ", L"Exit")); int c = popup(k, p); DestroyMenu(k); if (c) { hideMenu(); if (c == 1) openSettings(); else if (c == 4) DestroyWindow(g_main); else if (c == 5) PostMessageW(g_main, WM_RADIAL, 0, 0); else addOwn(c == 3); } } return 0; }
    case WM_MOUSEWHEEL: g_scroll = max(0, min(g_scroll - GET_WHEEL_DELTA_WPARAM(w) * S(90) / 120, g_total - (g_listB - LT()))); g_lastPt.x = -9998; InvalidateRect(h, 0, 0); return 0;
    case WM_TIMER: if (w == 5) { double t = min(1.0, (GetTickCount() - g_at) / 130.0), e = 1 - (1 - t) * (1 - t) * (1 - t); SetLayeredWindowAttributes(h, 0, (BYTE)(255 * e), LWA_ALPHA); SetWindowPos(h, 0, g_ax, g_ay + (int)(g_ad0 * (1 - e)), 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE); if (t >= 1) KillTimer(h, 5); } return 0;
    case WM_CLOSE: hideMenu(); return 0;
    } return DefWindowProcW(h, m, w, l);
}

// ---------- styl klasyczny: kaskadowe menu systemowe ----------
static std::map<UINT, int> g_cmdApp; static std::map<HMENU, Node*> g_nodeMenu; static bool g_classic; static UINT g_nextId;
static void addItem(HMENU m, UINT id, const ws& t, HMENU sub, HBITMAP b) { ws x; for (wchar_t c : t) { x += c; if (c == '&') x += c; } MENUITEMINFOW i = { sizeof i }; i.fMask = MIIM_STRING | MIIM_ID | (sub ? MIIM_SUBMENU : 0) | (b ? MIIM_BITMAP : 0); i.wID = id; i.dwTypeData = &x[0]; i.hSubMenu = sub; i.hbmpItem = b; InsertMenuItemW(m, GetMenuItemCount(m), TRUE, &i); }
static void fillNode(HMENU m, Node& n) { // wypelniane dopiero przy otwarciu podmenu
    int s = S(20); static ws wf = known(FOLDERID_Windows);
    for (auto& f : n.sub) { HMENU k = CreatePopupMenu(); g_nodeMenu[k] = f.get(); addItem(m, g_nextId++, f->name, k, getIcon(wf, s)); }
    for (int a : n.apps) { if (g_cat->apps[a].store && !g_s.store) continue; g_cmdApp[g_nextId] = a; addItem(m, g_nextId++, g_cat->apps[a].name, 0, getIcon(iconPath(g_cat->apps[a]), s)); }
    if (!GetMenuItemCount(m)) AppendMenuW(m, MF_GRAYED, 0, T(L"(pusto)", L"(empty)"));
}
static void showMenu(bool click, POINT cp, bool forceMain);
static void toFront(HWND h);
static void classicMenu(POINT p, UINT align) {
    g_cmdApp.clear(); g_nodeMenu.clear(); g_nextId = 1000; auto keep = g_cat; int s = S(20); std::map<UINT, ws> own; auto rec = g_rec;
    HMENU m = CreatePopupMenu(); for (auto& k : g_s.pins) { auto i = g_cat->byKey.find(k); if (i != g_cat->byKey.end()) { g_cmdApp[g_nextId] = i->second; addItem(m, g_nextId++, g_cat->apps[i->second].name, 0, getIcon(iconPath(g_cat->apps[i->second]), s)); }
        else if (k.compare(0, 5, L"file:") == 0) { ws f = k.substr(5); own[g_nextId] = f; const wchar_t* n = PathFindFileNameW(f.c_str()); addItem(m, g_nextId++, *n ? n : f, 0, getIcon(fileIcon(f), s)); }
        else if (k.compare(0, 4, L"dir:") == 0) if (Node* d = findNode(g_cat->root, k.substr(4))) { HMENU q = CreatePopupMenu(); g_nodeMenu[q] = d; static ws wf = known(FOLDERID_Windows); addItem(m, g_nextId++, d->name, q, getIcon(wf, s)); } }
    if (GetMenuItemCount(m)) AppendMenuW(m, MF_SEPARATOR, 0, 0);
    HMENU pr = CreatePopupMenu(); g_nodeMenu[pr] = &g_cat->root; addItem(m, 900, T(L"Programy", L"Programs"), pr); HMENU pl = CreatePopupMenu(); int lg = 0;
    for (int i : PORD) { if (!(g_s.right >> i & 1)) continue; HMENU t = PLACES[i].grp < 2 ? pl : m; if (t == pl && PLACES[i].grp != lg && GetMenuItemCount(pl)) AppendMenuW(pl, MF_SEPARATOR, 0, 0); if (t == pl) lg = PLACES[i].grp; if (t == m && pl) { if (GetMenuItemCount(pl)) addItem(m, 901, T(L"Miejsca", L"Places"), pl); else DestroyMenu(pl); pl = 0; } HMENU rs = 0; if (i == 12) { rs = CreatePopupMenu(); recentItems(rs); } if (t) addItem(t, 100 + i, T(PLACES[i].pl, PLACES[i].en), rs); }
    if (pl) { if (GetMenuItemCount(pl)) addItem(m, 901, T(L"Miejsca", L"Places"), pl); else DestroyMenu(pl); }
    addItem(m, 902, T(L"Wyszukaj...", L"Search...")); addItem(m, 903, T(L"Ustawienia menu...", L"Menu settings...")); AppendMenuW(m, MF_SEPARATOR, 0, 0); addItem(m, 904, T(L"Zamykanie", L"Power"), powerItems());
    g_classic = true; SetWindowPos(g_main, HWND_TOPMOST, p.x, p.y, 1, 1, SWP_SHOWWINDOW); toFront(g_main); int c = TrackPopupMenuEx(m, TPM_RETURNCMD | align, p.x, p.y, g_main, 0); g_classic = false; ShowWindow(g_main, SW_HIDE); PostMessageW(g_main, WM_NULL, 0, 0); DestroyMenu(m);
    if (c >= 500 && c < 500 + (int)rec.size() && c < 1000) run(rec[c - 500].path); else if (own.count(c)) run(own[c]);
    else if (c >= 1000) { auto i = g_cmdApp.find(c); if (i != g_cmdApp.end()) runApp(keep->apps[i->second], dn(VK_CONTROL) && dn(VK_SHIFT)); }
    else if (c >= 100 && c < 100 + NPLACES) run(PLACES[c - 100].cmd); else if (c == 902) showMenu(false, {}, true); else if (c == 903) openSettings(); else if (c > 0 && c < 10) power(c);
    g_nodeMenu.clear(); g_cmdApp.clear();
}
static void toFront(HWND h) { // Windows oddaje fokus procesowi, ktory ostatnio wyslal wejscie
    INPUT i[2] = {}; for (auto& x : i) { x.type = INPUT_KEYBOARD; x.ki.wVk = 0xE8; x.ki.dwExtraInfo = INJ; } i[1].ki.dwFlags = KEYEVENTF_KEYUP; SendInput(2, i, sizeof(INPUT)); SetForegroundWindow(h);
    if (GetForegroundWindow() != h) { DWORD t = GetWindowThreadProcessId(GetForegroundWindow(), 0), me = GetCurrentThreadId(); if (t && t != me && AttachThreadInput(me, t, TRUE)) { SetForegroundWindow(h); AttachThreadInput(me, t, FALSE); } }
}
static void showMenu(bool click, POINT cp, bool forceMain) {
    if (!click) GetCursorPos(&cp); HMONITOR mon = MonitorFromPoint(cp, MONITOR_DEFAULTTONEAREST); std::vector<Bar> bars; { std::lock_guard<std::mutex> l(g_bm); bars = g_bars; } Bar* bar = 0;
    for (auto& b : bars) if (MonitorFromWindow(b.h, MONITOR_DEFAULTTONEAREST) == mon) { RECT t; bool in = GetWindowRect(b.h, &t) && PtInRect(&t, cp); if (!bar || in) bar = &b; if (in) break; }
    if (!bar && !bars.empty()) { bar = &bars[0]; mon = MonitorFromWindow(bar->h, MONITOR_DEFAULTTONEAREST); }
    MONITORINFO mi = { sizeof mi }; GetMonitorInfoW(mon, &mi); RECT wa = mi.rcWork, m = mi.rcMonitor; UINT dpi = 96;
    { static HMODULE sh = LoadLibraryExW(L"shcore.dll", 0, LOAD_LIBRARY_SEARCH_SYSTEM32); auto f = sh ? (HRESULT(WINAPI*)(HMONITOR, int, UINT*, UINT*))(void*)GetProcAddress(sh, "GetDpiForMonitor") : 0; UINT y; if (!f || FAILED(f(mon, 0, &dpi, &y)) || !dpi) dpi = 96; }
    setTheme(); setScale(dpi); int edge = 3; RECT st = {}; // 0 lewo 1 gora 2 prawo 3 dol
    if (bar) { RECT t; GetWindowRect(bar->h, &t); st = bar->start; int tw = t.right - t.left, th = t.bottom - t.top; if (tw >= th) { edge = (t.top + t.bottom) / 2 < (m.top + m.bottom) / 2 ? 1 : 3; if (edge == 3) wa.bottom = min(wa.bottom, m.bottom - th); else wa.top = max(wa.top, m.top + th); } else { edge = (t.left + t.right) / 2 < (m.left + m.right) / 2 ? 0 : 2; if (edge == 0) wa.left = max(wa.left, m.left + tw); else wa.right = min(wa.right, m.right - tw); } }
    int g = S(10), x = wa.left + g, y = edge == 3 ? wa.bottom - g : wa.top + g; if (edge == 2) x = wa.right - g;
    if ((edge == 1 || edge == 3) && g_s.pos == 0 && !IsRectEmpty(&st)) x = max((int)wa.left + g, (int)st.left);
    if (GetTickCount() - g_scanTime > 30000) startScan(); startRecent();
    if (g_s.style == 1 && !forceMain) { classicMenu({ x, y }, (edge == 3 ? TPM_BOTTOMALIGN : TPM_TOPALIGN) | (edge == 2 ? TPM_RIGHTALIGN : TPM_LEFTALIGN)); return; }
    int lw = g_s.size == 1 ? 700 : g_s.size == 2 && g_s.cw >= 500 ? g_s.cw : 590, lh = g_s.size == 1 ? 820 : g_s.size == 2 && g_s.ch >= 570 ? g_s.ch : 640; setScale(dpi, g_s.zoom); g_lw = lw; g_lh = lh; g_edge = edge; g_wa = wa; g_rs = 0; g_pk.clear();
    W = min(S(lw), (int)(wa.right - wa.left) - 2 * g); H = min(S(lh), (int)(wa.bottom - wa.top) - 2 * g); if (edge == 3) y -= H; if (edge == 2) x -= W; x = max((int)wa.left + g, min(x, (int)wa.right - g - W));
    g_all = g_s.allFirst; g_open.clear(); g_q.clear(); g_lastPt = { -9999, 0 }; g_drag = -1; SetWindowTextW(g_edit, L""); SendMessageW(g_edit, WM_SETFONT, (WPARAM)g_f, 0);
    layoutMenu(); rebuild();
    BOOL dk = g_t.dark; DwmSetWindowAttribute(g_menu, 20, &dk, 4); int cr = 2; DwmSetWindowAttribute(g_menu, 33, &cr, 4); BOOL an = TRUE; SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &an, 0); g_ax = x; g_ay = y; g_ad0 = edge == 1 ? -S(14) : edge == 3 ? S(14) : 0; g_at = GetTickCount();
    SetLayeredWindowAttributes(g_menu, 0, an ? 0 : 255, LWA_ALPHA); SetWindowPos(g_menu, HWND_TOPMOST, x, y + (an ? g_ad0 : 0), W, H, SWP_SHOWWINDOW); if (an) SetTimer(g_menu, 5, 10, 0); toFront(g_menu); SetFocus(g_edit);
}

// ---------- okno ustawien ----------
struct Opt { const wchar_t *pl, *en; std::atomic<int>* v; std::vector<std::pair<const wchar_t*, const wchar_t*>> ch; };
static std::vector<Opt>& opts() {
    static std::vector<Opt> o = {
        { L"Styl menu", L"Menu style", &g_s.style, { { L"Dwie kolumny", L"Two columns" },{ L"Klasyczne", L"Classic" } } }, { L"Motyw", L"Theme", &g_s.theme, { { L"System", L"System" },{ L"Jasny", L"Light" },{ L"Ciemny", L"Dark" } } },
        { L"Rozmiar menu", L"Menu size", &g_s.size, { { L"Zwykły", L"Normal" },{ L"Duży", L"Big" } } },
        { L"Położenie", L"Position", &g_s.pos, { { L"Przy Start", L"At Start" },{ L"Po lewej", L"Left" } } }, { L"Ikony na głównej liście", L"Main list icons", &g_s.big, { { L"Małe", L"Small" },{ L"Duże", L"Large" } } },
        { L"Otwieraj klawiszem Windows", L"Open with the Windows key", &g_s.winKey, {} }, { L"Otwieraj przyciskiem Start", L"Open with the Start button", &g_s.click, {} }, { L"Pokazuj często używane", L"Show frequently used", &g_s.frequent, {} },
        { L"Pokazuj aplikacje ze Sklepu", L"Show Store apps", &g_s.store, {} }, { L"Zaczynaj od pełnej listy", L"Open on All programs", &g_s.allFirst, {} }, { L"Uruchamiaj razem z Windows", L"Start with Windows", 0, {} }, { L"Ikona przy zegarze", L"Icon near the clock", &g_s.icon, {} }, { L"Menu kołowe (Win + Alt + Q)", L"Radial menu (Win + Alt + Q)", &g_s.radial, {} }, { L"Menu okna (Win + Alt + O)", L"Window menu (Win + Alt + O)", &g_s.winMenu, {} }, { L"Kapsuła na ekranie", L"Capsule on screen", &g_s.capsule, {} } }; return o;
}
// Pasek rodziny Paker: lista z pakersoft.com, pobierana tylko po otwarciu ustawien
struct Js { int t = 0; std::string s; std::vector<Js> a; std::vector<std::pair<std::string, Js>> o; const Js* get(const char* k) const { for (auto& x : o) if (x.first == k) return &x.second; return 0; } };
struct JsP { // t: 1 tekst, 2 lista, 3 obiekt
    const std::string& d; size_t i = 0; bool ok = true; JsP(const std::string& x) : d(x) {}
    void ws_() { while (i < d.size() && (d[i] == ' ' || d[i] == '\n' || d[i] == '\r' || d[i] == '\t')) i++; }
    unsigned hex() { unsigned v = 0; if (i + 4 > d.size()) { ok = false; return 0; } for (int k = 0; k < 4; k++) { char c = d[i++]; if (!isxdigit((unsigned char)c)) { ok = false; return 0; } v = v * 16 + (c <= '9' ? c - '0' : (c | 32) - 'a' + 10); } return v; }
    std::string str() { std::string r; i++; while (i < d.size() && d[i] != '"') { if (d[i] != '\\') { r += d[i++]; continue; } if (++i >= d.size()) break; char c = d[i++]; if (c == 'u') { ws w(1, (wchar_t)hex()); if (w[0] >= 0xD800 && w[0] < 0xDC00 && i + 1 < d.size() && d[i] == '\\' && d[i + 1] == 'u') { i += 2; w += (wchar_t)hex(); } if (ok) r += u8(w); } else r += c == 'n' ? '\n' : c == 't' ? '\t' : c == 'r' ? '\r' : c == 'b' || c == 'f' ? ' ' : c; } if (i >= d.size()) ok = false; else i++; return r; }
    Js val(int depth = 0) {
        Js v; ws_(); if (!ok || i >= d.size() || depth > 12) { ok = false; return v; } char c = d[i];
        if (c == '"') { v.t = 1; v.s = str(); }
        else if (c == '[' || c == '{') { bool ob = c == '{'; v.t = ob ? 3 : 2; i++; ws_(); if (i < d.size() && d[i] == (ob ? '}' : ']')) { i++; return v; }
            while (ok) { std::string k; if (ob) { ws_(); if (i >= d.size() || d[i] != '"') { ok = false; break; } k = str(); ws_(); if (i >= d.size() || d[i++] != ':') { ok = false; break; } } Js x = val(depth + 1); if (ob) v.o.push_back({ k, x }); else v.a.push_back(x); ws_(); if (i >= d.size()) { ok = false; break; } char e = d[i++]; if (e == ',') continue; if (e != (ob ? '}' : ']')) ok = false; break; } }
        else while (i < d.size() && !strchr(",]} \r\n\t", d[i])) i++; // liczby i stale nie sa potrzebne
        return v;
    }
};
struct Ad { std::string id; ws title[NLANG], text[NLANG]; std::string icon; };
static bool idOk(const std::string& s) { if (s.empty() || s.size() > 40) return false; for (char c : s) if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return false; return true; }
static std::vector<Ad> parseAds(const std::string& d) {
    std::vector<Ad> r; JsP p(d); Js j = p.val(); const Js* b = p.ok ? j.get("banners") : 0; if (!b) return r;
    for (auto& x : b->a) {
        Ad a; auto id = x.get("id"), pl = x.get("platforms"), tt = x.get("titles"), tx = x.get("text"), ic = x.get("icon"); if (!id || !idOk(id->s) || id->s == "start-menu" || !tt || !tx) continue;
        bool win = !pl; if (pl) for (auto& q : pl->a) if (q.s == "windows") win = true; if (!win) continue;
        a.id = id->s; for (int i = 0; i < NLANG; i++) for (int k = 0; k < 2; k++) { const Js* o = k ? tx : tt; const Js* v = o->get(LCODE[i]); if (!v || v->s.empty()) v = o->get("en"); (k ? a.text : a.title)[i] = v ? u16(v->s) : L""; }
        if (a.title[L_EN].empty()) continue;
        if (ic) { std::string u = ic->s; for (const char* h : { "https://jkusa87-art.github.io/", "https://pakersoft.com/" }) if (u.compare(0, strlen(h), h) == 0) u = u.substr(strlen(h)); if (u.find("..") == std::string::npos && u.find(':') == std::string::npos && !u.empty() && u[0] != '/') a.icon = u; } // tylko nasza strona
        r.push_back(a);
    } return r;
}
static bool download(const ws& path, size_t cap, std::string& out) { // wylacznie https://pakersoft.com
    bool ok = false; out.clear(); HINTERNET s = WinHttpOpen(L"MenuStart/" VER, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, 0, 0, 0); if (!s) return false; WinHttpSetTimeouts(s, 5000, 5000, 5000, 8000);
    HINTERNET c = WinHttpConnect(s, L"pakersoft.com", INTERNET_DEFAULT_HTTPS_PORT, 0), q = c ? WinHttpOpenRequest(c, L"GET", path.c_str(), 0, 0, 0, WINHTTP_FLAG_SECURE) : 0;
    if (q) { DWORD no = WINHTTP_DISABLE_COOKIES; WinHttpSetOption(q, WINHTTP_OPTION_DISABLE_FEATURE, &no, sizeof no); DWORD np = WINHTTP_OPTION_REDIRECT_POLICY_NEVER; WinHttpSetOption(q, WINHTTP_OPTION_REDIRECT_POLICY, &np, sizeof np);
        DWORD st = 0, n = 4; if (WinHttpSendRequest(q, 0, 0, 0, 0, 0, 0) && WinHttpReceiveResponse(q, 0) && WinHttpQueryHeaders(q, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, 0, &st, &n, 0) && st == 200) {
            char b[8192]; DWORD g = 0; ok = true; while ((ok = WinHttpReadData(q, b, sizeof b, &g)) && g) { out.append(b, g); if (out.size() > cap) { ok = false; break; } } } WinHttpCloseHandle(q); }
    if (c) WinHttpCloseHandle(c); WinHttpCloseHandle(s); return ok && !out.empty();
}
struct AdRes { Ad ad; Gdiplus::Bitmap* pic; }; static AdRes g_ad = { {}, 0 }; static bool g_adBusy;
static void loadAd() { // jeden program na otwarcie ustawien, bez animacji
    if (g_adBusy) return; g_adBusy = true; int turn = g_s.ad++; saveCfg(); ws cache = cfgPath(); cache = cache.substr(0, cache.rfind(L'\\')) + L"\\banners.json";
    std::thread([=] {
        CoInitializeEx(0, COINIT_MULTITHREADED); std::string d; std::vector<Ad> v;
        if (download(L"/banners.json", 2000000, d)) v = parseAds(d);
        if (!v.empty()) { HANDLE h = CreateFileW(cache.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); if (h != INVALID_HANDLE_VALUE) { DWORD w; WriteFile(h, d.data(), (DWORD)d.size(), &w, 0); CloseHandle(h); } }
        else { HANDLE h = CreateFileW(cache.c_str(), GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0); if (h != INVALID_HANDLE_VALUE) { DWORD z = GetFileSize(h, 0), g = 0; if (z && z < 2000000) { d.assign(z, 0); if (!ReadFile(h, &d[0], z, &g, 0)) g = 0; d.resize(g); v = parseAds(d); } CloseHandle(h); } }
        auto* r = new AdRes{ {}, 0 }; if (!v.empty()) { r->ad = v[turn % v.size()]; std::string p; if (!r->ad.icon.empty() && download(L"/" + u16(r->ad.icon), 200000, p)) if (IStream* s = SHCreateMemStream((const BYTE*)p.data(), (UINT)p.size())) { std::unique_ptr<Gdiplus::Bitmap> b(Gdiplus::Bitmap::FromStream(s)); if (b && b->GetLastStatus() == Gdiplus::Ok && b->GetWidth() <= 1024 && b->GetHeight() <= 1024) r->pic = b->Clone(0, 0, b->GetWidth(), b->GetHeight(), PixelFormat32bppARGB); s->Release(); } }
        CoUninitialize(); if (!PostMessageW(g_main, WM_AD, 0, (LPARAM)r)) { delete r->pic; delete r; } }).detach();
}
struct Ctl { RECT r; int o, v; }; static std::vector<Ctl> g_ctl; static double g_sk = 1; static int g_foc = -1; static const int SW_ = 550, SH_ = 758, NCH = 5; enum { O_THEMEROW = 1, O_PLACE = 100, O_PWR = 250, O_AD = 300, O_FEED = 400, O_HELP = 450, O_BAR = 460, O_NARZ = 470, O_SKIN = 640, O_COL = 650, O_OK = 500, O_TAB = 600, O_THEME = 610, O_LNG = 620 }; static int g_tab = 0; // 0 = Ustawienia (tryb i jezyk), 1 = Ustawienia programu
static void setLayout() {
    double k = g_k; g_k = g_sk; g_ctl.clear(); auto& o = opts(); for (int i = 0; i < 3; i++) g_ctl.push_back({ { S(12 + i * 175.5), S(70), S(186 + i * 175.5), S(106) }, O_TAB, i == 0 ? 0 : 3 - i }); // Ustawienia, Wyglad, Ustawienia programu
    if (!g_tab) {
        for (int i = 0; i < 3; i++) g_ctl.push_back({ { S(24 + i * 168), S(124), S(186 + i * 168), S(164) }, O_THEME, i });
        for (int i = 0; i <= NLANG; i++) g_ctl.push_back({ { S(24 + i % 2 * 252), S(204 + i / 2 * 41), S(270 + i % 2 * 252), S(240 + i / 2 * 41) }, O_LNG, i });
        g_ctl.push_back({ { S(322), S(536), S(522), S(562) }, O_FEED, 0 }); g_ctl.push_back({ { S(24), S(576), S(270), S(612) }, O_BAR, 0 }); g_ctl.push_back({ { S(276), S(576), S(522), S(612) }, O_HELP, 0 }); g_ctl.push_back({ { S(24), S(SH_ - 96), S(270), S(SH_ - 60) }, O_NARZ, 0 });
    } else if (g_tab == 2) {
        for (int i = 0; i < NSKIN; i++) g_ctl.push_back({ { S(24 + i % 3 * 168), S(150 + i / 3 * 122), S(186 + i % 3 * 168), S(262 + i / 3 * 122) }, O_SKIN, i });
        for (int i = 0; i < (g_s.skin ? 6 : 5); i++) g_ctl.push_back({ { S(24 + i * 54), S(430), S(66 + i * 54), S(472) }, O_COL, i }); // szosty: kolor motywu
    } else {
        int y = S(118); for (int i = 0; i < NCH; i++) { if (i == O_THEMEROW) continue; int n = (int)o[i].ch.size(), w = S(n == 3 ? 92 : 112), x = S(526) - n * w; for (int j = 0; j < n; j++) g_ctl.push_back({ { x + j * w, y + S(3), x + (j + 1) * w - S(4), y + S(33) }, i, j }); y += S(36); }
        g_ctl.push_back({ { S(368), y + S(3), S(522), y + S(33) }, O_PWR, 0 }); y += S(44); // dalej przelaczniki w dwoch kolumnach
        for (int i = NCH; i < (int)o.size(); i++) { int c = (i - NCH) % 2, yy = y + (i - NCH) / 2 * S(36); g_ctl.push_back({ { S(c ? 480 : 216), yy + S(7), S(c ? 522 : 258), yy + S(29) }, i, -1 }); } y += S(213);
        for (int i = 0; i < NPLACES; i++) { int cx = S(24) + (i % 4) * S(126), cy = y + (i / 4) * S(33); g_ctl.push_back({ { cx, cy, cx + S(120), cy + S(28) }, O_PLACE, PORD[i] }); } g_ctl.push_back({ { S(322), y - S(29), S(522), y - S(3) }, O_FEED, 0 });
    }
    g_ctl.push_back({ { S(412), S(SH_ - 96), S(522), S(SH_ - 60) }, O_OK, 0 }); g_ctl.push_back({ { 0, S(SH_ - 48), S(SW_), S(SH_) }, O_AD, 0 }); g_k = k;
}
static void flag(Gdiplus::Graphics& g, int i, int x, int y, int d) { // flagi z zasobu: 14 kolek 64 px obok siebie
    static Gdiplus::Bitmap* bm = 0; if (!bm) if (HRSRC q = FindResourceW(g_inst, MAKEINTRESOURCEW(2), RT_RCDATA)) if (IStream* s = SHCreateMemStream((const BYTE*)LockResource(LoadResource(g_inst, q)), SizeofResource(g_inst, q))) { bm = new Gdiplus::Bitmap(s); s->Release(); }
    if (bm) g.DrawImage(bm, Gdiplus::Rect(x, y, d, d), i * 64, 0, 64, 64, Gdiplus::UnitPixel);
}
static void setIcon(Gdiplus::Graphics& g, const Ctl& c, int x, int y, int d, COLORREF col) { // tryb: polkole, slonce, ksiezyc; jezyk systemu: globus
    Gdiplus::Color q(GetRValue(col), GetGValue(col), GetBValue(col)); Gdiplus::Pen p(q, (float)max(1.2, 1.5 * g_k)); Gdiplus::SolidBrush b(q); float f = (float)d, X = (float)x, Y = (float)y;
    if (c.o == O_LNG) { g.DrawEllipse(&p, X, Y, f, f); g.DrawEllipse(&p, X + f * .28f, Y, f * .44f, f); g.DrawLine(&p, X, Y + f / 2, X + f, Y + f / 2); }
    else if (c.v == 0) { g.DrawEllipse(&p, X, Y, f, f); g.FillPie(&b, X, Y, f, f, 90, 180); }
    else if (c.v == 1) { g.FillEllipse(&b, X + f * .28f, Y + f * .28f, f * .44f, f * .44f); for (int i = 0; i < 8; i++) { float a = i * .7853982f, u = cosf(a), w = sinf(a); g.DrawLine(&p, X + f / 2 + u * f * .36f, Y + f / 2 + w * f * .36f, X + f / 2 + u * f * .5f, Y + f / 2 + w * f * .5f); } }
    else { Gdiplus::GraphicsPath h, z; h.AddEllipse(X, Y, f, f); z.AddEllipse(X + f * .35f, Y - f * .12f, f * .85f, f * .85f); Gdiplus::Region r(&h); r.Exclude(&z); g.FillRegion(&b, &r); }
}
static const wchar_t* skinName(int i) { const wchar_t* n[NSKIN] = { T(L"Klasyczny", L"Classic"), T(L"Wróżka", L"Fairy"), L"Paker", T(L"Ocean", L"Ocean"), T(L"Las", L"Forest"), T(L"Zachód słońca", L"Sunset") }; return n[i]; }
static void skinTile(HDC dc, Gdiplus::Graphics& g, const Ctl& c, HFONT f, HFONT small) { // probka motywu: tlo, wzor, kolor i nazwa
    using namespace Gdiplus; const Skin& s = SKIN[c.v]; bool on = g_s.skin == c.v, d = g_t.dark; auto col = [](COLORREF x) { return Color(GetRValue(x), GetGValue(x), GetBValue(x)); }; COLORREF ac = c.v ? d ? s.ad : s.al : g_s.color == 1 ? RGB(64, 138, 240) : ACC[g_s.color];
    RectF r((REAL)c.r.left, (REAL)c.r.top, (REAL)(c.r.right - c.r.left), (REAL)(c.r.bottom - c.r.top)); REAL q = (REAL)(2 * S(12)); GraphicsPath p; p.AddArc(r.X, r.Y, q, q, 180, 90); p.AddArc(r.GetRight() - q, r.Y, q, q, 270, 90); p.AddArc(r.GetRight() - q, r.GetBottom() - q, q, q, 0, 90); p.AddArc(r.X, r.GetBottom() - q, q, q, 90, 90); p.CloseFigure();
    LinearGradientBrush b(RectF(r.X - 1, r.Y - 1, r.Width + 2, r.Height + 2), col(d ? s.d1 : s.l1), col(d ? s.d2 : s.l2), LinearGradientModeForwardDiagonal); g.FillPath(&b, &p); GraphicsState st = g.Save(); g.SetClip(&p); g.TranslateTransform(r.X, r.Y); g.ScaleTransform((REAL)g_k, (REAL)g_k); motywWzor(g, c.v, d, 0, 0, r.Width / g_k, r.Height / g_k, r.Width / g_k, false); g.Restore(st);
    for (int i = 0; i < 4; i++) { SolidBrush k(col(i == 3 ? g_t.text : ac)); g.FillRectangle(&k, r.X + r.Width / 2 + S(-15 + (i & 1) * 16), r.Y + S(24 + (i >> 1) * 16), (REAL)S(13), (REAL)S(13)); }
    Pen e(col(on ? ac : g_t.line), (REAL)(on ? 3 * g_k : max(1., g_k))); g.DrawPath(&e, &p); g.Flush(FlushIntentionSync); ws t = skinName(c.v); RECT z = { c.r.left + S(6), c.r.bottom - S(42), c.r.right - S(6), c.r.bottom - S(12) }; text(dc, t, z, g_t.text, textW(dc, t, f) > z.right - z.left ? small : f, DT_CENTER);
}
static void paintSet(HDC dc, RECT rc) {
    double k = g_k; g_k = g_sk; HFONT f = mkFont(14, 400), b = mkFont(20, 600), s = mkFont(12, 400), sb = mkFont(14, 600); backdrop(dc, rc); if (g_tab == 1) { card(dc, { S(12), S(112), S(SW_ - 12), S(302) }, S(12), g_t.bg); card(dc, { S(12), S(308), S(SW_ - 12), S(487) }, S(12), g_t.bg); } else card(dc, { S(12), S(112), S(SW_ - 12), S(SH_ - 110) }, S(12), g_t.bg); { RECT br = { 0, S(SH_ - 48), rc.right, rc.bottom }; fill(dc, br, g_t.bg); }
    HICON ic = (HICON)LoadImageW(g_inst, MAKEINTRESOURCEW(1), IMAGE_ICON, S(44), S(44), 0); DrawIconEx(dc, S(22), S(16), ic, S(44), S(44), 0, 0, DI_NORMAL); DestroyIcon(ic);
    text(dc, APPNAME, { S(78), S(14), S(520), S(40) }, g_t.text, b); text(dc, ws(T(L"otworzy wszystko po staremu", L"opens everything the classic way")) + L"  ·  " VER L"  ·  pakersoft.com", { S(78), S(40), S(526), S(60) }, g_t.dim, s);
    auto& o = opts(); if (!g_tab) text(dc, T(L"Język", L"Language"), { S(24), S(172), S(340), S(200) }, g_t.text, sb); else if (g_tab == 2) {
        text(dc, T(L"Motyw", L"Theme"), { S(24), S(118), S(520), S(146) }, g_t.text, sb); text(dc, T(L"Kolor", L"Color"), { S(24), S(398), S(520), S(426) }, g_t.text, sb);
        RECT n = { S(24), S(494), S(522), S(560) }; SelectObject(dc, f); SetTextColor(dc, g_t.dim); DrawTextW(dc, T(L"Motyw, kolor, tryb i język są wspólne dla menu Start i paska zadań.", L"Theme, color, mode and language are shared by the Start menu and the taskbar."), -1, &n, DT_WORDBREAK | DT_NOPREFIX);
    } else {
    int y = S(118); for (int i = 0; i < NCH; i++) { if (i == O_THEMEROW) continue; auto& x = o[i]; int rx = 526 - (int)x.ch.size() * (x.ch.size() == 3 ? 92 : 112) - 6; text(dc, T(x.pl, x.en), { S(24), y, S(rx), y + S(36) }, g_t.text, f); y += S(36); }
    text(dc, T(L"Przycisk zasilania", L"Power button"), { S(24), y, S(360), y + S(36) }, g_t.text, f); y += S(44);
    for (int i = NCH; i < (int)o.size(); i++) { int c = (i - NCH) % 2, yy = y + (i - NCH) / 2 * S(36); ws t = T(o[i].pl, o[i].en); RECT q = { S(c ? 288 : 24), yy, S(c ? 474 : 210), yy + S(36) }; text(dc, t, q, g_t.text, textW(dc, t, f) > q.right - q.left ? s : f); } y += S(180);
    text(dc, T(L"Prawa kolumna", L"Right column"), { S(24), y + S(5), S(320), y + S(31) }, g_t.text, sb); }
    Gdiplus::Graphics gp(dc); gp.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias); gp.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic); gp.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
    for (size_t i = 0; i < g_ctl.size(); i++) {
        auto& c = g_ctl[i]; if (c.o == O_AD) continue;
        if (c.o == O_OK) { if (g_foc == (int)i) { RECT z = c.r; InflateRect(&z, S(2), S(2)); rr(dc, z, S(10), g_t.text); } rr(dc, c.r, S(8), g_t.accent); text(dc, L"OK", c.r, onAccent(g_t.accent), sb, DT_CENTER); continue; }
        if (c.o == O_FEED) { ws v = T(L"Prześlij uwagi", L"Send feedback"); COLORREF q = g_t.dark ? RGB(255, 176, 96) : RGB(178, 74, 0); text(dc, v, c.r, q, f, DT_RIGHT); if (g_foc == (int)i) { int w = textW(dc, v, f); fill(dc, { c.r.right - w, c.r.bottom - S(4), c.r.right, c.r.bottom - S(4) + max(1, S(1.5)) }, q); } continue; }
        if (g_foc == (int)i) { RECT z = c.r; InflateRect(&z, S(2), S(2)); rr(dc, z, S(7), g_t.text); }
        if (c.o == O_HELP) { rr(dc, c.r, S(9), g_t.line); RECT z = c.r; int b1 = max(1, S(1)); InflateRect(&z, -b1, -b1); rr(dc, z, S(8), g_t.bg); text(dc, T(L"Jak to działa", L"How it works"), c.r, g_t.text, sb, DT_CENTER); continue; }
        if (c.o == O_BAR || c.o == O_NARZ) { bool on = moduly::wlaczony(c.o == O_BAR ? moduly::PASEK : moduly::NARZ); int b1 = max(1, S(1)), d = S(16); rr(dc, c.r, S(9), on ? g_t.accent : g_t.line); RECT z = c.r; InflateRect(&z, -b1, -b1); rr(dc, z, S(8), on ? mix(g_t.bg, g_t.accent, g_t.dark ? .28 : .12) : g_t.bg); // drugi program: Pasek Zadan
            int x = c.r.left + S(12), y = (c.r.top + c.r.bottom - d) / 2; Gdiplus::Pen p(Gdiplus::Color(GetRValue(g_t.text), GetGValue(g_t.text), GetBValue(g_t.text)), (float)max(1.2, 1.5 * g_k)); gp.DrawRectangle(&p, x, y, d, d); if (on) { gp.DrawLine(&p, x + d * 2 / 10, y + d / 2, x + d * 4 / 10, y + d * 7 / 10); gp.DrawLine(&p, x + d * 4 / 10, y + d * 7 / 10, x + d * 8 / 10, y + d * 3 / 10); }
            ws t = c.o == O_BAR ? T(L"Pasek Zadań by Paker", L"Taskbar by Paker") : T(L"Narzędzia by Paker", L"Tools by Paker"); RECT q = { x + d + S(8), c.r.top, c.r.right - S(6), c.r.bottom }; text(dc, t, q, g_t.text, textW(dc, t, sb) > q.right - q.left ? s : sb); continue; }
        if (c.o == O_SKIN) { skinTile(dc, gp, c, sb, s); continue; }
        if (c.o == O_COL) { bool on = c.v == 5 ? g_s.own != 0 : g_s.color == c.v && !(g_s.skin && g_s.own); COLORREF q = c.v == 5 ? g_t.dark ? SKIN[g_s.skin].ad : SKIN[g_s.skin].al : c.v == 1 && !g_s.skin ? g_t.dark ? RGB(64, 138, 240) : RGB(29, 111, 216) : ACC[c.v]; RECT z = c.r;
            if (on) { rr(dc, z, S(21), g_t.text); InflateRect(&z, -S(2), -S(2)); rr(dc, z, S(19), g_t.bg); } z = c.r; InflateRect(&z, -S(4), -S(4)); rr(dc, z, S(17), q); if (on) { int cx = (z.left + z.right) / 2, cy = (z.top + z.bottom) / 2; lines(dc, { { cx - S(6), cy }, { cx - S(2), cy + S(4) }, { cx + S(6), cy - S(5) } }, onAccent(q), 2.4); } continue; }
        if (c.o == O_TAB) { bool on = g_tab == c.v; ws t = c.v == 2 ? T(L"Wygląd", L"Appearance") : c.v ? T(L"Ustawienia programu", L"Program settings") : T(L"Ustawienia", L"Settings"); text(dc, t, c.r, on ? g_t.text : g_t.dim, textW(dc, t, sb) > c.r.right - c.r.left - S(8) ? s : sb, DT_CENTER); if (on) rr(dc, { c.r.left + S(8), c.r.bottom - S(4), c.r.right - S(8), c.r.bottom - S(1) }, S(1), g_t.accent); continue; }
        if (c.o == O_THEME || c.o == O_LNG) { // jednakowe przyciski trybu i jezyka, jak w innych programach Paker
            bool on = c.o == O_THEME ? g_s.theme == c.v : g_s.lang == c.v; int b1 = max(1, S(1)), d = S(c.o == O_LNG && c.v ? 22 : 18); rr(dc, c.r, S(9), on ? g_t.accent : g_t.line); RECT z = c.r; InflateRect(&z, -b1, -b1); rr(dc, z, S(8), on ? mix(g_t.bg, g_t.accent, g_t.dark ? .28 : .12) : g_t.bg);
            ws t = c.o == O_LNG ? c.v ? LNAME[c.v - 1] : T(L"Język systemu", L"System language") : T(o[O_THEMEROW].ch[c.v].first, o[O_THEMEROW].ch[c.v].second); HFONT tf = on ? sb : f; int w = textW(dc, t, tf), x = c.o == O_LNG ? c.r.left + S(12) + (S(22) - d) / 2 : (c.r.left + c.r.right - d - S(8) - w) / 2, y = (c.r.top + c.r.bottom - d) / 2;
            if (c.o == O_LNG && c.v) flag(gp, c.v - 1, x, y, d); else setIcon(gp, c, x, y, d, g_t.text);
            text(dc, t, { c.o == O_LNG ? c.r.left + S(44) : x + d + S(8), c.r.top, c.r.right - S(4), c.r.bottom }, g_t.text, tf); continue; }
        if (c.o == O_PWR) { rr(dc, c.r, S(6), g_t.bg2); RECT q = c.r; q.left += S(12); q.right -= S(26); text(dc, actName(g_s.pwr), q, g_t.text, f); arrow(dc, c.r.right - S(15), (c.r.top + c.r.bottom) / 2, 2, g_t.dim); continue; }
        if (c.v < 0) { bool on = o[c.o].v ? *o[c.o].v != 0 : autostart(); rr(dc, c.r, S(11), on ? g_t.accent : g_t.dim); int d = S(16), kx = on ? c.r.right - d - S(3) : c.r.left + S(3); rr(dc, { kx, c.r.top + S(3), kx + d, c.r.top + S(3) + d }, S(8), on ? onAccent(g_t.accent) : g_t.bg); continue; }
        bool on = c.o == O_PLACE ? g_s.right >> c.v & 1 : *o[c.o].v == c.v; ws t = c.o == O_PLACE ? T(PLACES[c.v].pl, PLACES[c.v].en) : T(o[c.o].ch[c.v].first, o[c.o].ch[c.v].second); RECT q = c.r;
        if (c.o == O_PLACE) { // wlaczone: delikatny akcent i znaczek, wylaczone: puste
            card(dc, c.r, S(9), on ? mix(g_t.bg, g_t.accent, g_t.dark ? .28 : .1) : g_t.bg); int cx = q.left + S(14), cy = (q.top + q.bottom) / 2; if (on) lines(dc, { { cx - S(4), cy }, { cx - S(1), cy + S(3) }, { cx + S(4), cy - S(4) } }, accText(), 1.8); else { RECT z = { cx - S(2), cy - S(2), cx + S(2), cy + S(2) }; rr(dc, z, S(2), g_t.line); }
            q.left += S(24); q.right -= S(4); text(dc, t, q, on ? g_t.text : g_t.dim, s); continue; }
        if (c.v == 0) { RECT z = { c.r.left - S(3), c.r.top - S(1), S(526) - S(1), c.r.bottom + S(1) }; rr(dc, z, S(10), g_t.bg2); if (g_foc == (int)i) { RECT z2 = c.r; rr(dc, z2, S(8), g_t.text); } }
        if (on) { RECT z = c.r; if (g_foc == (int)i) InflateRect(&z, -S(2), -S(2)); rr(dc, z, S(8), g_t.accent); } InflateRect(&q, -S(4), 0); text(dc, t, q, on ? onAccent(g_t.accent) : g_t.text, textW(dc, t, f) > q.right - q.left ? s : f, DT_CENTER);
    }
    if (g_tab == 1) { RECT n = { S(24), S(SH_ - 103), S(398), S(SH_ - 52) }; SelectObject(dc, s); SetTextColor(dc, g_t.dim); DrawTextW(dc, T(L"Shift + klawisz Windows albo Shift + kliknięcie Start otwiera menu systemowe. Prawy przycisk myszy w pustym miejscu menu: ustawienia i zakończenie programu.", L"Shift + Windows key or Shift + clicking Start opens the system menu. Right-click an empty spot in the menu for settings and exit."), -1, &n, DT_WORDBREAK | DT_NOPREFIX | DT_END_ELLIPSIS); }
    { // pasek rodziny
        int t = S(SH_ - 48); fill(dc, { 0, t, rc.right, t + 1 }, g_t.line); bool has = !g_ad.ad.id.empty(); ws ti = has ? g_ad.ad.title[g_lang] : L"Paker by Paker", tx = has ? g_ad.ad.text[g_lang] : T(L"spakuje wszystko", L"packs everything"), see = T(L"Zobacz", L"View");
        int wi = g_ad.pic ? S(32) + S(10) : 0, wt = textW(dc, ti, sb), wx = textW(dc, tx, f), ws2 = textW(dc, see, sb) + S(26), room = S(SW_) - S(24) - wi - wt - ws2 - S(20); wx = max(0, min(wx, room)); int x = (S(SW_) - (wi + wt + S(10) + wx + S(10) + ws2)) / 2, cy = t + S(24); x = max(x, S(8));
        if (g_ad.pic) { Gdiplus::Graphics g(dc); g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic); g.DrawImage(g_ad.pic, x, cy - S(16), S(32), S(32)); x += wi; }
        text(dc, ti, { x, t, x + wt + 2, t + S(48) }, g_t.text, sb); x += wt + S(10); text(dc, tx, { x, t, x + wx + 1, t + S(48) }, g_t.dim, f); x += wx + S(10);
        RECT e = { x, cy - S(13), x + ws2, cy + S(13) }; rr(dc, e, S(13), g_foc == (int)g_ctl.size() - 1 ? g_t.text : RGB(242, 101, 34)); InflateRect(&e, -max(1, S(1.5)), -max(1, S(1.5))); rr(dc, e, S(12), g_t.bg); text(dc, see, e, g_t.text, sb, DT_CENTER);
    }
    SelectObject(dc, GetStockObject(SYSTEM_FONT)); for (HFONT x : { f,b,s,sb }) DeleteObject(x); g_k = k;
}
static void tray(DWORD op); static void capApply();
static void radialKey() { UnregisterHotKey(g_main, 1); if (g_s.radial) RegisterHotKey(g_main, 1, MOD_WIN | MOD_ALT | MOD_NOREPEAT, 'Q'); UnregisterHotKey(g_main, 2); if (g_s.winMenu) RegisterHotKey(g_main, 2, MOD_WIN | MOD_ALT | MOD_NOREPEAT, 'O') /* W zajmuje Windows */; }
static void setLang() { g_lang = g_s.lang ? g_s.lang - 1 : sysLang(); }
static void wspolneWez() { auto w = moduly::wspolne(); g_s.theme = w.tryb; g_s.lang = w.jezyk; g_s.skin = w.motyw; g_s.color = w.kolor; g_s.own = w.wlasny; }
static void wspolneDaj() { moduly::Wspolne w; w.tryb = g_s.theme; w.jezyk = g_s.lang; w.motyw = g_s.skin; w.kolor = g_s.color; w.wlasny = g_s.own; moduly::oglos(moduly::MENU, w); }
static void pickPower(const Ctl& c) {
    HMENU m = CreatePopupMenu(); for (int a : { P_OFF, P_RESTART, P_SLEEP, P_HIB, P_LOCK, P_LOGOFF }) if (a != P_HIB || IsPwrHibernateAllowed()) AppendMenuW(m, g_s.pwr == a ? MF_CHECKED : 0, a, actName(a));
    POINT p = { c.r.left, c.r.bottom }; ClientToScreen(g_set, &p); int r = TrackPopupMenuEx(m, TPM_RETURNCMD | TPM_NONOTIFY, p.x, p.y, g_set, 0); DestroyMenu(m); if (!r || !g_set) return; g_s.pwr = r; saveCfg(); InvalidateRect(g_set, 0, 0);
}
static void feedback() { run(ws(L"https://pakersoft.com/feedback/index.html#app=start-menu&version=" VER L"&platform=Windows&lang=") + (g_lang == L_PL ? L"pl" : L"en")); } // tylko nazwa i wersja programu
static void capDraw(bool force);
static void press(int i) {
    auto c = g_ctl[i]; auto& o = opts(); if (c.o == O_TAB) { g_tab = c.v; setLayout(); InvalidateRect(g_set, 0, 0); return; }
    if (c.o == O_LNG) { g_s.lang = c.v; setLang(); saveCfg(); wspolneDaj(); SetWindowTextW(g_set, APPNAME); tray(NIM_MODIFY); InvalidateRect(g_set, 0, 0); return; }
    if (c.o == O_PWR) { pickPower(c); return; }
    if (c.o == O_BAR) { moduly::przelacz(moduly::PASEK); InvalidateRect(g_set, 0, 0); return; }
    if (c.o == O_NARZ) { moduly::narzedzia(); InvalidateRect(g_set, 0, 0); return; } // wlacza i otwiera okno narzedzi
    if (c.o == O_OK) { DestroyWindow(g_set); return; } // zmiany są już zapisane
    if (c.o == O_FEED) { feedback(); return; }
    if (c.o == O_HELP) { run(L"https://pakersoft.com/pomoc/?app=start-menu&lang=" + u16(LCODE[g_lang]) + (g_t.dark ? L"&theme=dark" : L"&theme=light")); return; } // instrukcja programu
    if (c.o == O_AD) { run(L"https://pakersoft.com/?app=" + u16(g_ad.ad.id.empty() ? "paker" : g_ad.ad.id)); return; }
    if (c.o == O_SKIN) { if (g_s.skin != c.v) g_s.own = 1; g_s.skin = c.v; } else if (c.o == O_COL) { g_s.own = c.v == 5; if (c.v < 5) g_s.color = c.v; } else if (c.o == O_PLACE) g_s.right ^= 1 << c.v; else if (c.o == O_THEME) g_s.theme = c.v; else if (!o[c.o].v) setAutostart(!autostart()); else { *o[c.o].v = c.v < 0 ? !*o[c.o].v : c.v; if (o[c.o].v == &g_s.size) g_s.zoom = 100; }
    if (c.o < 100 && o[c.o].v == &g_s.icon) tray(g_s.icon ? NIM_ADD : NIM_DELETE);
    if (c.o < 100 && (o[c.o].v == &g_s.radial || o[c.o].v == &g_s.winMenu)) radialKey();
    if (c.o < 100 && o[c.o].v == &g_s.capsule) capApply();
    saveCfg(); wspolneDaj(); setTheme(); setLayout(); if (g_s.capsule) capDraw(true); BOOL d = g_t.dark; DwmSetWindowAttribute(g_set, 20, &d, 4); InvalidateRect(g_set, 0, 0);
}
static void fitSet(HWND h, UINT dpi, bool center) { // okno zawsze miesci sie na ekranie, takze przy duzym skalowaniu
    MONITORINFO mi = { sizeof mi }; GetMonitorInfoW(MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST), &mi); RECT wa = mi.rcWork, e = {}; DWORD st = (DWORD)GetWindowLongW(h, GWL_STYLE); AdjustWindowRectExForDpi(&e, st, 0, 0, dpi); int fw = e.right - e.left, fh = e.bottom - e.top;
    g_sk = min(dpi / 96.0, min((wa.bottom - wa.top - fh) / (double)SH_, (wa.right - wa.left - fw) / (double)SW_)); setLayout(); int w = (int)(SW_ * g_sk + .5) + fw, hh = (int)(SH_ * g_sk + .5) + fh; RECT r; GetWindowRect(h, &r); int x = r.left, y = r.top; if (center) { x = (wa.left + wa.right - w) / 2; y = (wa.top + wa.bottom - hh) / 2; }
    SetWindowPos(h, 0, max((int)wa.left, min(x, (int)wa.right - w)), max((int)wa.top, min(y, (int)wa.bottom - hh)), w, hh, SWP_NOZORDER | SWP_NOACTIVATE); InvalidateRect(h, 0, 0);
}
static LRESULT CALLBACK setProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_PAINT: paintBuf(h, paintSet); return 0; case WM_ERASEBKGND: return 1; case WM_DESTROY: g_set = 0; return 0;
    case WM_LBUTTONUP: { POINT p = { GET_X_LPARAM(l), GET_Y_LPARAM(l) }; for (size_t i = 0; i < g_ctl.size(); i++) if (PtInRect(&g_ctl[i].r, p)) { g_foc = -1; press((int)i); break; } return 0; }
    case WM_KEYDOWN: { int n = (int)g_ctl.size(); if (w == VK_TAB) { g_foc = (g_foc + (dn(VK_SHIFT) ? n - 1 + (g_foc < 0) : 1)) % n; InvalidateRect(h, 0, 0); } else if ((w == VK_SPACE || w == VK_RETURN) && g_foc >= 0) press(g_foc); else if (w == VK_ESCAPE || w == VK_RETURN) DestroyWindow(h); return 0; }
    case WM_SETTINGCHANGE: { setTheme(); BOOL d = g_t.dark; DwmSetWindowAttribute(h, 20, &d, 4); InvalidateRect(h, 0, 0); return 0; }
    case WM_DPICHANGED: { RECT* r = (RECT*)l; SetWindowPos(h, 0, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE); fitSet(h, LOWORD(w), false); return 0; }
    } return DefWindowProcW(h, m, w, l);
}
static void openSettings() {
    if (g_set) { ShowWindow(g_set, SW_RESTORE); toFront(g_set); return; } setTheme(); g_foc = -1; g_tab = 0; g_set = CreateWindowExW(0, L"PakerMenuSet", APPNAME, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, CW_USEDEFAULT, CW_USEDEFAULT, 100, 100, 0, 0, g_inst, 0); if (!g_set) return;
    BOOL dk = g_t.dark; DwmSetWindowAttribute(g_set, 20, &dk, 4); UINT d = GetDpiForWindow(g_set); fitSet(g_set, d ? d : 96, true); ShowWindow(g_set, SW_SHOW); toFront(g_set); loadAd();
}

// ---------- menu okna (Win + Alt + O): na wierzchu, przezroczystosc, zwijanie, chowanie, drugi monitor, blokada krzyzyka ----------
// Zwykle wywolania systemu z naszego procesu, bez wstrzykiwania kodu. Okna programow uruchomionych jako administrator sa poza zasiegiem.
struct Win { HWND h = 0; DWORD pid = 0; bool topSet = false, rolled = false, zoomed = false, locked = false, hidden = false, alphaSet = false, layered0 = false; int pct = 0, fullH = 0; UINT id = 0; };
static std::vector<Win> g_wins; static UINT g_winId = 100; static HWND g_prevFg;
static DWORD pidOf(HWND h) { DWORD p = 0; GetWindowThreadProcessId(h, &p); return p; }
static ws winFile() { ws c = cfgPath(); return c.substr(0, c.rfind(L'\\')) + L"\\windows.txt"; }
static void winSave() { // po awarii programu schowane i zwiniete okna wracaja przy nastepnym uruchomieniu
    std::string o; for (auto& x : g_wins) if (x.hidden || x.rolled || x.locked) { char b[120]; snprintf(b, sizeof b, "%llu %lu %d %d %d %d\n", (unsigned long long)(ULONG_PTR)x.h, (unsigned long)x.pid, (int)x.hidden, x.rolled ? x.fullH : 0, (int)x.zoomed, (int)x.locked); o += b; }
    if (o.empty()) { DeleteFileW(winFile().c_str()); return; }
    HANDLE f = CreateFileW(winFile().c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); if (f != INVALID_HANDLE_VALUE) { DWORD n; WriteFile(f, o.data(), (DWORD)o.size(), &n, 0); CloseHandle(f); }
}
static void winTray(DWORD op, const Win& x) { // schowane okno ma wlasna ikone przy zegarze
    NOTIFYICONDATAW n = { sizeof n }; n.hWnd = g_main; n.uID = x.id; if (op != NIM_DELETE) {
        DWORD_PTR r = 0; for (WPARAM k : { (WPARAM)ICON_SMALL2, (WPARAM)ICON_SMALL, (WPARAM)ICON_BIG }) if (!r) SendMessageTimeoutW(x.h, WM_GETICON, k, 0, SMTO_ABORTIFHUNG, 200, &r); if (!r) r = GetClassLongPtrW(x.h, GCLP_HICONSM); if (!r) r = GetClassLongPtrW(x.h, GCLP_HICON);
        n.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP; n.uCallbackMessage = WM_TRAY; n.hIcon = r ? (HICON)r : LoadIconW(0, IDI_APPLICATION); InternalGetWindowText(x.h, n.szTip, 127); if (!*n.szTip) lstrcpynW(n.szTip, APPNAME, 128); }
    Shell_NotifyIconW(op, &n);
}
static bool plain(const Win& x) { return !x.topSet && !x.rolled && !x.locked && !x.hidden && !x.alphaSet; }
static void winPrune() { // zamkniete okna i takie, ktore program pokazal sam
    bool ch = false; for (size_t i = 0; i < g_wins.size();) { auto& x = g_wins[i]; bool gone = !IsWindow(x.h) || pidOf(x.h) != x.pid; if (x.hidden && (gone || IsWindowVisible(x.h))) { winTray(NIM_DELETE, x); x.hidden = false; ch = true; } if (gone || plain(x)) { g_wins.erase(g_wins.begin() + i); ch = true; } else i++; }
    if (ch) winSave(); bool any = false; for (auto& x : g_wins) if (x.hidden) any = true; if (g_main) { if (any) SetTimer(g_main, 3, 2000, 0); else KillTimer(g_main, 3); }
}
static Win& winOf(HWND h) { for (auto& x : g_wins) if (x.h == h) return x; Win x; x.h = h; x.pid = pidOf(h); x.id = g_winId++; g_wins.push_back(x); return g_wins.back(); }
static HWND winTarget(HWND h) { // okno programu, a nie pulpit, pasek zadan ani nasze menu
    h = h ? GetAncestor(h, GA_ROOT) : 0; if (!h || !IsWindowVisible(h) || pidOf(h) == GetCurrentProcessId() || h == GetShellWindow()) return 0; wchar_t c[80] = L""; GetClassNameW(h, c, 80);
    for (auto x : { L"Shell_TrayWnd", L"Shell_SecondaryTrayWnd", L"Progman", L"WorkerW", L"Windows.UI.Core.CoreWindow", L"XamlExplorerHostIslandWindow", L"TopLevelWindowForOverflowXamlIsland", L"NotifyIconOverflowWindow", L"ForegroundStaging" }) if (!wcscmp(c, x)) return 0; return h;
}
static bool winReach(HWND h) { return !IsHungAppWindow(h) && PostMessageW(h, WM_NULL, 0, 0); } // system odmawia, gdy okno ma wyzsze uprawnienia
static bool isTop(HWND h) { return GetWindowLongPtrW(h, GWL_EXSTYLE) & WS_EX_TOPMOST; }
static bool winTop(HWND h, bool on) { SetWindowPos(h, on ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); bool ok = isTop(h) == on; if (ok) winOf(h).topSet = on; return ok; }
static bool winAlpha(HWND h, int pct) {
    auto& x = winOf(h); LONG_PTR e = GetWindowLongPtrW(h, GWL_EXSTYLE); if (!x.alphaSet) { x.layered0 = e & WS_EX_LAYERED; BYTE a; DWORD f; COLORREF k; if (x.layered0 && !GetLayeredWindowAttributes(h, &k, &a, &f)) return false; } // okno rysuje przezroczystosc samo
    if (!pct) { if (!x.alphaSet) return true; SetLayeredWindowAttributes(h, 0, 255, LWA_ALPHA); if (!x.layered0) { SetWindowLongPtrW(h, GWL_EXSTYLE, e & ~(LONG_PTR)WS_EX_LAYERED); RedrawWindow(h, 0, 0, RDW_ERASE | RDW_INVALIDATE | RDW_FRAME | RDW_ALLCHILDREN); } x.alphaSet = false; x.pct = 0; return true; }
    if (!(e & WS_EX_LAYERED)) SetWindowLongPtrW(h, GWL_EXSTYLE, e | WS_EX_LAYERED); if (!SetLayeredWindowAttributes(h, 0, (BYTE)(255 * (100 - pct) / 100), LWA_ALPHA)) return false; x.alphaSet = true; x.pct = pct; return true;
}
static bool winRoll(HWND h, bool on) {
    auto& x = winOf(h); RECT r; const UINT F = SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOSENDCHANGING; if (on == x.rolled) return true;
    if (!on) { GetWindowRect(h, &r); SetWindowPos(h, 0, r.left, r.top, r.right - r.left, x.fullH, F); if (x.zoomed) ShowWindow(h, SW_MAXIMIZE); x.rolled = x.zoomed = false; return true; }
    x.zoomed = IsZoomed(h); if (x.zoomed) ShowWindow(h, SW_RESTORE); GetWindowRect(h, &r); x.fullH = r.bottom - r.top; UINT d = GetDpiForWindow(h); if (!d) d = 96; int bar = GetSystemMetricsForDpi(SM_CYCAPTION, d) + GetSystemMetricsForDpi(SM_CYFRAME, d) + GetSystemMetricsForDpi(SM_CXPADDEDBORDER, d) + 1;
    RECT b; if (SUCCEEDED(DwmGetWindowAttribute(h, 5 /* DWMWA_CAPTION_BUTTON_BOUNDS */, &b, sizeof b)) && b.bottom < 200) bar = max(bar, (int)b.bottom + 1);
    if (x.fullH > bar) SetWindowPos(h, 0, r.left, r.top, r.right - r.left, bar, F); RECT q; GetWindowRect(h, &q); x.rolled = true; if (q.bottom - q.top <= bar + 12 && x.fullH > bar) return true;
    winRoll(h, false); return false; // program nie pozwala na tak niskie okno
}
static bool winHide(HWND h) { ShowWindow(h, SW_HIDE); if (IsWindowVisible(h)) return false; auto& x = winOf(h); x.hidden = true; winTray(NIM_ADD, x); return true; }
static void winShow(HWND h) { for (auto& x : g_wins) if (x.h == h && x.hidden) { ShowWindow(h, SW_SHOW); if (IsIconic(h)) ShowWindow(h, SW_RESTORE); SetForegroundWindow(h); x.hidden = false; winTray(NIM_DELETE, x); break; } }
static bool winLock(HWND h, bool on) { HMENU m = GetSystemMenu(h, FALSE); if (!m || EnableMenuItem(m, SC_CLOSE, MF_BYCOMMAND | (on ? MF_GRAYED : MF_ENABLED)) == -1) return false; SetWindowPos(h, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED); winOf(h).locked = on; return true; }
static RECT mapRect(const RECT& r, const RECT& a, const RECT& b) { // to samo miejsce na innym monitorze, zawsze w calosci widoczne
    int aw = max(1L, a.right - a.left), ah = max(1L, a.bottom - a.top), bw = b.right - b.left, bh = b.bottom - b.top, w = min((int)(r.right - r.left), bw), h = min((int)(r.bottom - r.top), bh);
    int x = b.left + MulDiv(r.left - a.left, bw, aw), y = b.top + MulDiv(r.top - a.top, bh, ah); x = max((int)b.left, min(x, (int)b.right - w)); y = max((int)b.top, min(y, (int)b.bottom - h)); return { x, y, x + w, y + h };
}
static BOOL CALLBACK enumMon(HMONITOR m, HDC, LPRECT, LPARAM l) { ((std::vector<HMONITOR>*)l)->push_back(m); return TRUE; }
static bool winMove(HWND h) {
    std::vector<HMONITOR> v; EnumDisplayMonitors(0, 0, enumMon, (LPARAM)&v); if (v.size() < 2) return false; HMONITOR c = MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST); size_t i = 0; while (i < v.size() && v[i] != c) i++; MONITORINFO a = { sizeof a }, b = { sizeof b }; GetMonitorInfoW(c, &a); GetMonitorInfoW(v[(i + 1) % v.size()], &b);
    bool z = IsZoomed(h); if (z) ShowWindow(h, SW_RESTORE); RECT r; GetWindowRect(h, &r); r = mapRect(r, a.rcWork, b.rcWork); for (int k = 0; k < 2; k++) SetWindowPos(h, 0, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_NOZORDER | SWP_NOACTIVATE); if (z) ShowWindow(h, SW_MAXIMIZE); return true; // drugi raz: po zmianie skali okno samo zmienia rozmiar
}
static void winReset(HWND h, bool all) { // all: takze to, co tylko zmienia wyglad
    for (size_t i = 0; i < g_wins.size(); i++) if (g_wins[i].h == h) { if (IsWindow(h) && pidOf(h) == g_wins[i].pid) { if (g_wins[i].hidden) winShow(h); if (!IsHungAppWindow(h)) { if (g_wins[i].rolled) winRoll(h, false); if (g_wins[i].locked) winLock(h, false); if (all) { if (g_wins[i].alphaSet) winAlpha(h, 0); if (g_wins[i].topSet) winTop(h, false); } } } break; }
}
static void winRestoreAll() { std::vector<HWND> v; for (auto& x : g_wins) v.push_back(x.h); for (HWND h : v) winReset(h, true); g_wins.clear(); winSave(); }
static void winRecover() { // poprzednim razem program nie zamknal sie normalnie
    FILE* f = _wfopen(winFile().c_str(), L"r"); if (!f) return; unsigned long long h; unsigned long p; int hid, full, zoom, lock;
    while (fscanf(f, "%llu %lu %d %d %d %d", &h, &p, &hid, &full, &zoom, &lock) == 6) { HWND w = (HWND)(ULONG_PTR)h; if (!IsWindow(w) || pidOf(w) != p) continue; auto& x = winOf(w); x.hidden = hid && !IsWindowVisible(w); x.rolled = full > 0; x.fullH = full; x.zoomed = zoom; x.locked = lock; }
    fclose(f); winRestoreAll();
}
static void winMenu(HWND t) {
    if (g_classic || g_popup) { EndMenu(); return; } winPrune(); t = winTarget(t); std::vector<HWND> hid; for (auto& x : g_wins) if (x.hidden) hid.push_back(x.h); if (!t && hid.empty()) { MessageBeep(MB_ICONWARNING); return; } hideMenu(); setTheme();
    enum { TOP = 1, ROLL, HIDE, MOVE, LOCK, RESET, ALPHA = 20, SHOWN = 200 }; HMENU m = CreatePopupMenu(); Win cur; if (t) for (auto& x : g_wins) if (x.h == t) cur = x;
    if (t) {
        AppendMenuW(m, isTop(t) ? MF_CHECKED : 0, TOP, T(L"Zawsze na wierzchu", L"Always on top")); HMENU a = CreatePopupMenu(); for (int p = 0; p <= 80; p += 10) AppendMenuW(a, cur.pct == p ? MF_CHECKED : 0, ALPHA + p, p ? (std::to_wstring(p) + L"%").c_str() : T(L"Brak", L"None")); AppendMenuW(m, MF_POPUP | (cur.pct ? MF_CHECKED : 0), (UINT_PTR)a, T(L"Przezroczystość", L"Transparency"));
        AppendMenuW(m, cur.rolled ? MF_CHECKED : 0, ROLL, T(L"Zwiń do paska tytułu", L"Roll up to title bar")); AppendMenuW(m, GetWindow(t, GW_OWNER) ? MF_GRAYED : 0 /* schowane okienko dialogowe potrafi sie samo zamknac */, HIDE, T(L"Schowaj przy zegarze", L"Hide near the clock")); AppendMenuW(m, GetSystemMetrics(SM_CMONITORS) > 1 ? 0 : MF_GRAYED, MOVE, T(L"Przenieś na drugi monitor", L"Move to the other monitor")); AppendMenuW(m, cur.locked ? MF_CHECKED : 0, LOCK, T(L"Zablokuj przycisk zamykania", L"Block the close button"));
        if (!plain(cur)) { AppendMenuW(m, MF_SEPARATOR, 0, 0); AppendMenuW(m, 0, RESET, T(L"Przywróć zwykłe okno", L"Reset this window")); } }
    if (!hid.empty()) { if (t) AppendMenuW(m, MF_SEPARATOR, 0, 0); for (size_t i = 0; i < hid.size() && i < 50; i++) { wchar_t b[80] = L""; InternalGetWindowText(hid[i], b, 80); ws s = ws(T(L"Pokaż: ", L"Show: ")) + b; for (size_t k = 0; (k = s.find(L'&', k)) != ws::npos; k += 2) s.insert(k, 1, L'&'); AppendMenuW(m, 0, SHOWN + i, s.c_str()); } }
    POINT p; GetCursorPos(&p); RECT r; if (t && GetWindowRect(t, &r) && !PtInRect(&r, p)) p = { r.left + S(40), r.top + S(34) }; // przy oknie, ktorego dotyczy
    g_classic = true; SetWindowPos(g_main, HWND_TOPMOST, p.x, p.y, 1, 1, SWP_SHOWWINDOW); toFront(g_main); int c = TrackPopupMenuEx(m, TPM_RETURNCMD, p.x, p.y, g_main, 0); g_classic = false; ShowWindow(g_main, SW_HIDE); PostMessageW(g_main, WM_NULL, 0, 0); DestroyMenu(m);
    if (c >= SHOWN) { if (c - SHOWN < (int)hid.size()) winShow(hid[c - SHOWN]); winPrune(); winSave(); return; } if (t) SetForegroundWindow(t); if (!c || !t || !IsWindow(t)) return;
    bool ok = winReach(t); if (ok) { if (c == TOP) ok = winTop(t, !isTop(t)); else if (c == ROLL) ok = winRoll(t, !cur.rolled); else if (c == HIDE) ok = winHide(t); else if (c == MOVE) ok = winMove(t); else if (c == LOCK) ok = winLock(t, !cur.locked); else if (c == RESET) winReset(t, true); else ok = winAlpha(t, c - ALPHA); }
    winPrune(); winSave(); if (!ok) MessageBoxW(0, T(L"Tego okna nie da się tak zmienić. Program na to nie pozwala albo działa jako administrator.", L"This window can’t be changed that way. The program doesn’t allow it or is running as administrator."), APPNAME, MB_ICONINFORMATION | MB_SETFOREGROUND | MB_TOPMOST);
}

// ---------- menu kolowe: 8 pierwszych przypietych wokol kursora ----------
struct RadItem { ws text, icon, cmd; int app = -1; };
static HWND g_rad; static std::vector<RadItem> g_ri; static int g_rsel = -1; static double g_rk = 1; static POINT g_rpt;
enum { RAD_N = 8, RAD_R = 142, RAD_C = 49, RAD_MID = 56, RAD_SIZE = 2 * (RAD_R + RAD_C + 7) };
static std::vector<RadItem> radialItems() {
    std::vector<RadItem> v; std::set<ws> used; auto& C = *g_cat; auto full = [&] { return v.size() >= RAD_N; };
    auto app = [&](int i) { if (!full() && used.insert(C.apps[i].key).second) v.push_back({ C.apps[i].name, iconPath(C.apps[i]), L"", i }); };
    for (auto& p : g_s.pins) {
        if (full()) break;
        if (p.compare(0, 5, L"file:") == 0) { ws c = p.substr(5), n = PathFindFileNameW(c.c_str()); if (used.insert(p).second) v.push_back({ n.empty() ? c : n, fileIcon(c), c }); continue; }
        auto i = C.byKey.find(p); if (i != C.byKey.end()) app(i->second); } // folderow menu Start nie da sie otworzyc jednym kliknieciem
    std::vector<std::pair<int, int>> f; for (size_t i = 0; g_s.frequent && i < C.apps.size(); i++) { auto& a = C.apps[i]; if (g_s.hidden.count(a.key) || junk(a) || (a.store && !g_s.store)) continue; auto r = g_s.runs.find(a.key); int u = a.use + (r == g_s.runs.end() ? 0 : r->second * 3); if (u) f.push_back({ -u, (int)i }); }
    std::sort(f.begin(), f.end()); size_t keep = v.size() < 6 ? 6 : v.size(); for (auto& x : f) if (v.size() < keep) app(x.second); // zostaje miejsce na foldery
    for (int i : { 1, 0, 7, 5, 2, 8, 10, 6 }) if (!full()) v.push_back({ T(PLACES[i].pl, PLACES[i].en), PLACES[i].icon ? PLACES[i].icon : PLACES[i].cmd, PLACES[i].cmd });
    return v;
}
static int radialAt(int x, int y, int n, double k) { // -1 srodek; liczy sie kierunek, nie trafienie w kolko
    double c = RAD_SIZE * k / 2, dx = x - c, dy = y - c; if (n < 1 || hypot(dx, dy) < RAD_MID * k) return -1;
    double a = atan2(dx, -dy) / 6.283185307179586 * n; return ((int)floor(a + .5) % n + n) % n;
}
static void radialDraw() {
    using namespace Gdiplus; double k = g_rk; int z = (int)(RAD_SIZE * k); HDC sc = GetDC(0), dc = CreateCompatibleDC(sc); BITMAPINFO bi = {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), z, -z, 1, 32, BI_RGB }; void* bits = 0;
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); if (!bm) { DeleteDC(dc); ReleaseDC(0, sc); return; }
    { Bitmap b(z, z, z * 4, PixelFormat32bppPARGB, (BYTE*)bits); Graphics g(&b); g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetInterpolationMode(InterpolationModeHighQualityBicubic); g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit); g.Clear(Color(0, 0, 0, 0));
        auto col = [](COLORREF c, int a = 255) { return Color((BYTE)a, GetRValue(c), GetGValue(c), GetBValue(c)); }; auto disc = [&](double x, double y, double r, Color c) { SolidBrush q(c); g.FillEllipse(&q, (REAL)((x - r) * k), (REAL)((y - r) * k), (REAL)(2 * r * k), (REAL)(2 * r * k)); };
        const wchar_t* fn = g_lang == 13 ? L"Microsoft YaHei UI" : L"Segoe UI"; StringFormat sf; sf.SetAlignment(StringAlignmentCenter); sf.SetTrimming(StringTrimmingEllipsisCharacter); sf.SetFormatFlags(StringFormatFlagsLineLimit); double C = RAD_SIZE / 2.0;
        disc(C, C, C - 1, col(g_t.line, 235)); disc(C, C, C - 2, col(g_t.bg2, 235)); int n = (int)g_ri.size();
        for (int i = 0; i < n; i++) {
            auto& r = g_ri[i]; double a = 6.283185307179586 * i / n, x = C + sin(a) * RAD_R, y = C - cos(a) * RAD_R; bool on = i == g_rsel; disc(x, y, RAD_C, col(on ? g_t.accent : g_t.line)); disc(x, y, RAD_C - 1, col(on ? g_t.accent : g_t.bg));
            int is = (int)(32 * k); if (HBITMAP h = getIcon(r.icon, is)) { BITMAP m; if (GetObjectW(h, sizeof m, &m) && m.bmBitsPixel == 32) { int w = m.bmWidth, hh = abs(m.bmHeight); std::vector<DWORD> px(w * hh); BITMAPINFO q = {}; q.bmiHeader = { sizeof(BITMAPINFOHEADER), w, -hh, 1, 32, BI_RGB }; GetDIBits(sc, h, 0, hh, px.data(), &q, DIB_RGB_COLORS);
                Bitmap ic(w, hh, w * 4, PixelFormat32bppPARGB, (BYTE*)px.data()); double s = min(1.0, min(is / (double)w, is / (double)hh)); g.DrawImage(&ic, (REAL)(x * k - w * s / 2), (REAL)((y - 15) * k - hh * s / 2), (REAL)(w * s), (REAL)(hh * s)); } }
            Font f(fn, (REAL)(11.5 * k), FontStyleRegular, UnitPixel); SolidBrush t(col(on ? onAccent(g_t.accent) : g_t.text)); g.DrawString(r.text.c_str(), -1, &f, RectF((REAL)((x - 40) * k), (REAL)((y + 4) * k), (REAL)(80 * k), (REAL)(33 * k)), &sf, &t);
        }
        disc(C, C, RAD_MID, col(RGB(242, 101, 34))); disc(C, C, RAD_MID - 2, col(g_t.bg)); Font f(fn, (REAL)(13 * k), FontStyleBold, UnitPixel); SolidBrush t(col(g_t.text)); sf.SetLineAlignment(StringAlignmentCenter);
        ws m = g_rsel < 0 ? L"Start" : g_ri[g_rsel].text; g.DrawString(m.c_str(), -1, &f, RectF((REAL)((C - 46) * k), (REAL)((C - 34) * k), (REAL)(92 * k), (REAL)(68 * k)), &sf, &t); }
    HGDIOBJ o = SelectObject(dc, bm); POINT zero = {}; SIZE sz = { z, z }; BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA }; UpdateLayeredWindow(g_rad, sc, 0, &sz, dc, &zero, 0, &bf, ULW_ALPHA); SelectObject(dc, o); DeleteObject(bm); DeleteDC(dc); ReleaseDC(0, sc);
}
static void radialHide() { if (IsWindowVisible(g_rad)) ShowWindow(g_rad, SW_HIDE); }
static void radialRun(int i) {
    radialHide(); if (i < 0 || i >= (int)g_ri.size()) { PostMessageW(g_main, WM_TOGGLE, 0, 0); return; }
    RadItem r = g_ri[i]; if (r.app >= 0 && r.app < (int)g_cat->apps.size()) runApp(g_cat->apps[r.app]); else run(r.cmd);
}
static void radialShow() {
    if (IsWindowVisible(g_rad)) { radialHide(); return; } if (g_classic || g_popup) return; g_prevFg = GetForegroundWindow(); hideMenu(); setTheme(); POINT p; GetCursorPos(&p); MONITORINFO mi = { sizeof mi }; GetMonitorInfoW(MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST), &mi); RECT w = mi.rcWork;
    SetWindowPos(g_rad, 0, p.x, p.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE); UINT d = GetDpiForWindow(g_rad); g_rk = min((d ? d : 96) / 96.0, (double)min(w.right - w.left, w.bottom - w.top) / RAD_SIZE); int z = (int)(RAD_SIZE * g_rk);
    g_ri = radialItems(); g_rsel = -1; g_rpt = { -1, -1 }; SetWindowPos(g_rad, HWND_TOPMOST, max((int)w.left, min((int)p.x - z / 2, (int)w.right - z)), max((int)w.top, min((int)p.y - z / 2, (int)w.bottom - z)), z, z, SWP_NOACTIVATE); radialDraw(); ShowWindow(g_rad, SW_SHOW); toFront(g_rad);
}
static LRESULT CALLBACK radProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    int n = (int)g_ri.size(); auto pick = [&](int i) { if (i != g_rsel) { g_rsel = i; radialDraw(); } };
    switch (m) {
    case WM_ACTIVATE: if (LOWORD(w) == WA_INACTIVE) radialHide(); return 0;
    case WM_MOUSEMOVE: { POINT p = { GET_X_LPARAM(l), GET_Y_LPARAM(l) }; if (p.x == g_rpt.x && p.y == g_rpt.y) return 0; bool first = g_rpt.x < 0; g_rpt = p; if (!first) pick(radialAt(p.x, p.y, n, g_rk)); return 0; }
    case WM_LBUTTONUP: radialRun(radialAt(GET_X_LPARAM(l), GET_Y_LPARAM(l), n, g_rk)); return 0;
    case WM_RBUTTONUP: radialHide(); if (g_s.winMenu) PostMessageW(g_main, WM_WINMENU, (WPARAM)g_prevFg, 0); return 0; // prawy przycisk: menu okna, ktore bylo na wierzchu
    case WM_CLOSE: radialHide(); return 0;
    case WM_SYSKEYDOWN: case WM_KEYDOWN: if (w >= '1' && w < (WPARAM)('1' + n)) radialRun((int)w - '1'); else if (w == VK_ESCAPE) radialHide(); else if (w == VK_RETURN || w == VK_SPACE) radialRun(g_rsel); else if (n && (w == VK_RIGHT || w == VK_DOWN || w == VK_TAB)) pick((g_rsel + 1) % n); else if (n && (w == VK_LEFT || w == VK_UP)) pick(g_rsel <= 0 ? n - 1 : g_rsel - 1); return 0;
    } return DefWindowProcW(h, m, w, l);
}

// ---------- kapsula: maly pasek z zegarem, minutnikiem, bateria i glosnoscia ----------
static HWND g_cap; enum { C_CLOCK, C_TIMER, C_BAT, C_VOL }; struct CSeg { int kind; ws text; double x, w; };
static std::vector<CSeg> g_cs; static int g_chov = -1; static double g_ck = 1; static ws g_csig; static const int CAP_H = 36;
static std::atomic<int> g_vol{ -1 }, g_mut{ 0 }, g_volAdd{ 0 }, g_volMute{ 0 }; static HANDLE g_vev; // -1 = brak urzadzenia dzwiekowego
static ULONGLONG g_tmEnd, g_tmLeft; static bool g_ring; static DWORD g_ringAt; // koniec wedlug zegara, wiec minutnik liczy takze w uspieniu; g_tmLeft = wstrzymany
static void volWorker() { // osobny watek: zawieszona usluga dzwieku nie zatrzyma menu
    CoInitializeEx(0, COINIT_MULTITHREADED); IMMDeviceEnumerator* en = 0; IAudioEndpointVolume* ev = 0; ws id;
    for (;;) {
        WaitForSingleObject(g_vev, g_s.capsule ? 1000 : INFINITE); if (!g_s.capsule) continue;
        if (!en) CoCreateInstance(__uuidof(MMDeviceEnumerator), 0, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void**)&en);
        IMMDevice* d = 0; LPWSTR s = 0; if (en && SUCCEEDED(en->GetDefaultAudioEndpoint(eRender, eConsole, &d)) && SUCCEEDED(d->GetId(&s))) {
            if (id != s || !ev) { if (ev) ev->Release(); ev = 0; id = s; d->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, 0, (void**)&ev); }
        } else if (ev) { ev->Release(); ev = 0; id.clear(); }
        CoTaskMemFree(s); if (d) d->Release(); int add = g_volAdd.exchange(0), flip = g_volMute.exchange(0), v = -1; BOOL mu = FALSE; float f = 0;
        if (ev && SUCCEEDED(ev->GetMasterVolumeLevelScalar(&f)) && SUCCEEDED(ev->GetMute(&mu))) {
            if (add) { f = max(0.f, min(1.f, f + add / 100.f)); ev->SetMasterVolumeLevelScalar(f, 0); if (mu && add > 0) ev->SetMute(mu = FALSE, 0); }
            if (flip & 1) ev->SetMute(mu = !mu, 0); v = (int)(f * 100 + .5f);
        } else if (ev) { ev->Release(); ev = 0; }
        bool ch = v != g_vol || (mu != 0) != (g_mut != 0); g_vol = v; g_mut = mu != 0; if (ch) PostMessageW(g_cap, WM_CAPTICK, 0, 0);
    }
}
static ws tmText(ULONGLONG ms) { ULONGLONG s = (ms + 999) / 1000; wchar_t b[24]; if (s >= 3600) swprintf(b, 24, L"%d:%02d:%02d", (int)(s / 3600), (int)(s / 60 % 60), (int)(s % 60)); else swprintf(b, 24, L"%d:%02d", (int)(s / 60), (int)(s % 60)); return b; }
static ULONGLONG tmLeft() { if (g_tmLeft) return g_tmLeft; ULONGLONG n = nowFt(); return g_tmEnd > n ? (g_tmEnd - n) / 10000 : 0; }
static void ringStop() { if (g_ring) { g_ring = false; PlaySoundW(0, 0, 0); } }
static void tmSet(ULONGLONG ms) { ringStop(); g_tmLeft = 0; g_tmEnd = ms ? nowFt() + ms * 10000 : 0; }
static std::vector<CSeg> capSegs() {
    std::vector<CSeg> v; wchar_t a[64] = L"", b[64] = L""; GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, TIME_NOSECONDS, 0, 0, a, 64); GetDateFormatEx(u16(LCODE[g_lang]).c_str(), 0, 0, g_lang == 13 ? L"M月d日 ddd" : L"ddd d MMM", b, 64, 0); v.push_back({ C_CLOCK, ws(a) + L"  " + b, 0, 0 });
    v.push_back({ C_TIMER, g_ring ? ws(T(L"Koniec czasu!", L"Time’s up!")) : g_tmEnd || g_tmLeft ? tmText(tmLeft()) : L"", 0, 0 });
    SYSTEM_POWER_STATUS p; if (GetSystemPowerStatus(&p) && !(p.BatteryFlag & 128) && p.BatteryLifePercent <= 100) v.push_back({ C_BAT, std::to_wstring(p.BatteryLifePercent) + L"%", 0, 0 }); // 128: komputer bez baterii
    int q = g_vol; if (q >= 0) v.push_back({ C_VOL, g_mut ? L"" : std::to_wstring(q) + L"%", 0, 0 }); return v;
}
static double capLay(std::vector<CSeg>& v, std::function<double(const ws&)> tw) { double x = 6; for (auto& s : v) { s.x = x; s.w = 20 + (s.kind == C_CLOCK ? 0 : s.kind == C_BAT ? 24 : 18) + (s.text.empty() ? 0 : tw(s.text) + (s.kind == C_CLOCK ? 0 : 6)); x += s.w; } return x + 6; }
static POINT capPos(RECT a, int cx, int y, int w, int h) { return { max((int)a.left, min(cx - w / 2, (int)a.right - w)), max((int)a.top, min(y, (int)a.bottom - h)) }; } // srodek jest pamietany, wiec zmiana szerokosci nie przesuwa kapsuly
static int capAt(double x) { for (size_t i = 0; i < g_cs.size(); i++) if (x >= g_cs[i].x && x < g_cs[i].x + g_cs[i].w) return (int)i; return -1; }
static bool fullScreen(HMONITOR m) { // film albo gra na calym ekranie: kapsula znika
    HWND f = GetForegroundWindow(); if (!f || MonitorFromWindow(f, MONITOR_DEFAULTTONEAREST) != m || pidOf(f) == GetCurrentProcessId()) return false; wchar_t c[64] = L""; GetClassNameW(f, c, 64); for (auto x : { L"Progman", L"WorkerW", L"Shell_TrayWnd", L"Shell_SecondaryTrayWnd", L"Windows.UI.Core.CoreWindow", L"XamlExplorerHostIslandWindow" }) if (!wcscmp(c, x)) return false;
    RECT r; MONITORINFO mi = { sizeof mi }; if (!GetWindowRect(f, &r) || !GetMonitorInfoW(m, &mi)) return false; RECT& a = mi.rcMonitor; if (r.left > a.left || r.top > a.top || r.right < a.right || r.bottom < a.bottom) return false;
    return (GetWindowLongPtrW(f, GWL_STYLE) & WS_CAPTION) != WS_CAPTION || !IsZoomed(f); // zmaksymalizowane zwykle okno to nie pelny ekran
}
static void capDraw(bool force) {
    using namespace Gdiplus; if (!g_cap) return; if (!g_s.capsule) { ShowWindow(g_cap, SW_HIDE); g_csig.clear(); return; }
    MONITORINFO mi = { sizeof mi }; bool own = g_s.capX != INT_MIN; POINT at = { own ? g_s.capX : 0, own ? g_s.capY : 0 }; HMONITOR mon = MonitorFromPoint(at, own ? MONITOR_DEFAULTTONEAREST : MONITOR_DEFAULTTOPRIMARY); GetMonitorInfoW(mon, &mi); if (!own) at = { (mi.rcWork.left + mi.rcWork.right) / 2, mi.rcWork.top };
    if (g_ring ? game() : fullScreen(mon)) { ShowWindow(g_cap, SW_HIDE); g_csig.clear(); return; }
    auto v = capSegs(); SYSTEM_POWER_STATUS ps = {}; GetSystemPowerStatus(&ps); bool chg = ps.ACLineStatus == 1, blink = g_ring && GetTickCount() / 500 % 2; ws sig, name; for (auto& s : v) { sig += std::to_wstring(s.kind) + s.text + L"|"; if (!s.text.empty()) name += (name.empty() ? L"" : L", ") + s.text; }
    sig += std::to_wstring(g_t.accent) + std::to_wstring(g_t.bg) + std::to_wstring(chg) + std::to_wstring(blink) + std::to_wstring(g_t.dark) + std::to_wstring(g_chov) + std::to_wstring(g_tmLeft != 0); if (!force && sig == g_csig && IsWindowVisible(g_cap)) return; g_csig = sig;
    if (MonitorFromWindow(g_cap, MONITOR_DEFAULTTONEAREST) != mon) SetWindowPos(g_cap, 0, at.x, at.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE); UINT d = GetDpiForWindow(g_cap); double k = g_ck = (d ? d : 96) / 96.0;
    HDC sc = GetDC(0), dc = CreateCompatibleDC(sc); Font f(g_lang == 13 ? L"Microsoft YaHei UI" : L"Segoe UI Semibold", (REAL)(14 * k), FontStyleRegular, UnitPixel); StringFormat sf(StringFormat::GenericTypographic()); sf.SetLineAlignment(StringAlignmentCenter); sf.SetFormatFlags(sf.GetFormatFlags() | StringFormatFlagsNoWrap | StringFormatFlagsMeasureTrailingSpaces);
    double tot; { Graphics m(sc); m.SetTextRenderingHint(TextRenderingHintAntiAlias); tot = capLay(v, [&](const ws& s) { RectF r; m.MeasureString(s.c_str(), -1, &f, PointF(0, 0), &sf, &r); return r.Width / k + 1; }); } g_cs = v;
    int w = (int)ceil(tot * k), h = (int)(CAP_H * k + .5); BITMAPINFO bi = {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB }; void* bits = 0; HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); if (!bm) { DeleteDC(dc); ReleaseDC(0, sc); return; }
    { Bitmap b(w, h, w * 4, PixelFormat32bppPARGB, (BYTE*)bits); Graphics g(&b); g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetPixelOffsetMode(PixelOffsetModeHalf); g.SetTextRenderingHint(TextRenderingHintAntiAlias); g.Clear(Color(0, 0, 0, 0));
        auto col = [](COLORREF c, int a = 255) { return Color((BYTE)a, GetRValue(c), GetGValue(c), GetBValue(c)); }; const COLORREF OR = RGB(242, 101, 34);
        auto pill = [&](double x, double y, double pw, double ph, Color c) { GraphicsPath p; REAL X = (REAL)(x * k), Y = (REAL)(y * k), Q = (REAL)(ph * k), W2 = (REAL)(pw * k); p.AddArc(X, Y, Q, Q, 90, 180); p.AddArc(X + W2 - Q, Y, Q, Q, 270, 180); p.CloseFigure(); SolidBrush q(c); g.FillPath(&q, &p); };
        double fw = w / k; pill(0, 0, fw, CAP_H, col(g_t.dark ? RGB(74, 86, 108) : RGB(196, 205, 218))); pill(1, 1, fw - 2, CAP_H - 2, col(g_t.bg)); double cy = CAP_H / 2.0;
        for (size_t i = 0; i < v.size(); i++) {
            auto& s = v[i]; bool al = s.kind == C_TIMER && g_ring; if (al) pill(s.x, 4, s.w, CAP_H - 8, col(blink ? OR : mix(g_t.bg, OR, .3))); else if ((int)i == g_chov && s.kind != C_CLOCK) pill(s.x, 4, s.w, CAP_H - 8, col(mix(g_t.bg, g_t.accent, g_t.dark ? .28 : .14)));
            bool low = s.kind == C_BAT && !chg && ps.BatteryLifePercent <= 20; COLORREF tc = al && blink ? RGB(0, 0, 0) : low ? newText() : g_t.text; Pen p(col(tc), (REAL)(1.6 * k)); p.SetStartCap(LineCapRound); p.SetEndCap(LineCapRound); p.SetLineJoin(LineJoinRound); SolidBrush q(col(tc)); double x = s.x + 10, tx = x; auto P = [&](double a, double c) { return PointF((REAL)(a * k), (REAL)(c * k)); };
            if (s.kind == C_TIMER) { double cx = x + 9, my = cy + 1; g.DrawEllipse(&p, (REAL)((cx - 6.5) * k), (REAL)((my - 6.5) * k), (REAL)(13 * k), (REAL)(13 * k)); g.DrawLine(&p, P(cx - 2, my - 9), P(cx + 2, my - 9)); if (g_tmLeft) { g.DrawLine(&p, P(cx - 2, my - 2.5), P(cx - 2, my + 2.5)); g.DrawLine(&p, P(cx + 2, my - 2.5), P(cx + 2, my + 2.5)); } else { g.DrawLine(&p, P(cx, my), P(cx, my - 3.5)); g.DrawLine(&p, P(cx, my), P(cx + 2.5, my)); } tx += 24; }
            if (s.kind == C_BAT) { g.DrawRectangle(&p, (REAL)((x + 1) * k), (REAL)((cy - 5.5) * k), (REAL)(18 * k), (REAL)(11 * k)); g.FillRectangle(&q, (REAL)((x + 20.5) * k), (REAL)((cy - 2) * k), (REAL)(2 * k), (REAL)(4 * k)); if (chg) { PointF z[] = { P(x + 11.5, cy - 4.5), P(x + 6.5, cy + .8), P(x + 9.6, cy + .8), P(x + 8.5, cy + 4.5), P(x + 13.5, cy - .8), P(x + 10.4, cy - .8) }; g.FillPolygon(&q, z, 6); } else g.FillRectangle(&q, (REAL)((x + 3) * k), (REAL)((cy - 3.5) * k), (REAL)(14 * ps.BatteryLifePercent / 100.0 * k), (REAL)(7 * k)); tx += 30; }
            if (s.kind == C_VOL) { PointF z[] = { P(x + 1, cy - 2.5), P(x + 4, cy - 2.5), P(x + 8, cy - 6), P(x + 8, cy + 6), P(x + 4, cy + 2.5), P(x + 1, cy + 2.5) }; g.FillPolygon(&q, z, 6); g.DrawPolygon(&p, z, 6); if (g_mut) { g.DrawLine(&p, P(x + 11.5, cy - 2.5), P(x + 16.5, cy + 2.5)); g.DrawLine(&p, P(x + 16.5, cy - 2.5), P(x + 11.5, cy + 2.5)); } else for (int n = 0; n < (g_vol > 50 ? 2 : g_vol > 0 ? 1 : 0); n++) { double r = 3.5 + n * 4; g.DrawArc(&p, (REAL)((x + 9 - r) * k), (REAL)((cy - r) * k), (REAL)(2 * r * k), (REAL)(2 * r * k), -45, 90); } tx += 24; }
            if (!s.text.empty()) g.DrawString(s.text.c_str(), -1, &f, RectF((REAL)(tx * k), 0, (REAL)((s.w + 20) * k), (REAL)h), &sf, &q);
        } }
    POINT pos = capPos(mi.rcWork, at.x, at.y, w, h), zero = {}; SIZE sz = { w, h }; BLENDFUNCTION bf = { AC_SRC_OVER, 0, 245, AC_SRC_ALPHA }; HGDIOBJ o = SelectObject(dc, bm); UpdateLayeredWindow(g_cap, sc, &pos, &sz, dc, &zero, 0, &bf, ULW_ALPHA); SelectObject(dc, o); DeleteObject(bm); DeleteDC(dc); ReleaseDC(0, sc);
    SetWindowTextW(g_cap, name.c_str()); if (!IsWindowVisible(g_cap)) SetWindowPos(g_cap, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}
static void capTick() {
    if (g_tmEnd && !g_tmLeft && nowFt() >= g_tmEnd) { g_tmEnd = 0; g_ring = true; g_ringAt = GetTickCount(); ws s = known(FOLDERID_Windows) + L"\\Media\\Alarm01.wav"; if (!PlaySoundW(s.c_str(), 0, SND_FILENAME | SND_ASYNC | SND_LOOP | SND_NODEFAULT)) MessageBeep(MB_ICONWARNING); }
    if (g_ring && g_ringAt && GetTickCount() - g_ringAt > 30000) { PlaySoundW(0, 0, 0); g_ringAt = 0; } // dzwiek milknie po pol minuty, napis zostaje do klikniecia
    static int cur = 0; int want = !g_s.capsule ? 0 : g_ring || (g_tmEnd && !g_tmLeft) ? 250 : 1000; if (want != cur) { cur = want; if (want) SetTimer(g_cap, 1, want, 0); else KillTimer(g_cap, 1); }
    capDraw(false);
}
static void capApply() { if (!g_s.capsule) tmSet(0); SetEvent(g_vev); capTick(); }
static int capPopup(HMENU m) { // jak w menu okna: menu potrzebuje okna na wierzchu
    RECT r; GetWindowRect(g_cap, &r); POINT p; GetCursorPos(&p); MONITORINFO mi = { sizeof mi }; GetMonitorInfoW(MonitorFromWindow(g_cap, MONITOR_DEFAULTTONEAREST), &mi); bool up = r.bottom > (mi.rcWork.top + mi.rcWork.bottom) / 2; HWND was = GetForegroundWindow();
    g_classic = true; SetWindowPos(g_main, HWND_TOPMOST, p.x, p.y, 1, 1, SWP_SHOWWINDOW); toFront(g_main); int c = TrackPopupMenuEx(m, TPM_RETURNCMD | (up ? TPM_BOTTOMALIGN : 0), p.x, up ? r.top : r.bottom, g_main, 0); g_classic = false; ShowWindow(g_main, SW_HIDE); PostMessageW(g_main, WM_NULL, 0, 0); DestroyMenu(m); if (was && IsWindow(was)) SetForegroundWindow(was); return c;
}
static void capTimer() {
    if (g_ring) { ringStop(); capTick(); return; } if (g_classic || g_popup) { EndMenu(); return; } setTheme(); enum { PAUSE = 1000, MORE, STOP }; HMENU m = CreatePopupMenu();
    if (g_tmEnd || g_tmLeft) { AppendMenuW(m, 0, PAUSE, g_tmLeft ? T(L"Wznów minutnik", L"Resume timer") : T(L"Wstrzymaj minutnik", L"Pause timer")); AppendMenuW(m, 0, MORE, T(L"Dodaj 5 minut", L"Add 5 minutes")); AppendMenuW(m, 0, STOP, T(L"Zatrzymaj minutnik", L"Stop timer")); }
    else for (int i : { 1, 3, 5, 10, 15, 20, 25, 30, 45, 60, 90, 120 }) AppendMenuW(m, 0, i, (std::to_wstring(i) + T(L" min", L" min")).c_str());
    int c = capPopup(m); if (!c) return; ULONGLONG l = tmLeft(); bool ran = g_tmEnd || g_tmLeft;
    if (c == STOP) tmSet(0); else if (c < PAUSE) tmSet(c * 60000ULL); else if (!ran) return; /* czas skonczyl sie przy otwartym menu */ else if (c == PAUSE) { if (g_tmLeft) tmSet(l); else { g_tmLeft = max(1ULL, l); g_tmEnd = 0; } } else if (g_tmLeft) g_tmLeft += 300000; else g_tmEnd += 300000ULL * 10000; capTick();
}
static LRESULT CALLBACK capProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    static POINT dn0; static int ox, oy; static bool down, drag; static int wheel;
    switch (m) {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE; case WM_TIMER: case WM_CAPTICK: capTick(); return 0; case WM_DPICHANGED: return 0; case WM_CLOSE: return 0;
    case WM_LBUTTONDOWN: { GetCursorPos(&dn0); RECT r; GetWindowRect(h, &r); ox = (r.left + r.right) / 2 - dn0.x; oy = r.top - dn0.y; down = true; drag = false; SetCapture(h); return 0; }
    case WM_MOUSEMOVE: { POINT p; GetCursorPos(&p); if (down) { if (!drag && abs(p.x - dn0.x) < 5 && abs(p.y - dn0.y) < 5) return 0; drag = true; g_s.capX = p.x + ox; g_s.capY = p.y + oy; g_chov = -1; capDraw(true); return 0; }
        TRACKMOUSEEVENT t = { sizeof t, TME_LEAVE, h, 0 }; TrackMouseEvent(&t); int i = capAt(GET_X_LPARAM(l) / g_ck); if (i != g_chov) { g_chov = i; capDraw(false); } return 0; }
    case WM_MOUSELEAVE: g_chov = -1; capDraw(false); return 0; case WM_CAPTURECHANGED: down = false; return 0;
    case WM_LBUTTONUP: { if (!down) return 0; bool dr = drag; down = drag = false; ReleaseCapture();
        if (dr) { // tuz przy krawedzi przykleja sie do niej
            RECT r; GetWindowRect(h, &r); MONITORINFO mi = { sizeof mi }; GetMonitorInfoW(MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST), &mi); RECT a = mi.rcWork; int e = (int)(14 * g_ck), hw = (r.right - r.left) / 2, x = (r.left + r.right) / 2, y = r.top; if (r.left - a.left < e) x = a.left + hw; else if (a.right - r.right < e) x = a.right - hw; else if (abs(x - (a.left + a.right) / 2) < e) x = (a.left + a.right) / 2; if (y - a.top < e) y = a.top; else if (a.bottom - r.bottom < e) y = a.bottom - (r.bottom - r.top);
            g_s.capX = x; g_s.capY = y; saveCfg(); capDraw(true); return 0; }
        int i = capAt(GET_X_LPARAM(l) / g_ck); if (i < 0) return 0; int kd = g_cs[i].kind; if (kd == C_TIMER) capTimer(); else if (kd == C_BAT) run(L"ms-settings:powersleep"); else if (kd == C_VOL) { g_volMute++; SetEvent(g_vev); } return 0; }
    case WM_MOUSEWHEEL: { wheel += GET_WHEEL_DELTA_WPARAM(w); int n = wheel / WHEEL_DELTA; wheel -= n * WHEEL_DELTA; if (n) { g_volAdd += n * 2; SetEvent(g_vev); } return 0; }
    case WM_RBUTTONUP: { if (g_classic || g_popup) { EndMenu(); return 0; } setTheme(); HMENU q = CreatePopupMenu(); AppendMenuW(q, 0, 1, T(L"Ustawienia", L"Settings")); AppendMenuW(q, 0, 2, T(L"Wyłącz kapsułę", L"Turn off capsule")); int c = capPopup(q); if (c == 1) openSettings(); if (c == 2) { g_s.capsule = 0; saveCfg(); capApply(); if (g_set) InvalidateRect(g_set, 0, 0); } return 0; }
    } return DefWindowProcW(h, m, w, l);
}

// ---------- okno glowne (ukryte) ----------
static UINT g_tbCreated; static bool g_quiet; // start razem z Windows: ikony wszystkich programow dopiero po chwili, zeby nie spowalniac logowania
static void tray(DWORD op) { // ikona przy zegarze
    NOTIFYICONDATAW n = { sizeof n }; n.hWnd = g_main; n.uID = 1; n.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP; n.uCallbackMessage = WM_TRAY; n.hIcon = (HICON)LoadImageW(g_inst, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_SHARED); lstrcpynW(n.szTip, APPNAME, 128); Shell_NotifyIconW(op, &n); }
static LRESULT CALLBACK mainProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == moduly::komunikat() && m) { // zmiana w ustawieniach paska
        wspolneWez(); setLang(); setTheme(); saveCfg(); if (g_set) { SetWindowTextW(g_set, APPNAME); setLayout(); BOOL d = g_t.dark; DwmSetWindowAttribute(g_set, 20, &d, 4); InvalidateRect(g_set, 0, 0); }
        if (IsWindowVisible(g_menu)) InvalidateRect(g_menu, 0, 0); if (g_s.icon) tray(NIM_MODIFY); if (g_s.capsule) capDraw(true); return 0; }
    if (m == g_tbCreated && m) { if (g_s.icon) tray(NIM_ADD); for (auto& x : g_wins) if (x.hidden) winTray(NIM_ADD, x); SetEvent(g_bev); return 0; }
    switch (m) {
    case WM_WINMENU: winMenu((HWND)w); return 0; case WM_ENDSESSION: if (w) winRestoreAll(); return 0;
    case WM_HOTKEY: if (w == 2) { if (active() && !game()) { radialHide(); winMenu(GetForegroundWindow()); } return 0; } [[fallthrough]]; case WM_RADIAL: if (m == WM_HOTKEY && !active()) return 0; radialShow(); return 0;
    case WM_TOGGLE: radialHide(); if (g_classic) { EndMenu(); return 0; } if (g_popup) { EndMenu(); hideMenu(); return 0; } if (IsWindowVisible(g_menu)) hideMenu(); else showMenu(w == 1, { GET_X_LPARAM(l), GET_Y_LPARAM(l) }, false); return 0;
    case WM_REMOTE: if (g_classic || g_popup) { EndMenu(); SetTimer(h, 10 + (UINT)w, 50, 0); return 0; } if (w == 1) openSettings(); else if (w == 2) DestroyWindow(h); else if (w == 3) radialShow(); else PostMessageW(h, WM_TOGGLE, 0, 0); return 0;
    case WM_CATALOG: { auto* p = (std::shared_ptr<Catalog>*)l; if (g_classic || g_popup) { SetTimer(h, 1, 300, 0); static std::shared_ptr<Catalog> hold; hold = *p; delete p; SetPropW(h, L"cat", (HANDLE)&hold); return 0; }
        g_cat = *p; delete p; g_scanning = false;
        if (g_s.first && !g_cat->apps.empty()) { g_s.first = false; const wchar_t* d[] = { L"file explorer", L"explorer.lnk", L"microsoft edge", L"windowsnotepad", L"windowscalculator" }; for (auto x : d) for (auto& a : g_cat->apps) if (lower(a.path).find(x) != ws::npos && std::find(g_s.pins.begin(), g_s.pins.end(), a.key) == g_s.pins.end()) { g_s.pins.push_back(a.key); break; } saveCfg(); }
        for (auto& k : g_s.pins) { if (k.compare(0, 5, L"file:") == 0) getIcon(fileIcon(k.substr(5)), S(20)); auto i = g_cat->byKey.find(k); if (i != g_cat->byKey.end()) { getIcon(iconPath(g_cat->apps[i->second]), S(20)); if (g_s.big) getIcon(iconPath(g_cat->apps[i->second]), S(28)); } } // ikony gotowe przed pierwszym otwarciem
        radialHide(); if (g_s.radial) for (auto& x : radialItems()) getIcon(x.icon, S(32));
        for (auto& q : PLACES) getIcon(q.icon ? q.icon : q.cmd, S(20));
        getIcon(known(FOLDERID_Windows), S(20)); if (g_quiet) SetTimer(h, 2, 30000, 0); else for (auto& a : g_cat->apps) getIcon(iconPath(a), S(20));
        if (IsWindowVisible(g_menu)) rebuild(true); return 0; }
    case WM_TIMER: if (w == 3) { winPrune(); return 0; } if (w == 2) { KillTimer(h, 2); g_quiet = false; if (g_cat) for (auto& a : g_cat->apps) getIcon(iconPath(a), S(20)); return 0; } if (w >= 10) { KillTimer(h, w); PostMessageW(h, WM_REMOTE, w - 10, 0); return 0; } if (!g_classic && !g_popup) { KillTimer(h, 1); auto* s = (std::shared_ptr<Catalog>*)GetPropW(h, L"cat"); if (s && *s) { auto* p = new std::shared_ptr<Catalog>(*s); s->reset(); SendMessageW(h, WM_CATALOG, 0, (LPARAM)p); } } return 0;
    case WM_ICON: { auto* r = (IconRes*)l; g_icons[r->key] = r->bmp; delete r; if (IsWindowVisible(g_menu)) InvalidateRect(g_menu, 0, 0); if (IsWindowVisible(g_rad)) radialDraw(); return 0; }
    case WM_RECENT: { auto* p = (std::vector<Rec>*)l; g_rec = *p; delete p; for (size_t i = 0; i < g_rec.size() && i < 15; i++) getIcon(fileIcon(g_rec[i].path), S(20)); if (IsWindowVisible(g_menu) && !g_popup && !g_q.empty()) rebuild(true); return 0; }
    case WM_AD: { auto* a = (AdRes*)l; g_adBusy = false; if (!a->ad.id.empty()) { delete g_ad.pic; g_ad = *a; } else delete a->pic; delete a; if (g_set) InvalidateRect(g_set, 0, 0); return 0; }
    case WM_INITMENUPOPUP: { auto i = g_nodeMenu.find((HMENU)w); if (i != g_nodeMenu.end() && !GetMenuItemCount((HMENU)w)) fillNode((HMENU)w, *i->second); return 0; }
    case WM_MENURBUTTONUP: { UINT z = GetMenuItemID((HMENU)l, (int)w); if (g_classic && z >= 100 && z < 100 + (UINT)NPLACES) { POINT p; GetCursorPos(&p); if (placeMenu(PLACES[z - 100].cmd, p, TPM_RECURSE)) EndMenu(); return 0; } auto i = g_cmdApp.find(GetMenuItemID((HMENU)l, (int)w)); if (i != g_cmdApp.end()) { POINT p; GetCursorPos(&p); if (appMenu(g_cat->apps[i->second], p, false, TPM_RECURSE)) EndMenu(); } return 0; }
    case WM_TRAY: if (w >= 100) { if (LOWORD(l) == WM_LBUTTONUP || LOWORD(l) == WM_RBUTTONUP) { for (auto& x : g_wins) if (x.id == w) { winShow(x.h); break; } winPrune(); winSave(); } return 0; } if (LOWORD(l) == WM_LBUTTONUP) openSettings(); else if (LOWORD(l) == WM_RBUTTONUP) { setTheme(); HMENU k = CreatePopupMenu(); AppendMenuW(k, 0, 1, T(L"Ustawienia", L"Settings")); AppendMenuW(k, g_paused ? MF_CHECKED : 0, 2, T(L"Wstrzymaj (menu systemowe)", L"Pause (system menu)")); AppendMenuW(k, 0, 4, T(L"Prześlij uwagi", L"Send feedback")); AppendMenuW(k, MF_SEPARATOR, 0, 0); AppendMenuW(k, 0, 3, T(L"Zakończ", L"Exit")); POINT p; GetCursorPos(&p); SetForegroundWindow(h); int c = TrackPopupMenu(k, TPM_RETURNCMD | TPM_BOTTOMALIGN, p.x, p.y, 0, h, 0); DestroyMenu(k); if (c == 1) openSettings(); if (c == 2) g_paused = !g_paused; if (c == 4) feedback(); if (c == 3) DestroyWindow(h); } return 0;
    case WM_DISPLAYCHANGE: case WM_SETTINGCHANGE: SetEvent(g_bev); if (g_s.capsule) { setTheme(); capDraw(true); } return 0;
    case WM_DESTROY: winRestoreAll(); tray(NIM_DELETE); PostQuitMessage(0); return 0;
    } return DefWindowProcW(h, m, w, l);
}
// ---------- testy (MenuStart.exe /selftest plik) ----------
static int selftest(const ws& out) {
    std::string o; int bad = 0; auto t = [&](const char* n, bool ok) { o += ok ? "OK   " : "BLAD "; o += n; o += "\r\n"; bad += !ok; };
    t("fold: polskie znaki", fold(L"Zażółć Gęślą JAŹŃ") == L"zazolc gesla jazn"); t("score: calosc > poczatek", score(L"paint", L"paint") > score(L"paint 3d", L"paint"));
    t("score: poczatek > srodek", score(L"word", L"wo") > score(L"microsoft word", L"wo")); t("score: slowo > fragment", score(L"microsoft word", L"wo") > score(L"clockwork", L"wo")); t("score: inicjaly", score(L"visual studio code", L"vsc") > 0);
    t("score: kilka slow", score(L"microsoft visual studio", L"studio micro") > 0); t("score: brak", score(L"paint", L"xyz") == 0); t("score: puste", score(L"paint", L"") == 0); t("rot13", rot13(L"Abgrcnq.yax") == L"Notepad.lnk"); t("urlEnc", urlEnc(L"a b&ł") == L"a%20b%26%C5%82"); t("uprawnienie do zamykania systemu", shutPriv()); { ws m = powerFail(powerName(P_SLEEP), ERROR_NOT_SUPPORTED); t("komunikat o bledzie zasilania", m.find(T(L"Uśpij", L"Sleep")) != ws::npos && m.find(L"(50)") != ws::npos && m.find(L"\n\n(") == ws::npos && powerFail(L"x", 0) == L"x"); } t("utf8", u16(u8(L"Książka")) == L"Książka");
    CoInitializeEx(0, COINIT_APARTMENTTHREADED); wchar_t me[MAX_PATH]; GetModuleFileNameW(0, me, MAX_PATH); for (int z : { 20, 32 }) { HBITMAP b = loadIcon(me, z); t("ikona programu", b && bmpKind(b) == 2); }
    { HBITMAP e = 0, d = 0; void* p = 0; BITMAPINFO bi = {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), 28, -28, 1, 32, BI_RGB }; e = CreateDIBSection(0, &bi, DIB_RGB_COLORS, &p, 0, 0); ((DWORD*)p)[5] = 0x10000000; ((DWORD*)p)[40] = 0xFF112233; ws x = known(FOLDERID_Windows) + L"\\explorer.exe"; d = goodIcon(x, 0, 28); BITMAP m = {}; GetObjectW(d, sizeof m, &m); t("ikona: prawie pusta odrzucona", !iconOk(e) && iconOk(d) && m.bmWidth == 28); DeleteObject(e); DeleteObject(d); }
    for (auto& q : PLACES) { HBITMAP b = loadIcon(q.icon ? q.icon : q.cmd, 20); t(("ikona: " + u8(q.en)).c_str(), b && bmpKind(b) == 2); }
    { auto c = scan(); int bad2 = 0, n = 0; for (auto& a : c->apps) { HBITMAP b = loadIcon(iconPath(a), 28); n++; if (!iconOk(b)) { bad2++; o += "bez ikony: " + u8(a.name) + "\r\n"; } if (b) DeleteObject(b); } t(("ikony programow: " + std::to_string(n) + ", bez ikony: " + std::to_string(bad2)).c_str(), bad2 == 0); }
    { wchar_t td[MAX_PATH]; GetTempPathW(MAX_PATH, td); ws f = ws(td) + L"paker test ostatnich.txt"; HANDLE q = CreateFileW(f.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); CloseHandle(q); SHAddToRecentDocs(SHARD_PATHW, f.c_str()); bool ok = false; for (int i = 0; i < 40 && !ok; i++) { Sleep(250); for (auto& x : readRecent(40)) if (x.name == L"paker test ostatnich.txt") ok = true; } t("ostatnie pliki", ok);
        auto c = scan(); int n = 0; for (auto& a : c->apps) { std::vector<Rec> r; jumpList(a.aid, r); n += !r.empty(); } t(("programy z lista plikow: " + std::to_string(n)).c_str(), n > 0); }
    { auto c = scan(); int n = 0; for (auto& a : c->apps) n += !a.store && !a.aid.empty(); t(("identyfikatory programow: " + std::to_string(n)).c_str(), n > 5); g_cat = c; g_s.since = 1; App a; a.key = L"x"; a.born = nowFt() - 1000; bool q = fresh(a); a.use = 1; t("nowy program", q && !fresh(a)); g_s.since = 0; bool ok = true; for (auto& d : c->root.sub) ok = ok && findNode(c->root, d->key) == d.get(); t("folder po kluczu", ok && !c->root.sub.empty() && !findNode(c->root, L"brak")); }
    { // okno ustawien: nic na siebie nie nachodzi i wszystkie napisy mieszcza sie w 14 jezykach
        bool apart = true, inside = true, fits = true; std::string wide; int old = g_lang; double k = g_k; g_sk = g_k = 1; HDC dc = GetDC(0); HFONT f = mkFont(14, 400), sb = mkFont(14, 600), sm = mkFont(12, 400);
        int os = g_s.skin; g_s.skin = 1; for (g_tab = 0; g_tab < 3; g_tab++) { setLayout(); for (size_t i = 0; i < g_ctl.size(); i++) { RECT r = g_ctl[i].r, x; if (r.left < 0 || r.top < 0 || r.right > SW_ || r.bottom > SH_ || r.right <= r.left) inside = false; for (size_t j = i + 1; j < g_ctl.size(); j++) if (IntersectRect(&x, &r, &g_ctl[j].r)) apart = false; } } g_s.skin = os;
        auto w = [&](const ws& q, HFONT h, int m) { if (textW(dc, q, h) > m) { fits = false; wide += " [" + std::string(LCODE[g_lang]) + "] " + u8(q); } };
        for (g_lang = 0; g_lang < NLANG; g_lang++) { w(T(L"Ustawienia programu", L"Program settings"), sm, 171); w(T(L"Ustawienia", L"Settings"), sm, 171); w(T(L"Wygląd", L"Appearance"), sm, 171); for (int i = 0; i < NSKIN; i++) w(skinName(i), sm, 150); w(T(L"Język systemu", L"System language"), sb, 198); for (auto& c : opts()[O_THEMEROW].ch) w(T(c.first, c.second), sb, 162 - 30); for (int i = 0; i < (int)opts().size(); i++) if (i != O_THEMEROW) { auto& o = opts()[i]; w(T(o.pl, o.en), i < NCH ? f : sm, i < NCH ? 502 - (int)o.ch.size() * 112 - 6 : 186); } }
        g_lang = old; for (HFONT h : { f, sb, sm }) DeleteObject(h); ReleaseDC(0, dc); g_k = k; g_tab = 0; t("ustawienia: przyciski osobno", apart); t("ustawienia: wszystko w oknie", inside); t(("ustawienia: napisy sie mieszcza" + wide).c_str(), fits); t("ustawienia: flagi", FindResourceW(g_inst, MAKEINTRESOURCEW(2), RT_RCDATA) != 0); }
    { // motywy: napisy czytelne w kazdym motywie, trybie i kolorze
        auto lum = [](COLORREF c) { auto f = [](double v) { v /= 255; return v <= .04045 ? v / 12.92 : pow((v + .055) / 1.055, 2.4); }; return .2126 * f(GetRValue(c)) + .7152 * f(GetGValue(c)) + .0722 * f(GetBValue(c)); }; auto con = [&](COLORREF a, COLORREF b) { double x = lum(a), y = lum(b); return (max(x, y) + .05) / (min(x, y) + .05); };
        int a = g_s.skin, b = g_s.color, c = g_s.own, d = g_s.theme; std::string w; for (int s = 1; s < NSKIN; s++) for (int m = 1; m < 3; m++) for (int k = 0; k < 6; k++) { g_s.skin = s; g_s.theme = m; g_s.own = k == 5; g_s.color = k % 5; setTheme(); if (con(g_t.text, g_t.hover) < 7 || con(g_t.dim, g_t.hover) < 4.5 || con(newText(), g_t.hover) < 4.5 || con(accText(), mix(g_t.bg, g_t.accent, m == 2 ? .28 : .12)) < 4.5 || con(onAccent(g_t.accent), g_t.accent) < 4.4) w += " " + std::to_string(s) + "/" + std::to_string(m) + "/" + std::to_string(k); }
        g_s.skin = a; g_s.color = b; g_s.own = c; g_s.theme = d; setTheme(); t(("motywy: czytelne napisy" + w).c_str(), w.empty()); }
    { // menu kolowe: kierunek myszy wybiera pozycje, a lista nie ma powtorek
        double c = RAD_SIZE / 2.0; bool ok = radialAt((int)c, (int)c, 8, 1) == -1; for (int n : { 3, 8 }) for (int i = 0; i < n; i++) { double a = 6.283185307179586 * i / n; if (radialAt((int)(c + sin(a) * 150 + .5), (int)(c - cos(a) * 150 + .5), n, 1) != i) ok = false; } t("menu kolowe: kierunki", ok && radialAt(1, 1, 0, 1) == -1);
        auto keep = g_s.pins; g_s.pins = { L"file:C:\\Windows\\win.ini", L"dir:\\brak", L"file:C:\\Windows\\win.ini" }; auto v = radialItems(); std::set<ws> u; for (auto& x : v) u.insert(x.text); g_s.pins = keep; t(("menu kolowe: pozycje " + std::to_string(v.size())).c_str(), v.size() == RAD_N && u.size() == v.size() && v[0].text == L"win.ini"); }
    { // prawy przycisk: programy, narzedzia Windows i miejsca
        ws c = programPath(L"cmd"), d = programPath(L"devmgmt.msc"); t("prawy przycisk: cmd", lower(c).find(L"\\cmd.exe") != ws::npos && canAdmin(c)); t("prawy przycisk: devmgmt.msc", lower(d).find(L"\\devmgmt.msc") != ws::npos && canAdmin(d));
        t("prawy przycisk: strony i pliki bez administratora", programPath(L"ms-settings:display").empty() && programPath(L"https://pakersoft.com").empty() && programPath(L"recent:").empty() && !canAdmin(L"C:\\Windows\\win.ini"));
        for (auto& q : PLACES) { ws n = q.cmd; if (n.compare(0, 6, L"shell:") || !n.compare(0, 8, L"shell:::")) continue; HMENU m = CreatePopupMenu(); IContextMenu* x = shellItems(n, m, 1, 0x6fff); std::set<ws> v; int k = x ? GetMenuItemCount(m) : 0; for (int i = 0; i < k; i++) { UINT id = GetMenuItemID(m, i); if (id != (UINT)-1 && id > 0 && id <= 0x6fff) v.insert(menuVerb(x, id - 1)); }
            bool ok = k > 0 && !v.count(L"delete") && (n != L"shell:MyComputerFolder" || v.count(L"properties")); std::string l; for (auto& y : v) l += " " + u8(y); t(("menu miejsca: " + u8(q.en) + " (" + std::to_string(k) + "):" + l).c_str(), ok); if (x) x->Release(); DestroyMenu(m); } }
    { bool all = true; for (g_lang = 2; g_lang < NLANG; g_lang++) for (auto& x : TR) if (!*T(L"", x.en)) all = false; t("tlumaczenia", all); g_lang = 2; t("niemiecki", ws(T(L"Wstecz", L"Back")) == L"Zurück"); g_lang = L_EN; }
    { auto v = parseAds("{\"n\":1,\"banners\":[{\"id\":\"start-menu\",\"titles\":{\"en\":\"x\"},\"text\":{\"en\":\"y\"}},{\"id\":\"qr\",\"platforms\":[\"windows\"],\"titles\":{\"en\":\"Q\",\"pl\":\"\\u0141\"},\"text\":{\"en\":\"t\"},\"icon\":\"https://pakersoft.com/img/a.png\"},{\"id\":\"a/../b\",\"titles\":{\"en\":\"z\"},\"text\":{}},{\"id\":\"ios\",\"platforms\":[\"linux\"],\"titles\":{\"en\":\"z\"},\"text\":{\"en\":\"z\"},\"icon\":\"http://zly.pl/a.png\"}]}"); t("pasek: filtr i jezyki", v.size() == 1 && v[0].id == "qr" && v[0].title[0] == L"Ł" && v[0].title[2] == L"Q" && v[0].icon == "img/a.png"); t("pasek: uszkodzone dane", parseAds("{\"banners\":[{\"id\":\"q").empty() && parseAds("").empty() && parseAds("[[[[[[[[[[[[[[[[[[").empty()); }
    { // menu okna na wlasnym oknie probnym
        HWND q = CreateWindowExW(0, L"STATIC", L"proba", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 60, 60, 500, 300, 0, 0, g_inst, 0); RECT a, b; GetWindowRect(q, &a); t("okno: na wierzchu", winTop(q, true) && isTop(q) && winTop(q, false) && !isTop(q));
        BYTE al = 0; t("okno: przezroczystosc", winAlpha(q, 30) && GetLayeredWindowAttributes(q, 0, &al, 0) && al == 178 && winAlpha(q, 0) && !(GetWindowLongPtrW(q, GWL_EXSTYLE) & WS_EX_LAYERED));
        bool ro = winRoll(q, true); GetWindowRect(q, &b); int lo = b.bottom - b.top; winRoll(q, false); GetWindowRect(q, &b); t(("okno: zwijanie do " + std::to_string(lo)).c_str(), ro && lo < 90 && EqualRect(&a, &b)); ShowWindow(q, SW_MAXIMIZE); ro = winRoll(q, true) && !IsZoomed(q); winRoll(q, false); t("okno: zwijanie zmaksymalizowanego", ro && IsZoomed(q)); ShowWindow(q, SW_RESTORE);
        t("okno: blokada krzyzyka", winLock(q, true) && (GetMenuState(GetSystemMenu(q, FALSE), SC_CLOSE, MF_BYCOMMAND) & MF_GRAYED) && winLock(q, false) && !(GetMenuState(GetSystemMenu(q, FALSE), SC_CLOSE, MF_BYCOMMAND) & MF_GRAYED));
        bool hi = winHide(q) && !IsWindowVisible(q); winSave(); g_wins.clear(); winRecover(); t("okno: schowane wraca po awarii", hi && IsWindowVisible(q) && !PathFileExistsW(winFile().c_str())); DestroyWindow(q);
        RECT m = mapRect({ 100, 100, 900, 700 }, { 0, 0, 1920, 1040 }, { 1920, 0, 3200, 680 }), z = mapRect({ 1800, 900, 2100, 1200 }, { 0, 0, 1920, 1040 }, { -1280, 0, 0, 1000 }); t("okno: drugi monitor", m.left >= 1920 && m.right <= 3200 && m.top >= 0 && m.bottom <= 680 && m.right - m.left == 800 && z.left >= -1280 && z.right <= 0 && z.bottom <= 1000); }
    { // kapsula: czas, uklad i miejsce na ekranie
        t("kapsula: zapis czasu", tmText(60000) == L"1:00" && tmText(59001) == L"1:00" && tmText(500) == L"0:01" && tmText(0) == L"0:00" && tmText(5400000) == L"1:30:00"); tmSet(120000); ULONGLONG a = tmLeft(); tmSet(0); t("kapsula: minutnik", a > 119000 && a <= 120000 && !tmLeft());
        auto v = capSegs(); double tot = capLay(v, [](const ws& s) { return s.size() * 7.0; }); bool ok = v.size() >= 2 && v[0].kind == C_CLOCK && v[0].text.size() > 6; for (size_t i = 0; i < v.size(); i++) ok = ok && v[i].w > 20 && v[i].x + v[i].w <= tot && (!i || v[i].x >= v[i - 1].x + v[i - 1].w); g_cs = v; ok = ok && capAt(v[1].x + 3) == 1 && capAt(0) == -1; g_cs.clear(); t("kapsula: uklad", ok);
        POINT q = capPos({ 0, 0, 1920, 1040 }, 1900, 2000, 300, 36), z = capPos({ -1280, 0, 0, 1000 }, -5000, -9, 300, 36); t("kapsula: zawsze na ekranie", q.x == 1620 && q.y == 1004 && z.x == -1280 && z.y == 0); }
    HANDLE h = CreateFileW(out.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); DWORD w; WriteFile(h, o.data(), (DWORD)o.size(), &w, 0); CloseHandle(h); return bad;
}
int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, LPWSTR, int) {
    g_inst = hi; int ac; LPWSTR* av = CommandLineToArgvW(GetCommandLineW(), &ac); bool bg = false, set = false, ex = false, box = false, rad = false; int force = 0;
    for (int i = 1; i < ac; i++) { ws a = lower(av[i]); if (a == L"/powertest") box = true; if (a == L"/background") bg = true; if (a == L"/radial") rad = true; if (a == L"/settings") set = true; if (a == L"/exit") ex = true; if (a.compare(0, 6, L"/lang=") == 0) for (int j = 0; j < NLANG; j++) if (u8(a.substr(6)) == LCODE[j]) force = j + 1; if (a == L"/selftest" && i + 1 < ac) return selftest(av[i + 1]); }
    if (box) { loadCfg(); if (force) g_s.lang = force; setLang(); powerBox(powerFail(powerName(P_SLEEP), ERROR_NOT_SUPPORTED), APPNAME); return 0; } // sam komunikat, bez usypiania
    if (!ex && !moduly::start(moduly::MENU, bg, set || rad)) return 0;
    HANDLE mx = CreateMutexW(0, TRUE, L"Local\\PakerMenuStart"); if (GetLastError() == ERROR_ALREADY_EXISTS) { HWND o = FindWindowW(L"PakerMenuMain", 0); if (o) { AllowSetForegroundWindow(ASFW_ANY); PostMessageW(o, WM_REMOTE, set ? 1 : ex ? 2 : rad ? 3 : 0, 0); return 0; }
        if (ex) return 0;
        DWORD wr = WaitForSingleObject(mx, 8000); if (wr != WAIT_OBJECT_0 && wr != WAIT_ABANDONED) return 0; } // poprzednia kopia wlasnie sie zamyka
    if (ex) return 0;
    CoInitializeEx(0, COINIT_APARTMENTTHREADED); Gdiplus::GdiplusStartupInput gi; ULONG_PTR gt; Gdiplus::GdiplusStartup(&gt, &gi, 0); INITCOMMONCONTROLSEX ic = { sizeof ic, ICC_STANDARD_CLASSES }; InitCommonControlsEx(&ic); loadCfg(); wspolneWez(); if (force) { g_s.lang = force; wspolneDaj(); } setLang(); bool first = g_s.first; if (!g_s.autoSet) { setAutostart(true); g_s.autoSet = 1; if (!first) saveCfg(); } else if (autostart()) setAutostart(true); /* domyślnie razem z Windows; później decyduje użytkownik, a ścieżka jest odświeżana */ setScale(GetDpiForSystem()); setTheme();
    WNDCLASSEXW c = { sizeof c }; c.hInstance = hi; c.hCursor = LoadCursor(0, IDC_ARROW); c.hIcon = LoadIconW(hi, MAKEINTRESOURCEW(1)); c.lpfnWndProc = mainProc; c.lpszClassName = L"PakerMenuMain"; RegisterClassExW(&c); c.lpfnWndProc = setProc; c.lpszClassName = L"PakerMenuSet"; RegisterClassExW(&c); c.lpfnWndProc = menuProc; c.lpszClassName = L"PakerMenuWnd"; c.style = CS_DROPSHADOW; RegisterClassExW(&c); c.lpfnWndProc = radProc; c.lpszClassName = L"PakerMenuRad"; c.style = 0; RegisterClassExW(&c); c.lpfnWndProc = capProc; c.lpszClassName = L"PakerMenuCap"; RegisterClassExW(&c);
    g_tbCreated = RegisterWindowMessageW(L"TaskbarCreated"); g_bev = CreateEventW(0, 0, 0, 0);
    g_main = CreateWindowExW(WS_EX_TOOLWINDOW, L"PakerMenuMain", APPNAME, WS_POPUP, 0, 0, 0, 0, 0, 0, hi, 0); g_menu = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_LAYERED, L"PakerMenuWnd", APPNAME, WS_POPUP | WS_CLIPCHILDREN, 0, 0, 10, 10, 0, 0, hi, 0);
    g_edit = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 0, 0, 10, 10, g_menu, (HMENU)1, hi, 0); SendMessageW(g_edit, EM_SETLIMITTEXT, 200, 0); SetWindowSubclass(g_edit, editProc, 1, 0);
    g_rad = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_LAYERED, L"PakerMenuRad", APPNAME, WS_POPUP, 0, 0, 10, 10, 0, 0, hi, 0); radialKey();
    g_vev = CreateEventW(0, 0, 0, 0); g_cap = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_NOACTIVATE, L"PakerMenuCap", APPNAME, WS_POPUP, 0, 0, 10, 10, 0, 0, hi, 0); std::thread(volWorker).detach(); capApply();
    g_quiet = bg; winRecover(); if (g_s.icon) tray(NIM_ADD); std::thread(iconWorker).detach(); std::thread(barWorker).detach(); std::thread(hookThread).detach(); if (!g_s.since) { g_s.since = nowFt(); if (!g_s.first) saveCfg(); } startScan(); startRecent(); if (set || (first && !bg)) openSettings();
    { ws v = VER; paker_wersja::check(APPNAME, "start-menu", u8(v).c_str(), [] { return LCODE[g_lang]; }, true); } // „Aktualizuj / Pomiń”
    MSG m; while (GetMessageW(&m, 0, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); } saveCfg(); if (g_hk) UnhookWindowsHookEx(g_hk); if (g_hm) UnhookWindowsHookEx(g_hm);
    TerminateProcess(GetCurrentProcess(), 0); return 0; // watki pomocnicze nie maja nic do zapisania; bez czekania na biblioteki COM
}
