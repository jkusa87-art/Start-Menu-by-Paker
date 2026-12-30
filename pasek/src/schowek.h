// Pasek Zadan by Paker - historia schowka pod Win+V
// Domyslnie wylaczona. Historia jest tylko w pamieci i znika z programem; na dysk trafiaja wylacznie przypiete wpisy, zaszyfrowane kontem Windows (DPAPI).
// Pomijamy wszystko, co program oznaczyl jako poufne (menedzery hasel). Schowek czyta osobny watek, wiec zawieszony program nie zatrzyma paska.
#pragma once
#include <wincrypt.h>
static const UINT WM_CLIP = WM_APP + 10; // w: 0 nowy wpis (Clip*), 1 przypiete z dysku (vector<Clip>*)
struct Clip { ws text; std::string html, rtf, png; int w = 0, h = 0; bool pin = false; std::shared_ptr<Bitmap> pic; size_t bytes() const { return text.size() * 2 + html.size() + rtf.size() + png.size(); } };
static std::vector<Clip> g_cl; static bool g_clReady; static std::atomic<bool> g_clUse{ false }; static DWORD g_clTid; static int g_clTop, g_clSel; // przypiete pierwsze, dalej od najnowszego
static const size_t CLMAX = 30, CLPINS = 20, CLBYTES = 64u << 20, CLPINBYTES = 32u << 20, CLTEXT = 2u << 20, CLPNG = 24u << 20;

// ---------- lista ----------
static size_t clPins() { size_t n = 0; while (n < g_cl.size() && g_cl[n].pin) n++; return n; }
static bool clSame(const Clip& a, const Clip& b) { return a.text.empty() == b.text.empty() && (a.text.empty() ? a.png == b.png : a.text == b.text); }
static void clTrim() { size_t p = clPins(), sum = 0; for (auto& c : g_cl) sum += c.bytes(); while (g_cl.size() > p + 1 && (g_cl.size() - p > CLMAX || sum > CLBYTES)) { sum -= g_cl.back().bytes(); g_cl.pop_back(); } }
static void clAdd(const Clip& c) { // powtorzony wpis wraca na poczatek, przypiety zostaje na swoim miejscu
    for (size_t i = 0; i < g_cl.size(); i++) if (clSame(g_cl[i], c)) { if (g_cl[i].pin) return; g_cl.erase(g_cl.begin() + i); break; }
    g_cl.insert(g_cl.begin() + clPins(), c); g_cl[clPins()].pin = false; clTrim();
}
static bool clSwap(size_t i) { // przypina albo odpina; false: przypietych jest juz za duzo
    if (i >= g_cl.size()) return false;
    Clip c = g_cl[i]; size_t p = clPins(); if (!c.pin) { size_t sum = c.bytes(); for (size_t k = 0; k < p; k++) sum += g_cl[k].bytes(); if (p >= CLPINS || sum > CLPINBYTES) return false; }
    g_cl.erase(g_cl.begin() + i); c.pin = !c.pin; p = clPins(); g_cl.insert(g_cl.begin() + p, c); clTrim(); return true;
}

