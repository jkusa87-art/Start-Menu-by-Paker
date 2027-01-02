// Sprawdzenia bez klikania: /selftest plik, /render folder (obrazy okna), /ocr obraz wynik
static int selftest(const ws& out) {
    std::string o; int zle = 0; auto c = [&](const char* n, bool ok) { o += std::string(ok ? "OK   " : "BLAD ") + n + "\n"; zle += !ok; };
    RECT w = { 0, 0, 1920, 1040 }, v = { 1920, -200, 3000, 1720 };
    for (int i = 0; i < NUKL; i++) { for (const RECT& e : { w, v }) { double pole = 0; bool wew = true; for (auto& s : uklad(i)) { RECT r = strefa(e, s); pole += (double)(r.right - r.left) * (r.bottom - r.top); wew = wew && r.left >= e.left && r.top >= e.top && r.right <= e.right && r.bottom <= e.bottom && r.right > r.left && r.bottom > r.top; } double ma = (double)(e.right - e.left) * (e.bottom - e.top); c("strefy wypelniaja ekran", wew && fabs(pole - ma) < 1); } }
    g_u.uklad = 0; c("polowy: lewa", strefaPod(w, { 10, 10 }) == 0); c("polowy: prawa", strefaPod(w, { 1900, 500 }) == 1); c("poza ekranem", strefaPod(w, { -5, 5 }) == -1); c("ekran pionowy: dol", strefaPod(v, { 2000, 1600 }) == 1); RECT p = strefa(w, uklad(0)[0]), q = strefa(w, uklad(0)[1]); c("bez szpary miedzy strefami", p.right == q.left);
    c("kolor", hex(0x0A0BFF) == L"#0A0BFF" && rgb(0x0A0BFF) == L"rgb(10, 11, 255)"); c("odstepy", bezOdstepow(L"\u4F60 \u597D abc d") == L"\u4F60\u597D abc d"); c("skrot", skrot(N_TEKST) == L"Win + Ctrl + G" && skrot(N_CZUWAJ).empty());
    { std::vector<RECT> j = { { 0, 0, 1920, 1080 } }, d = { { 0, 0, 1920, 1080 }, { 1920, 0, 3840, 1080 } }, s = { { 0, 0, 1920, 1080 }, { 1920, 300, 3200, 1020 } }; c("rogi: cztery", rogPod({ 0, 0 }, j) == 0 && rogPod({ 1919, 0 }, j) == 1 && rogPod({ 0, 1079 }, j) == 2 && rogPod({ 1919, 1079 }, j) == 3); c("rogi: krawedz i srodek", rogPod({ 900, 0 }, j) == -1 && rogPod({ 0, 500 }, j) == -1 && rogPod({ 900, 500 }, j) == -1 && rogPod({ 6, 6 }, j) == -1);
        c("rogi: przejscie miedzy monitorami", rogPod({ 1919, 0 }, d) == -1 && rogPod({ 1920, 1079 }, d) == -1 && rogPod({ 3839, 0 }, d) == 1 && rogPod({ 0, 1079 }, d) == 2); c("rogi: monitory roznej wysokosci", rogPod({ 1919, 0 }, s) == 1 && rogPod({ 1920, 300 }, s) == -1 && rogPod({ 3199, 1019 }, s) == 3); }
    { MixOut a{ L"1", L"A", false }, b{ L"2", L"B", false }, t{ L"2", L"B", true }; c("glosnik: nastepny", nastepny({ a, t }) == 0 && nastepny({ t, a }) == 1 && nastepny({ a, b }) == 0 && nastepny({}) == -1); }
    o += "wolne litery: "; for (int l = 'A'; l <= 'Z'; l++) if (RegisterHotKey(0, 900 + l, MOD_WIN | MOD_CONTROL, l)) { o += (char)l; UnregisterHotKey(0, 900 + l); } o += "\n"; writeFile(out, o); return zle;
}
static CLSID koderPng() { UINT n = 0, z = 0; GetImageEncodersSize(&n, &z); std::vector<BYTE> b(z); auto* e = (ImageCodecInfo*)b.data(); GetImageEncoders(n, z, e); for (UINT i = 0; i < n; i++) if (!wcscmp(e[i].MimeType, L"image/png")) return e[i].Clsid; return CLSID(); }
static int render(const ws& dir) { // okno w obu trybach i wszystkich jezykach; napisy, ktore sie nie mieszcza, widac od razu
    SHCreateDirectoryExW(0, dir.c_str(), 0); CLSID png = koderPng(); g_wycisz = true; g_s.color = 0;
    g_u.rog[0] = R_OKNA; g_u.rog[1] = R_PULPIT; g_u.rog[2] = R_MENU; for (int z = 0; z < 3; z++) for (int j = 0; j < NLANG; j++) { g_lang = j; g_zakl = z; g_s.theme = j % 2 ? 2 : 1; setTheme(); double H = wysokosc(); Layer L; L.size((int)(PW * 1.25), (int)(H * 1.25)); panObraz(L, 1.25, H); Bitmap b(L.w, L.ht, L.w * 4, PixelFormat32bppPARGB, (BYTE*)L.bits); b.Save((dir + L"\\okno" + std::to_wstring(z) + L"-" + u16(LCODE[j]) + L".png").c_str(), &png, 0); }
    return 0;
}
static int ocrPlik(const ws& in, const ws& out) {
    Bitmap b(in.c_str()); int w = b.GetWidth(), h = b.GetHeight(); if (b.GetLastStatus() != Ok || w < 4) return 3; std::vector<DWORD> p((size_t)w * h); BitmapData d; d.Scan0 = p.data(); d.Stride = w * 4; d.Width = w; d.Height = h; d.PixelFormat = PixelFormat32bppRGB; Rect r(0, 0, w, h); b.LockBits(&r, ImageLockModeRead | ImageLockModeUserInputBuf, PixelFormat32bppRGB, &d); b.UnlockBits(&d);
    int W, H, k = 2; ws s; auto v = powieksz(p.data(), w, { 0, 0, w, h }, W, H); std::thread([&] { CoInitializeEx(0, COINIT_MULTITHREADED); k = czytaj(v, W, H, s); CoUninitialize(); }).join(); writeFile(out, std::to_string(k) + "\n" + u8(s)); return k;
}
