// Menu Start i Pasek Zadan: wybor, ktore z trzech programow dzialaja: menu, pasek, narzedzia. Wszystkie pliki sa zawsze w folderze programu,
// kazdy pracuje jako osobny proces, wiec awaria jednego nie zatrzymuje drugiego.
// HKLM\Software\Paker\MenuPasek zapisuje instalator (Wybor + Znacznik), HKCU - ustawienia uzytkownika.
// Nowy Znacznik oznacza, ze ktos wybral cos w instalatorze pozniej niz w ustawieniach.
#pragma once
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <cstdlib>
#include <string>
namespace moduly {
enum { MENU = 1, PASEK = 2, NARZ = 4, WSZYSTKIE = 7 };
static const wchar_t *const KLUCZ = L"Software\\Paker\\MenuPasek", *const START = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
inline const wchar_t* plik(int m) { return m == MENU ? L"MenuStart.exe" : m == PASEK ? L"PasekZadan.exe" : L"Narzedzia.exe"; }
inline const wchar_t* wpis(int m) { return m == MENU ? L"PakerMenuStart" : m == PASEK ? L"PakerTaskbar" : L"PakerTools"; }
inline HWND okno(int m) { return FindWindowW(m == MENU ? L"PakerMenuMain" : m == PASEK ? L"PakerTaskbarMain" : L"PakerToolsMain", 0); }
inline std::wstring sciezka(int m) { wchar_t e[MAX_PATH] = L""; GetModuleFileNameW(0, e, MAX_PATH); std::wstring s = e; size_t p = s.rfind(L'\\'); return (p == std::wstring::npos ? L"" : s.substr(0, p + 1)) + plik(m); }
inline bool jest(const std::wstring& p) { DWORD a = GetFileAttributesW(p.c_str()); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }
inline DWORD liczba(HKEY r, const wchar_t* n) { DWORD v = 0, z = sizeof v; return RegGetValueW(r, KLUCZ, n, RRF_RT_REG_DWORD, 0, &v, &z) ? 0 : v; }
inline std::wstring tekst(HKEY r, const wchar_t* k, const wchar_t* n) { wchar_t b[600] = L""; DWORD z = sizeof b; return RegGetValueW(r, k, n, RRF_RT_REG_SZ, 0, b, &z) ? L"" : b; }
inline void zapisz(int w) { DWORD v = (DWORD)w; RegSetKeyValueW(HKEY_CURRENT_USER, KLUCZ, L"Wybor", REG_DWORD, &v, sizeof v); }
inline int wybor() {
    std::wstring z = tekst(HKEY_LOCAL_MACHINE, KLUCZ, L"Znacznik"); int w = (int)liczba(HKEY_CURRENT_USER, L"Wybor") & WSZYSTKIE, i = (int)liczba(HKEY_LOCAL_MACHINE, L"Wybor") & WSZYSTKIE;
    if (i && z != tekst(HKEY_CURRENT_USER, KLUCZ, L"Znacznik")) { zapisz(w = i); RegSetKeyValueW(HKEY_CURRENT_USER, KLUCZ, L"Znacznik", REG_SZ, z.c_str(), (DWORD)(z.size() + 1) * 2); }
    return w ? w : i ? i : 3;
}
inline bool wlaczony(int m) { return (wybor() & m) != 0; }
inline void uruchom(int m, const wchar_t* arg) { std::wstring p = sciezka(m); if (jest(p)) { AllowSetForegroundWindow(ASFW_ANY); ShellExecuteW(0, L"open", p.c_str(), *arg ? arg : 0, 0, SW_SHOWNORMAL); } }
inline void autostart(int m, bool on) {
    if (on) { std::wstring v = L"\"" + sciezka(m) + L"\" /background"; RegSetKeyValueW(HKEY_CURRENT_USER, START, wpis(m), REG_SZ, v.c_str(), (DWORD)(v.size() + 1) * 2); }
    else RegDeleteKeyValueW(HKEY_CURRENT_USER, START, wpis(m));
}
// Na poczatku programu; false = ten program jest wylaczony i ma sie zakonczyc. tlo: start z Windows, polecenie: np. /settings
inline bool start(int ja, bool tlo, bool polecenie) {
    int w = wybor(), pierwszy = 0; for (int m : { MENU, PASEK, NARZ }) if (!pierwszy && m != ja && (w & m) && jest(sciezka(m))) pierwszy = m;
    if (!(w & ja) && pierwszy) { autostart(ja, false); if (!tlo) uruchom(pierwszy, polecenie ? L"/settings" : L""); return false; } // pierwszy uruchomi pozostale
    for (int m : { MENU, PASEK, NARZ }) {
        if (m == ja || !jest(sciezka(m))) continue;
        if (!(w & m)) { autostart(m, false); continue; }
        std::wstring v = tekst(HKEY_CURRENT_USER, START, wpis(m)); // po polaczeniu programow dawny wpis wskazuje stary folder
        if (!v.empty() && v.find(sciezka(m)) == std::wstring::npos) autostart(m, true);
        if (!tlo && !polecenie && !okno(m)) uruchom(m, L"/background");
    }
    return true;
}
inline void narzedzia() { if (!wlaczony(NARZ)) { zapisz(wybor() | NARZ); autostart(NARZ, true); } uruchom(NARZ, L"/settings"); } // przycisk w ustawieniach: wlacza, jesli trzeba, i otwiera okno narzedzi
inline void przelacz(int inny) { // przycisk w ustawieniach drugiego programu
    int w = wybor() ^ inny; if (!w) return;
    zapisz(w); autostart(inny, (w & inny) != 0); uruchom(inny, w & inny ? L"/background" : L"/exit");
}

// ---------- wspolne ustawienia obu programow: tryb, jezyk, motyw, kolor ----------
struct Wspolne { int tryb = 0, jezyk = 0, motyw = 0, kolor = 0, wlasny = 1; // wlasny: kolor z motywu zamiast wybranego
    bool operator!=(const Wspolne& o) const { return tryb != o.tryb || jezyk != o.jezyk || motyw != o.motyw || kolor != o.kolor || wlasny != o.wlasny; } };
inline UINT komunikat() { static UINT m = RegisterWindowMessageW(L"PakerWspolneUstawienia"); return m; }
inline int zakres(int v, int hi) { return v < 0 ? 0 : v > hi ? hi : v; }
inline Wspolne popraw(Wspolne w) { w.tryb = zakres(w.tryb, 2); w.jezyk = zakres(w.jezyk, 14); w.motyw = zakres(w.motyw, 5); w.kolor = zakres(w.kolor, 4); w.wlasny = w.wlasny != 0; return w; }
inline void zapiszWspolne(const Wspolne& w) {
    auto z = [](const wchar_t* n, int v) { DWORD d = (DWORD)v; RegSetKeyValueW(HKEY_CURRENT_USER, KLUCZ, n, REG_DWORD, &d, sizeof d); };
    z(L"Tryb", w.tryb); z(L"Jezyk", w.jezyk); z(L"Motyw", w.motyw); z(L"Kolor", w.kolor); z(L"Wlasny", w.wlasny); z(L"Wspolne", 1);
}
inline bool zPliku(const wchar_t* folder, Wspolne& w) { // dotychczasowe ustawienia jednego z programow
    wchar_t p[MAX_PATH] = L""; if (FAILED(SHGetFolderPathW(0, CSIDL_APPDATA, 0, 0, p))) return false;
    HANDLE h = CreateFileW((std::wstring(p) + L"\\Paker\\" + folder + L"\\settings.txt").c_str(), GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0); if (h == INVALID_HANDLE_VALUE) return false;
    DWORD n = GetFileSize(h, 0), g = 0; std::string d; if (n && n < 4000000) { d.resize(n); if (!ReadFile(h, &d[0], n, &g, 0)) g = 0; d.resize(g); } CloseHandle(h); if (d.empty()) return false; d = "\n" + d;
    auto f = [&](const char* k, int& v) { size_t i = d.find("\n" + std::string(k) + "="); if (i != std::string::npos) v = atoi(d.c_str() + i + strlen(k) + 2); };
    f("theme", w.tryb); f("lang", w.jezyk); f("skin", w.motyw); f("color", w.kolor); f("own", w.wlasny); return true;
}
inline Wspolne wspolne() {
    Wspolne w; if (liczba(HKEY_CURRENT_USER, L"Wspolne")) { w.tryb = (int)liczba(HKEY_CURRENT_USER, L"Tryb"); w.jezyk = (int)liczba(HKEY_CURRENT_USER, L"Jezyk"); w.motyw = (int)liczba(HKEY_CURRENT_USER, L"Motyw"); w.kolor = (int)liczba(HKEY_CURRENT_USER, L"Kolor"); w.wlasny = (int)liczba(HKEY_CURRENT_USER, L"Wlasny"); return popraw(w); }
    // pierwszy raz: laczymy ustawienia obu programow; samo menu bylo niebieskie i takie zostaje
    Wspolne m; bool jm = zPliku(L"MenuStart", m), jp = zPliku(L"Taskbar", w); if (!w.tryb) w.tryb = m.tryb; if (!w.jezyk) w.jezyk = m.jezyk; if (!jp && jm) w.kolor = 1;
    w = popraw(w); zapiszWspolne(w); return w;
}
inline void oglos(int ja, const Wspolne& w) { if (w != wspolne()) { zapiszWspolne(w); for (int m : { MENU, PASEK, NARZ }) if (m != ja) if (HWND o = okno(m)) PostMessageW(o, komunikat(), 0, 0); } }
}