// ---------- obrazy ----------
static int pngClsid(CLSID& c) { UINT n = 0, z = 0; GetImageEncodersSize(&n, &z); std::vector<BYTE> b(z); auto* e = (ImageCodecInfo*)b.data(); GetImageEncoders(n, z, e); for (UINT i = 0; i < n; i++) if (!wcscmp(e[i].MimeType, L"image/png")) { c = e[i].Clsid; return 1; } return 0; }
static std::string toPng(Bitmap& b) {
    std::string r; CLSID c; IStream* s = pngClsid(c) ? SHCreateMemStream(0, 0) : 0; if (!s) return r;
    STATSTG st = {}; LARGE_INTEGER z = {}; ULONG g = 0; if (b.Save(s, &c, 0) == Ok && SUCCEEDED(s->Stat(&st, STATFLAG_NONAME)) && st.cbSize.QuadPart <= CLPNG && SUCCEEDED(s->Seek(z, STREAM_SEEK_SET, 0))) { r.resize((size_t)st.cbSize.QuadPart); if (FAILED(s->Read(&r[0], (ULONG)r.size(), &g)) || g != r.size()) r.clear(); }
    s->Release(); return r;
}
static std::shared_ptr<Bitmap> fromPng(const std::string& d) { // kopia w pamieci, niezalezna od strumienia
    std::shared_ptr<Bitmap> r; IStream* s = SHCreateMemStream((const BYTE*)d.data(), (UINT)d.size()); if (!s) return r;
    { std::unique_ptr<Bitmap> b(Bitmap::FromStream(s)); if (b && b->GetLastStatus() == Ok) { r.reset(b->Clone(0, 0, b->GetWidth(), b->GetHeight(), PixelFormat32bppRGB)); if (r && r->GetLastStatus() != Ok) r.reset(); } } s->Release(); return r;
}
static std::shared_ptr<Bitmap> clThumb(Bitmap& b) {
    double w = b.GetWidth(), h = b.GetHeight(), z = min(1., min(600 / w, 160 / h)); int W = max(1, (int)(w * z + .5)), H = max(1, (int)(h * z + .5)); auto r = std::make_shared<Bitmap>(W, H, PixelFormat32bppRGB);
    Graphics g(r.get()); g.SetInterpolationMode(InterpolationModeHighQualityBicubic); g.SetPixelOffsetMode(PixelOffsetModeHalf); ImageAttributes at; at.SetWrapMode(WrapModeTileFlipXY); g.DrawImage(&b, RectF(0, 0, (REAL)W, (REAL)H), 0, 0, (REAL)w, (REAL)h, UnitPixel, &at); return r;
}

// ---------- przypiete na dysku ----------
static ws clFile() { return dataDir() + L"\\schowek.dat"; }
static std::string clPack(const std::vector<Clip>& v) {
    std::string o = "PKS1"; auto num = [&](size_t n) { DWORD d = (DWORD)n; o.append((char*)&d, 4); }; auto put = [&](const std::string& s) { num(s.size()); o += s; };
    for (auto& c : v) if (c.pin) { num(c.w); num(c.h); put(u8(c.text)); put(c.html); put(c.rtf); put(c.png); } return o;
}
static std::vector<Clip> clUnpack(const std::string& d) { // uszkodzony plik daje tyle wpisow, ile dalo sie odczytac
    std::vector<Clip> r; size_t p = 4; if (d.compare(0, 4, "PKS1")) return r;
    auto num = [&](DWORD& n) { if (d.size() - p < 4) return false; memcpy(&n, &d[p], 4); p += 4; return true; }; auto get = [&](std::string& s) { DWORD n; if (!num(n) || n > d.size() - p) return false; s = d.substr(p, n); p += n; return true; };
    while (p < d.size() && r.size() < CLPINS) { Clip c; DWORD w, h; std::string t; if (!num(w) || !num(h) || !get(t) || !get(c.html) || !get(c.rtf) || !get(c.png)) break; c.w = (int)w; c.h = (int)h; c.text = u16(t); c.pin = true; if (!c.text.empty() || !c.png.empty()) r.push_back(c); } return r;
}
static bool clCrypt(const std::string& in, std::string& out, bool lock) {
    DATA_BLOB a = { (DWORD)in.size(), (BYTE*)in.data() }, b = {}; if (in.empty() || !(lock ? CryptProtectData(&a, L"Paker", 0, 0, 0, CRYPTPROTECT_UI_FORBIDDEN, &b) : CryptUnprotectData(&a, 0, 0, 0, 0, CRYPTPROTECT_UI_FORBIDDEN, &b))) return false;
    out.assign((char*)b.pbData, b.cbData); SecureZeroMemory(b.pbData, b.cbData); LocalFree(b.pbData); return true;
}
static void clSave() { if (!g_clReady) return; std::string e; if (!clPins()) DeleteFileW(clFile().c_str()); else if (clCrypt(clPack(g_cl), e, true)) writeFile(clFile(), e); }

