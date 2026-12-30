// Menu Start i Pasek Zadan: wybor, ktory z dwoch programow dziala. Oba pliki sa zawsze w folderze programu,
// kazdy pracuje jako osobny proces, wiec awaria jednego nie zatrzymuje drugiego.
// HKLM\Software\Paker\MenuPasek zapisuje instalator (Wybor + Znacznik), HKCU - ustawienia uzytkownika.
// Nowy Znacznik oznacza, ze ktos wybral cos w instalatorze pozniej niz w ustawieniach.
#pragma once
#include <windows.h>
#include <shellapi.h>
#include <string>
namespace moduly {
enum { MENU = 1, PASEK = 2 };
static const wchar_t *const KLUCZ = L"Software\\Paker\\MenuPasek", *const START = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
inline const wchar_t* plik(int m) { return m == MENU ? L"MenuStart.exe" : L"PasekZadan.exe"; }
inline const wchar_t* wpis(int m) { return m == MENU ? L"PakerMenuStart" : L"PakerTaskbar"; }
inline HWND okno(int m) { return FindWindowW(m == MENU ? L"PakerMenuMain" : L"PakerTaskbarMain", 0); }
inline std::wstring sciezka(int m) { wchar_t e[MAX_PATH] = L""; GetModuleFileNameW(0, e, MAX_PATH); std::wstring s = e; size_t p = s.rfind(L'\\'); return (p == std::wstring::npos ? L"" : s.substr(0, p + 1)) + plik(m); }
inline bool jest(const std::wstring& p) { DWORD a = GetFileAttributesW(p.c_str()); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }
inline DWORD liczba(HKEY r, const wchar_t* n) { DWORD v = 0, z = sizeof v; return RegGetValueW(r, KLUCZ, n, RRF_RT_REG_DWORD, 0, &v, &z) ? 0 : v; }
inline std::wstring tekst(HKEY r, const wchar_t* k, const wchar_t* n) { wchar_t b[600] = L""; DWORD z = sizeof b; return RegGetValueW(r, k, n, RRF_RT_REG_SZ, 0, b, &z) ? L"" : b; }
inline void zapisz(int w) { DWORD v = (DWORD)w; RegSetKeyValueW(HKEY_CURRENT_USER, KLUCZ, L"Wybor", REG_DWORD, &v, sizeof v); }
inline int wybor() {
    std::wstring z = tekst(HKEY_LOCAL_MACHINE, KLUCZ, L"Znacznik"); int w = (int)liczba(HKEY_CURRENT_USER, L"Wybor") & 3, i = (int)liczba(HKEY_LOCAL_MACHINE, L"Wybor") & 3;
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
    int inny = ja ^ 3, w = wybor(); bool para = jest(sciezka(inny));
    if (!(w & ja) && para) { autostart(ja, false); if (!tlo) uruchom(inny, polecenie ? L"/settings" : L""); return false; }
    if (!para) return true;
    if (!(w & inny)) { autostart(inny, false); return true; }
    std::wstring v = tekst(HKEY_CURRENT_USER, START, wpis(inny)); // po polaczeniu programow dawny wpis wskazuje stary folder
    if (!v.empty() && v.find(sciezka(inny)) == std::wstring::npos) autostart(inny, true);
    if (!tlo && !polecenie && !okno(inny)) uruchom(inny, L"/background");
    return true;
}
inline void przelacz(int inny) { // przycisk w ustawieniach drugiego programu
    int w = wybor() ^ inny; if (!w) return;
    zapisz(w); autostart(inny, (w & inny) != 0); uruchom(inny, w & inny ? L"/background" : L"/exit");
}
}
