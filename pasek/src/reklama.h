// Dolny pasek z innymi programami Paker: lista i ikony tylko z pakersoft.com. Dolaczac po base.h.
#pragma once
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
static void loadAd(int turn) {
    if (g_adBusy) return;
    g_adBusy = true; ws cache = dataDir() + L"\\banners.json";
    std::thread([=] {
        std::string d; std::vector<Ad> v; if (download(L"pakersoft.com", L"/banners.json", 2000000, d)) v = parseAds(d);
        if (!v.empty()) writeFile(cache, d); else if (readFile(cache, d)) v = parseAds(d);
        auto* r = new AdRes; if (!v.empty()) { r->ad = v[turn % v.size()]; std::string p; if (!r->ad.icon.empty() && download(L"pakersoft.com", L"/" + u16(r->ad.icon), 300000, p)) if (IStream* s = SHCreateMemStream((const BYTE*)p.data(), (UINT)p.size())) { std::unique_ptr<Bitmap> b(Bitmap::FromStream(s)); if (b && b->GetLastStatus() == Ok && b->GetWidth() <= 1024 && b->GetHeight() <= 1024) r->pic = b->Clone(0, 0, b->GetWidth(), b->GetHeight(), PixelFormat32bppARGB); s->Release(); } }
        if (!PostMessageW(g_main, WM_AD, 0, (LPARAM)r)) { delete r->pic; delete r; } }).detach();
}