// ---------- odczyt schowka (osobny watek) ----------
enum { F_HTML, F_RTF, F_PNG, F_SKIP, F_OLD, F_CAN };
static UINT clFmt(int i) { static const UINT f[] = { RegisterClipboardFormatW(L"HTML Format"), RegisterClipboardFormatW(L"Rich Text Format"), RegisterClipboardFormatW(L"PNG"), RegisterClipboardFormatW(L"ExcludeClipboardContentFromMonitorProcessing"), RegisterClipboardFormatW(L"Clipboard Viewer Ignore"), RegisterClipboardFormatW(L"CanIncludeInClipboardHistory") }; return f[i]; }
static std::string clBlob(UINT f, size_t cap) { std::string r; HANDLE h = IsClipboardFormatAvailable(f) ? GetClipboardData(f) : 0; size_t n = h ? GlobalSize(h) : 0; if (n && n <= cap) if (void* p = GlobalLock(h)) { r.assign((char*)p, n); GlobalUnlock(h); } return r; }
static bool clRead(Clip& c) { // schowek jest otwarty; false: nic dla nas albo tresc poufna
    if (IsClipboardFormatAvailable(clFmt(F_SKIP)) || IsClipboardFormatAvailable(clFmt(F_OLD))) return false;
    if (IsClipboardFormatAvailable(clFmt(F_CAN))) { std::string v = clBlob(clFmt(F_CAN), 64); DWORD d = 0; if (v.size() >= 4) memcpy(&d, v.data(), 4); if (!d) return false; }
    if (IsClipboardFormatAvailable(CF_UNICODETEXT)) {
        std::string t = clBlob(CF_UNICODETEXT, CLTEXT); c.text.assign((const wchar_t*)t.data(), t.size() / 2); size_t z = c.text.find(L'\0'); if (z != ws::npos) c.text.resize(z);
        if (c.text.find_first_not_of(L" \t\r\n") == ws::npos) return false;
        c.html = clBlob(clFmt(F_HTML), CLTEXT); c.rtf = clBlob(clFmt(F_RTF), CLTEXT); return true;
    }
    HBITMAP b = IsClipboardFormatAvailable(CF_BITMAP) ? (HBITMAP)GetClipboardData(CF_BITMAP) : 0; BITMAP m; if (!b || !GetObjectW(b, sizeof m, &m)) return false;
    int w = m.bmWidth, h = abs(m.bmHeight); if (w < 1 || h < 1 || (long long)w * h > 40000000) return false;
    c.w = w; c.h = h; c.pic = std::make_shared<Bitmap>(w, h, PixelFormat32bppRGB); BitmapData d; Rect rc(0, 0, w, h); if (c.pic->LockBits(&rc, ImageLockModeWrite, PixelFormat32bppRGB, &d) != Ok) return false;
    BITMAPINFO bi = {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB }; HDC dc = GetDC(0); int n = GetDIBits(dc, b, 0, h, d.Scan0, &bi, DIB_RGB_COLORS); ReleaseDC(0, dc); c.pic->UnlockBits(&d); return n == h;
}
static LRESULT CALLBACK clProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    static int tries;
    if (m == WM_CLIPBOARDUPDATE) { tries = 0; SetTimer(h, 1, 120, 0); return 0; } // chwila przerwy, zeby nie przeszkadzac programowi, ktory wlasnie kopiuje
    if (m == WM_TIMER) {
        KillTimer(h, 1); if (GetClipboardOwner() == g_main) return 0; // sami wkladamy wpis z historii
        if (!OpenClipboard(h)) { if (++tries < 12) SetTimer(h, 1, 80, 0); return 0; }
        auto* c = new Clip; bool ok = clRead(*c); CloseClipboard();
        if (ok && c->pic) { c->png = toPng(*c->pic); c->pic = clThumb(*c->pic); ok = !c->png.empty(); }
        if (!ok || !PostMessageW(g_main, WM_CLIP, 0, (LPARAM)c)) delete c;
        return 0;
    } return DefWindowProcW(h, m, w, l);
}
static DWORD WINAPI clThread(void*) {
    CoInitializeEx(0, COINIT_APARTMENTTHREADED); auto* v = new std::vector<Clip>; { std::string e, d; if (readFile(clFile(), e, CLBYTES) && clCrypt(e, d, false)) *v = clUnpack(d); }
    for (size_t i = 0; i < v->size();) { Clip& c = (*v)[i]; if (!c.png.empty()) { auto b = fromPng(c.png); if (!b) { v->erase(v->begin() + i); continue; } c.w = b->GetWidth(); c.h = b->GetHeight(); c.pic = clThumb(*b); } i++; }
    if (!PostMessageW(g_main, WM_CLIP, 1, (LPARAM)v)) delete v;
    WNDCLASSW k = {}; k.lpfnWndProc = clProc; k.hInstance = g_inst; k.lpszClassName = L"PakerTaskbarClip"; RegisterClassW(&k); HWND h = CreateWindowExW(0, L"PakerTaskbarClip", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, 0, g_inst, 0); if (h) AddClipboardFormatListener(h);
    MSG m; while (GetMessageW(&m, 0, 0, 0) > 0) DispatchMessageW(&m);
    if (h) { RemoveClipboardFormatListener(h); DestroyWindow(h); } CoUninitialize(); return 0;
}
static void clSetup() { // wlacza albo wylacza zgodnie z ustawieniem; wylaczenie od razu czysci pamiec, a przypiete czekaja na dysku
    g_clUse = g_s.clip != 0; if (g_s.clip && !g_clTid) { if (HANDLE t = CreateThread(0, 0, clThread, 0, 0, &g_clTid)) CloseHandle(t); else g_clTid = 0; } else if (!g_s.clip && g_clTid) { PostThreadMessageW(g_clTid, WM_QUIT, 0, 0); g_clTid = 0; g_cl.clear(); g_clReady = false; }
}
static void clTest() { std::string o; for (auto& c : g_cl) o += std::string(c.pin ? "1" : "0") + "|" + (c.text.empty() ? "obraz " + std::to_string(c.w) + "x" + std::to_string(c.h) : u8(c.text)) + "\n"; writeFile(dataDir() + L"\\schowek.txt", o); } // tylko z /test

// ---------- wkladanie do schowka ----------
static bool clSet(UINT f, const void* d, size_t n) { HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, n); if (!g) return false; if (void* p = GlobalLock(g)) { memcpy(p, d, n); GlobalUnlock(g); if (SetClipboardData(f, g)) return true; } GlobalFree(g); return false; }
static bool clPut(const Clip& c, bool plain) {
    std::vector<BYTE> dib; if (c.text.empty()) { // zwykla bitmapa dla wszystkich programow, PNG dla nowszych
        auto b = fromPng(c.png); BitmapData d; if (!b) return false; int w = b->GetWidth(), h = b->GetHeight(); Rect rc(0, 0, w, h); if (b->LockBits(&rc, ImageLockModeRead, PixelFormat32bppRGB, &d) != Ok) return false;
        BITMAPINFOHEADER i = { sizeof i, w, h, 1, 32, BI_RGB, (DWORD)w * h * 4, 0, 0, 0, 0 }; dib.resize(sizeof i + (size_t)w * h * 4); memcpy(dib.data(), &i, sizeof i); for (int y = 0; y < h; y++) memcpy(&dib[sizeof i + (size_t)(h - 1 - y) * w * 4], (BYTE*)d.Scan0 + (ptrdiff_t)y * d.Stride, (size_t)w * 4); b->UnlockBits(&d); }
    bool open = false; for (int i = 0; i < 12 && !(open = OpenClipboard(g_main) != 0); i++) Sleep(20);
    if (!open) return false;
    EmptyClipboard(); bool ok; if (c.text.empty()) { ok = clSet(CF_DIB, dib.data(), dib.size()); clSet(clFmt(F_PNG), c.png.data(), c.png.size()); }
    else { ok = clSet(CF_UNICODETEXT, c.text.c_str(), (c.text.size() + 1) * 2); if (!plain && !c.html.empty()) clSet(clFmt(F_HTML), c.html.data(), c.html.size()); if (!plain && !c.rtf.empty()) clSet(clFmt(F_RTF), c.rtf.data(), c.rtf.size()); }
    CloseClipboard(); return ok;
}

// ---------- okienko ----------
static const double CLR = 66, CLG = 8; static const int CLVIS = 6; // wysokosc wpisu, odstep, tyle widac naraz
static const char *I_CLIP = "M6 5.500h12v15h-12zM9 3.500h6v4h-6zM9 12h6M9 16h6", *I_TACK = "M9 3.500h6l-1 6l3.500 3.500h-11l3.500 -3.500zM12 13v7.500";
static void clClamp() { int n = (int)g_cl.size(); g_clSel = max(0, min(n - 1, g_clSel)); g_clTop = max(0, min(n - CLVIS, g_clTop)); }
static void clShow() { clClamp(); g_clTop = max(g_clSel - CLVIS + 1, min(g_clTop, g_clSel)); clClamp(); } // zaznaczony wpis ma byc widoczny
static ws clPreview(const ws& s) { size_t a = s.find_first_not_of(L" \t\r\n"); ws r = a == ws::npos ? L"" : s.substr(a, 400); for (auto& c : r) if (c == '\t') c = ' '; return r; }
static double paintClip(UI& u) {
    G& q = u.q; double x = 14, y = 14, w = 344; size_t n = g_cl.size(); bool clear = g_s.clip && clPins() < n; ws t = T(L"Historia schowka"); double cw = clear ? min(130., q.tw(T(L"Wyczyść"), 13, true) + 26) : 0; q.text(t, x + 4, y, w - cw - 14, 32, q.fit(t, w - cw - 16, 18, true), g_t.ink, true); if (clear) u.btn(T(L"Wyczyść"), x + w - cw, y, cw, 32, A_CLCLEAR, 0, false, 0, 13); y += 42;
    if (!g_s.clip) { const wchar_t* s = T(L"Po włączeniu skrót Win+V pokaże ostatnio skopiowane teksty i obrazy. Historia zostaje na tym komputerze i znika po zamknięciu programu. Zapisane są tylko wpisy, które przypniesz."); double h = q.para(s, x + 14, y + 12, w - 28, 14, g_t.ink, false) + 26; u.tile(x, y, w, h); q.para(s, x + 14, y + 12, w - 28, 14, g_t.ink); y += h + 10; u.btn(T(L"Włącz"), x, y, w, 42, A_CLSET, 0, true); return y + 42 + 14; }
    if (!n) { const wchar_t* s = T(L"Skopiuj tekst albo obraz, a pojawi się tutaj."); double h = q.para(s, x + 52, y + 16, w - 66, 14, g_t.dim, false) + 34; u.tile(x, y, w, h); q.icon(I_CLIP, x + 16, y + h / 2 - 12, 24, g_t.acc); q.para(s, x + 52, y + 16, w - 66, 14, g_t.dim); return y + h + 14; }
    clClamp(); int vis = min((int)n, CLVIS); double y0 = y;
    for (int i = g_clTop; i < g_clTop + vis; i++) {
        const Clip& c = g_cl[i]; double tw = w - 40; bool on = i == g_clSel; u.tile(x, y, w, CLR); bool hot = u.zone(x, y, tw, CLR, A_CLPICK, i); if (hot) q.rr(x, y, w, CLR, 16, g_t.hov); if (on) q.ring(x, y, w, CLR, 16, g_t.acc, 2.4); u.focus(x, y, tw, CLR, 16);
        if (!c.text.empty()) { ws s = clPreview(c.text); double th = min(CLR - 14, q.para(s, x, y, tw - 20, 13, g_t.ink, false)); q.box(s, x + 14, y + (CLR - th) / 2, tw - 20, th + 2, 13, g_t.ink); }
        else if (c.pic) { double pw = c.pic->GetWidth(), ph = c.pic->GetHeight(), z = min(200 / pw, (CLR - 16) / ph), W = pw * z, H = ph * z; q.g.DrawImage(c.pic.get(), RectF((REAL)x + 14, (REAL)(y + (CLR - H) / 2), (REAL)W, (REAL)H)); q.ring(x + 13, y + (CLR - H) / 2 - 1, W + 2, H + 2, 2, g_t.hov); q.text(std::to_wstring(c.w) + L" × " + std::to_wstring(c.h), x + 24 + W, y, tw - 28 - W, CLR, 12.5, g_t.dim); }
        u.round(I_TACK, x + w - 38, y + 3, 30, A_CLPIN, i, c.pin); u.round("M7 7L17 17M17 7L7 17", x + w - 38, y + CLR - 33, 30, A_CLDEL, i, false); y += CLR + CLG;
    }
    if ((int)n > vis) { double H = y - CLG - y0; q.rr(x + w + 4, y0, 4, H, 2, g_t.hov); q.rr(x + w + 4, y0 + H * g_clTop / n, 4, H * vis / n, 2, g_t.acc); }
    const wchar_t* s = T(L"Enter wkleja, Shift+Enter bez formatowania, Delete usuwa"); q.text(s, x + 4, y - 2, w - 8, 20, q.fit(s, w - 10, 12.5, false, 8), g_t.dim); return y + 18 + 12;
}

// ---------- wybor i wklejenie ----------
static void panelClose(); static HWND g_clTo; static int g_clTry; static bool g_clCalm;
static bool clTarget(HWND h) { DWORD p = 0; if (!h || !IsWindowVisible(h) || IsIconic(h)) return false; GetWindowThreadProcessId(h, &p); ws c = classOf(h); return p != GetCurrentProcessId() && c != L"Progman" && c != L"WorkerW" && c != L"Shell_TrayWnd"; }
static void clPick(int i, bool plain) { // wpis trafia do schowka i od razu do okna, w ktorym ktos pracowal
    if (i < 0 || i >= (int)g_cl.size()) return;
    if (!clPut(g_cl[i], plain)) { MessageBeep(MB_ICONWARNING); return; }
    if (!g_cl[i].pin) { Clip c = g_cl[i]; clAdd(c); } if (g_test) clTest();
    HWND t = g_clTo; panelClose(); if (!clTarget(t)) return; // np. pulpit: zostaje samo skopiowanie
    SetForegroundWindow(t); g_clTry = 75; g_clCalm = false; SetTimer(g_main, 7, 20, 0);
}
static void clTick() { // Ctrl+V dopiero, gdy okno jest z powrotem na wierzchu, a klawisze sa puszczone
    bool held = false; for (int k : { VK_SHIFT, VK_CONTROL, VK_MENU, VK_LWIN, VK_RWIN, VK_RETURN }) held |= GetAsyncKeyState(k) < 0;
    if (--g_clTry < 0 || !IsWindow(g_clTo)) { KillTimer(g_main, 7); return; }
    if (held || GetForegroundWindow() != g_clTo) { g_clCalm = false; return; }
    if (!g_clCalm) { g_clCalm = true; return; }
    KillTimer(g_main, 7); sendKeys({ VK_CONTROL, 'V' });
}
static void clDel(int i) { if (i < 0 || i >= (int)g_cl.size()) return; bool p = g_cl[i].pin; g_cl.erase(g_cl.begin() + i); if (g_clSel > i) g_clSel--; clShow(); if (p) clSave(); if (g_test) clTest(); }
static void clPin(int i) { if (!clSwap(i)) { MessageBeep(MB_ICONWARNING); return; } clSave(); if (g_test) clTest(); }
static void clClear() { g_cl.resize(clPins()); g_clTop = g_clSel = 0; if (g_test) clTest(); }
static bool clKey(WPARAM w) { // strzalki chodza po calej liscie, takze po wpisach spoza widoku; false: zwykla obsluga okienka
    int n = (int)g_cl.size(); if (!g_s.clip || !n || g_keys) return false;
    int to = w == VK_UP ? g_clSel - 1 : w == VK_DOWN ? g_clSel + 1 : w == VK_PRIOR ? g_clSel - CLVIS : w == VK_NEXT ? g_clSel + CLVIS : w == VK_HOME ? 0 : w == VK_END ? n - 1 : -9999;
    if (to != -9999) { g_clSel = to; clShow(); return true; }
    if (w == VK_DELETE) { clDel(g_clSel); return true; }
    if (w == VK_RETURN || w == VK_SPACE) { clPick(g_clSel, GetKeyState(VK_SHIFT) < 0); return true; }
    return false;
}
