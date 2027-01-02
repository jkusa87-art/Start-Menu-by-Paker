// Pasek Zadan by Paker - dane systemu i zastepowanie paska Windows
#pragma once
#include "base.h"
#include <batclass.h>
#include <devguid.h>
#include <endpointvolume.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <netioapi.h>
#include <mmdeviceapi.h>
#include <audiopolicy.h>
#include <netlistmgr.h>
#include <setupapi.h>
#include <wbemidl.h>
#include <winioctl.h>

// ---------- dzwiek, jasnosc, muzyka, obciazenie ----------
struct Media { bool on = false, play = false; ws title, artist, app; bool operator==(const Media& o) const { return on == o.on && play == o.play && title == o.title && artist == o.artist; } };
static std::atomic<int> g_vol{ -1 }, g_mut{ 0 }, g_volAdd{ 0 }, g_volSet{ -1 }, g_volFlip{ 0 }, g_bri{ -1 }, g_briSet{ -1 }, g_cpu{ 0 }, g_ram{ 0 }, g_net{ 0 }, g_mediaCmd{ 0 }; // siec: 0 brak, 1 kabel, 2 Wi-Fi
static std::mutex g_mm; static Media g_media; static HANDLE g_sysEv; static double g_ramUsed, g_ramAll;

template <class F, class... A> static HRESULT vcall(void* p, int i, A... a) { return (*(F***)p)[i](p, a...); } // metoda interfejsu WinRT po numerze
typedef HRESULT(STDMETHODCALLTYPE FnP)(void*, void**); typedef HRESULT(STDMETHODCALLTYPE FnI)(void*, int*); typedef ULONG(STDMETHODCALLTYPE FnR)(void*); typedef HRESULT(STDMETHODCALLTYPE FnQ)(void*, REFIID, void**);
static void rel(void*& p) { if (p) (*(FnR***)p)[2](p); p = 0; }
struct WinRt { // Windows.Media.Control: co teraz gra; biblioteka wczytywana w locie
    typedef HRESULT(WINAPI* TGet)(void*, REFIID, void**); typedef HRESULT(WINAPI* TNew)(const wchar_t*, UINT32, void**); typedef HRESULT(WINAPI* TDel)(void*); typedef const wchar_t*(WINAPI* TBuf)(void*, UINT32*);
    TGet get = 0; TNew mk = 0; TDel del = 0; TBuf buf = 0; void* mgr = 0; bool tried = false;
    ws str(void* o, int i) { void* s = 0; ws r; if (SUCCEEDED(vcall<FnP>(o, i, &s)) && s) { UINT32 n = 0; const wchar_t* b = buf(s, &n); r.assign(b, n); del(s); } return r; }
    void* wait(void* op, int steps = 150) { // wynik operacji asynchronicznej, domyslnie najwyzej 1,5 s
        static const GUID AI = { 0x36, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } }; void *ai = 0, *r = 0; if (!op) return 0;
        if (SUCCEEDED(vcall<FnQ>(op, 0, (REFIID)AI, &ai)) && ai) { int st = 0; for (int n = 0; n < steps; n++) { if (FAILED(vcall<FnI>(ai, 7, &st)) || st) break; Sleep(10); } if (st == 1) vcall<FnP>(op, 8, &r); rel(ai); }
        rel(op); return r;
    }
    bool libs() {
        HMODULE m = LoadLibraryW(L"combase.dll"); if (!m) return false;
        get = (TGet)(void*)GetProcAddress(m, "RoGetActivationFactory"); mk = (TNew)(void*)GetProcAddress(m, "WindowsCreateString"); del = (TDel)(void*)GetProcAddress(m, "WindowsDeleteString"); buf = (TBuf)(void*)GetProcAddress(m, "WindowsGetStringRawBuffer"); return get && mk && del && buf;
    }
    int place(double& la, double& lo) { // lokalizacja z Windows: 0 jest, 1 wylaczona albo bez zgody, 2 nie udalo sie ustalic, -1 brak w systemie
        typedef HRESULT(WINAPI* TAct)(void*, void**); auto act = libs() ? (TAct)(void*)GetProcAddress(GetModuleHandleW(L"combase.dll"), "RoActivateInstance") : 0; if (!act) return -1;
        static const GUID GL = { 0xa9c3bf62, 0x4524, 0x4989, { 0x8a, 0xa9, 0xde, 0x01, 0x9d, 0x2e, 0x55, 0x1f } }; typedef HRESULT(STDMETHODCALLTYPE FnD)(void*, double*); ws n = L"Windows.Devices.Geolocation.Geolocator"; void *s = 0, *o = 0, *g = 0, *op = 0, *p = 0, *c = 0; int r = -1, st = 0;
        if (SUCCEEDED(mk(n.c_str(), (UINT32)n.size(), &s))) { if (FAILED(act(s, &o))) o = 0; del(s); }
        if (o && SUCCEEDED(vcall<FnQ>(o, 0, (REFIID)GL, &g)) && g) {
            r = 2; if (SUCCEEDED(vcall<FnI>(g, 12, &st)) && st == 3) r = 1;
            else if (SUCCEEDED(vcall<FnP>(g, 13, &op))) p = wait(op, 1200); else r = 1;
            if (p && SUCCEEDED(vcall<FnP>(p, 6, &c)) && c && SUCCEEDED(vcall<FnD>(c, 6, &la)) && SUCCEEDED(vcall<FnD>(c, 7, &lo)) && fabs(la) <= 90 && fabs(lo) <= 180 && (la || lo)) r = 0;
        }
        rel(c); rel(p); rel(g); rel(o); return r;
    }
    bool open() {
        if (mgr || tried) return mgr != 0;
        tried = true; if (!libs()) return false;
        static const GUID ST = { 0x2050c4ee, 0x11a0, 0x57de, { 0xae, 0xd7, 0xc9, 0x7c, 0x70, 0x33, 0x82, 0x45 } }; ws n = L"Windows.Media.Control.GlobalSystemMediaTransportControlsSessionManager"; void *s = 0, *f = 0, *op = 0;
        if (SUCCEEDED(mk(n.c_str(), (UINT32)n.size(), &s))) { if (SUCCEEDED(get(s, ST, &f)) && f) { if (SUCCEEDED(vcall<FnP>(f, 6, &op))) mgr = wait(op); rel(f); } del(s); }
        return mgr != 0;
    }
    int status(void* s) { void* i = 0; int st = 0; if (SUCCEEDED(vcall<FnP>(s, 9, &i)) && i) { vcall<FnI>(i, 7, &st); rel(i); } return st; }
    std::vector<void*> sessions() { // wszystkie odtwarzacze, ten wskazany przez Windows pierwszy
        std::vector<void*> r; void *s = 0, *v = 0; if (!open()) return r;
        if (SUCCEEDED(vcall<FnP>(mgr, 6, &s)) && s) r.push_back(s);
        if (SUCCEEDED(vcall<FnP>(mgr, 7, &v)) && v) { int n = 0; vcall<FnI>(v, 7, &n); typedef HRESULT(STDMETHODCALLTYPE FnAt)(void*, UINT32, void**); for (int i = 0; i < n && i < 16; i++) { void* x = 0; if (SUCCEEDED(vcall<FnAt>(v, 6, (UINT32)i, &x)) && x) r.push_back(x); } rel(v); }
        return r;
    }
    Media info(void* s) { Media m; int st = status(s); m.play = st == 4; void *op = 0, *p = 0; if (SUCCEEDED(vcall<FnP>(s, 7, &op))) p = wait(op); if (p) { m.title = str(p, 6); m.artist = str(p, 9); rel(p); } m.app = str(s, 6); m.on = !m.title.empty() && st >= 1; return m; }
    Media read(int cmd) {
        Media m; auto v = sessions(); if (v.empty()) return m;
        size_t k = 0; for (size_t i = 0; i < v.size(); i++) if (status(v[i]) == 4) { k = i; break; } // gra = pierwszenstwo
        if (cmd) { void* op = 0; if (SUCCEEDED(vcall<FnP>(v[k], cmd == 1 ? 20 : cmd == 2 ? 16 : 17, &op))) rel(op); Sleep(150); }
        m = info(v[k]); for (void*& x : v) rel(x); return m;
    }
};
static Media g_held; static ULONGLONG g_heldAt; // zatrzymane z paska: programy radiowe koncza wtedy zgloszenie, a my pamietamy, co wznowic
static Media mediaStep(WinRt& rt, int cmd) {
    static Media last; bool held = g_held.on; if (held && GetTickCount64() - g_heldAt > 600000) { g_held = Media(); held = false; }
    if (cmd && held) { WORD k = cmd == 1 ? VK_MEDIA_PLAY_PAUSE : cmd == 2 ? VK_MEDIA_NEXT_TRACK : VK_MEDIA_PREV_TRACK; INPUT i[2] = {}; for (auto& x : i) { x.type = INPUT_KEYBOARD; x.ki.wVk = k; x.ki.dwFlags = KEYEVENTF_EXTENDEDKEY; } i[1].ki.dwFlags |= KEYEVENTF_KEYUP; SendInput(2, i, sizeof(INPUT)); Sleep(300); cmd = 0; }
    if (cmd == 1 && last.on && last.play) { g_held = last; g_held.play = false; g_heldAt = GetTickCount64(); }
    Media m = rt.read(cmd); last = m; if (m.on) { if (m.play) g_held = Media(); return m; } return g_held.on ? g_held : m;
}
struct Wmi {
    IWbemServices* s = 0;
    explicit Wmi(const wchar_t* ns) {
        IWbemLocator* l = 0; if (FAILED(CoCreateInstance(CLSID_WbemLocator, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&l)))) return;
        BSTR b = SysAllocString(ns); if (FAILED(l->ConnectServer(b, 0, 0, 0, WBEM_FLAG_CONNECT_USE_MAX_WAIT, 0, 0, &s))) s = 0;
        SysFreeString(b); l->Release(); if (s) CoSetProxyBlanket(s, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, 0, RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE, 0, EOAC_NONE);
    }
    ~Wmi() { if (s) s->Release(); }
    void each(const wchar_t* q, const std::function<void(IWbemClassObject*)>& f) {
        if (!s) return;
        IEnumWbemClassObject* e = 0; BSTR a = SysAllocString(L"WQL"), b = SysAllocString(q);
        if (SUCCEEDED(s->ExecQuery(a, b, WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY, 0, &e))) { IWbemClassObject* o = 0; ULONG n = 0; while (e->Next(4000, 1, &o, &n) == S_OK && n) { f(o); o->Release(); } e->Release(); } SysFreeString(a); SysFreeString(b);
    }
    static int num(IWbemClassObject* o, const wchar_t* k, int d) { VARIANT v; VariantInit(&v); int r = d; if (SUCCEEDED(o->Get(k, 0, &v, 0, 0)) && v.vt != VT_NULL && SUCCEEDED(VariantChangeType(&v, &v, 0, VT_I4))) r = v.lVal; VariantClear(&v); return r; }
    static ws str(IWbemClassObject* o, const wchar_t* k) { VARIANT v; VariantInit(&v); ws r; if (SUCCEEDED(o->Get(k, 0, &v, 0, 0)) && v.vt == VT_BSTR && v.bstrVal) r = v.bstrVal; VariantClear(&v); return r; }
};
static int briRead(Wmi& w) { int r = -1; w.each(L"SELECT CurrentBrightness FROM WmiMonitorBrightness", [&](IWbemClassObject* o) { r = Wmi::num(o, L"CurrentBrightness", -1); }); return r; }
static void briWrite(Wmi& w, int v) {
    w.each(L"SELECT * FROM WmiMonitorBrightnessMethods", [&](IWbemClassObject* o) {
        ws p = Wmi::str(o, L"__PATH"); BSTR cn = SysAllocString(L"WmiMonitorBrightnessMethods"), mn = SysAllocString(L"WmiSetBrightness"), pa = SysAllocString(p.c_str()); IWbemClassObject *c = 0, *in = 0, *i = 0;
        if (SUCCEEDED(w.s->GetObject(cn, 0, 0, &c, 0)) && SUCCEEDED(c->GetMethod(mn, 0, &in, 0)) && in && SUCCEEDED(in->SpawnInstance(0, &i))) {
            VARIANT a; a.vt = VT_BSTR; a.bstrVal = SysAllocString(L"0"); i->Put(L"Timeout", 0, &a, 0); VariantClear(&a); a.vt = VT_UI1; a.bVal = (BYTE)v; i->Put(L"Brightness", 0, &a, 0); w.s->ExecMethod(pa, mn, 0, 0, i, 0, 0); i->Release(); }
        if (in) in->Release();
        if (c) c->Release();
        SysFreeString(cn); SysFreeString(mn); SysFreeString(pa);
    });
}
// ---------- glosnosc programow i wybor glosnika ----------
static ws exeOf(DWORD pid);
struct MixApp { ws key, exe; int vol = 0; bool mut = false; bool operator==(const MixApp& o) const { return key == o.key && vol == o.vol && mut == o.mut; } }; // key: sciezka programu malymi literami albo "#sys" (dzwieki systemu)
struct MixOut { ws id, name; bool def = false; bool operator==(const MixOut& o) const { return id == o.id && name == o.name && def == o.def; } };
struct Mix { std::vector<MixApp> apps; std::vector<MixOut> outs; bool operator==(const Mix& o) const { return apps == o.apps && outs == o.outs; } };
struct MixCmd { ws key; int vol; }; // vol: 0-100, -1 = wycisz albo przywroc
static Mix g_mix; static std::vector<MixCmd> g_mixCmd; static ws g_outCmd; static std::atomic<bool> g_mixOn{ false }; // g_mix, g_mixCmd i g_outCmd pod g_mm
static void mixAdd(std::vector<MixApp>& v, const MixApp& a) { for (auto& o : v) if (o.key == a.key) { o.vol = max(o.vol, a.vol); o.mut = o.mut && a.mut; return; } v.push_back(a); } // kilka sesji jednego programu to jeden suwak
static void mixSort(std::vector<MixApp>& v) { std::sort(v.begin(), v.end(), [](const MixApp& a, const MixApp& b) { bool x = a.key == L"#sys", y = b.key == L"#sys"; if (x != y) return y; ws p = PathFindFileNameW(a.key.c_str()), q = PathFindFileNameW(b.key.c_str()); return p != q ? p < q : a.key < b.key; }); }
static void outSet(IMMDeviceEnumerator* en, const ws& id) { // to samo wywolanie, z ktorego korzystaja ustawienia dzwieku Windows; nie jest opisane w dokumentacji
    static const CLSID C = { 0x870af99c, 0x171d, 0x4f9e, { 0xaf, 0x0d, 0xe6, 0x3d, 0xf4, 0x0c, 0x2b, 0xc9 } }; static const IID I = { 0xf8679f50, 0x850a, 0x41cf, { 0x9c, 0x72, 0x43, 0x0f, 0x29, 0x02, 0x90, 0xc8 } };
    auto cur = [&](ERole r) { ws s; IMMDevice* d = 0; LPWSTR w = 0; if (SUCCEEDED(en->GetDefaultAudioEndpoint(eRender, r, &d)) && SUCCEEDED(d->GetId(&w))) s = w; CoTaskMemFree(w); if (d) d->Release(); return s; }; bool calls = cur(eConsole) == cur(eCommunications); // osobne urzadzenie do rozmow zostaje bez zmian
    void* p = 0; if (FAILED(CoCreateInstance(C, 0, CLSCTX_ALL, I, &p)) || !p) return;
    typedef HRESULT(STDMETHODCALLTYPE FnD)(void*, PCWSTR, ERole); for (ERole r : { eConsole, eMultimedia, eCommunications }) if (r != eCommunications || calls) vcall<FnD>(p, 13, id.c_str(), r); rel(p);
}
static Mix mixRead(IMMDeviceEnumerator* en, const std::vector<MixCmd>& cmd) { // wykonuje polecenia i zwraca stan po zmianie
    Mix m; IMMDevice* d = 0; LPWSTR w = 0; ws def; if (!en || FAILED(en->GetDefaultAudioEndpoint(eRender, eConsole, &d)) || !d) return m;
    if (SUCCEEDED(d->GetId(&w))) def = w; CoTaskMemFree(w);
    IAudioSessionManager2* sm = 0; IAudioSessionEnumerator* se = 0; int n = 0; std::map<ws, bool> flip;
    if (SUCCEEDED(d->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, 0, (void**)&sm)) && SUCCEEDED(sm->GetSessionEnumerator(&se)) && SUCCEEDED(se->GetCount(&n)))
        for (int pass = 0; pass < 2; pass++) for (int i = 0; i < n; i++) { // najpierw odczyt, zeby wyciszenie dzialalo tak samo na wszystkie sesje programu
            IAudioSessionControl* c = 0; IAudioSessionControl2* c2 = 0; ISimpleAudioVolume* v = 0; AudioSessionState st = AudioSessionStateExpired; DWORD pid = 0; MixApp a; float f = 0; BOOL mu = FALSE;
            if (SUCCEEDED(se->GetSession(i, &c)) && SUCCEEDED(c->GetState(&st)) && st != AudioSessionStateExpired && SUCCEEDED(c->QueryInterface(__uuidof(IAudioSessionControl2), (void**)&c2)) && SUCCEEDED(c->QueryInterface(__uuidof(ISimpleAudioVolume), (void**)&v))) {
                bool sys = c2->IsSystemSoundsSession() == S_OK; c2->GetProcessId(&pid); a.exe = sys ? L"" : exeOf(pid); a.key = sys ? ws(L"#sys") : lower(a.exe);
                if (!a.key.empty() && SUCCEEDED(v->GetMasterVolume(&f)) && SUCCEEDED(v->GetMute(&mu))) {
                    if (!pass) { auto q = flip.emplace(a.key, mu != 0); if (!q.second) q.first->second = q.first->second && mu; }
                    else { for (auto& k : cmd) if (k.key == a.key) { if (k.vol >= 0) { f = max(0, min(100, k.vol)) / 100.f; v->SetMasterVolume(f, 0); if (mu && k.vol) v->SetMute(mu = FALSE, 0); } else v->SetMute(mu = !flip[a.key], 0); } a.vol = (int)(f * 100 + .5f); a.mut = mu != 0; mixAdd(m.apps, a); } } }
            if (v) v->Release();
            if (c2) c2->Release();
            if (c) c->Release(); }
    if (se) se->Release();
    if (sm) sm->Release();
    d->Release(); mixSort(m.apps);
    IMMDeviceCollection* dc = 0; UINT k = 0; static const PROPERTYKEY NAME = { { 0xa45c254e, 0xdf1c, 0x4efd, { 0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0 } }, 14 };
    if (SUCCEEDED(en->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &dc)) && SUCCEEDED(dc->GetCount(&k))) for (UINT i = 0; i < k; i++) { MixOut o; IPropertyStore* s = 0; d = 0; w = 0; if (SUCCEEDED(dc->Item(i, &d)) && SUCCEEDED(d->GetId(&w))) { o.id = w; o.def = o.id == def; if (SUCCEEDED(d->OpenPropertyStore(STGM_READ, &s))) { o.name = propStr(s, NAME); s->Release(); } if (!o.name.empty()) m.outs.push_back(o); } CoTaskMemFree(w); if (d) d->Release(); }
    if (dc) dc->Release();
    return m;
}
static int netKind() { // jaka karta prowadzi teraz do internetu
    DWORD idx = 0; if (GetBestInterface(0x08080808, &idx) != NO_ERROR) return 0;
    MIB_IF_ROW2 r = {}; r.InterfaceIndex = idx; if (GetIfEntry2(&r) != NO_ERROR || r.OperStatus != IfOperStatusUp) return 0; return r.Type == IF_TYPE_IEEE80211 ? 2 : 1;
}
static std::atomic<bool> g_panelOpen{ false };
static void sysWorker() { // jeden watek na dane systemu: zawieszona usluga nie zatrzyma paska
    CoInitializeEx(0, COINIT_MULTITHREADED); CoInitializeSecurity(0, -1, 0, 0, RPC_C_AUTHN_LEVEL_DEFAULT, RPC_C_IMP_LEVEL_IMPERSONATE, 0, EOAC_NONE, 0);
    WinRt rt; IMMDeviceEnumerator* en = 0; IAudioEndpointVolume* ev = 0; ws id; std::unique_ptr<Wmi> wm; ULONGLONG li = 0, lk = 0, lu = 0; int n = 0;
    for (;; n++) {
        bool ch = false; if (!en) CoCreateInstance(__uuidof(MMDeviceEnumerator), 0, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void**)&en);
        IMMDevice* d = 0; LPWSTR s = 0;
        if (en && SUCCEEDED(en->GetDefaultAudioEndpoint(eRender, eConsole, &d)) && SUCCEEDED(d->GetId(&s))) { if (id != s || !ev) { if (ev) ev->Release(); ev = 0; id = s; d->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, 0, (void**)&ev); } }
        else if (ev) { ev->Release(); ev = 0; id.clear(); }
        CoTaskMemFree(s); if (d) d->Release();
        int add = g_volAdd.exchange(0), set = g_volSet.exchange(-1), flip = g_volFlip.exchange(0), v = -1; BOOL mu = FALSE; float f = 0;
        if (ev && SUCCEEDED(ev->GetMasterVolumeLevelScalar(&f)) && SUCCEEDED(ev->GetMute(&mu))) {
            if (add || set >= 0) { f = max(0.f, min(1.f, (set >= 0 ? set / 100.f : f) + add / 100.f)); ev->SetMasterVolumeLevelScalar(f, 0); if (mu && f > 0) ev->SetMute(mu = FALSE, 0); }
            if (flip & 1) ev->SetMute(mu = !mu, 0);
            v = (int)(f * 100 + .5f);
        }
        ch |= v != g_vol || (mu != 0) != (g_mut != 0); g_vol = v; g_mut = mu != 0;
        { std::vector<MixCmd> mc; ws out; { std::lock_guard<std::mutex> l(g_mm); mc.swap(g_mixCmd); out.swap(g_outCmd); } if (en && !out.empty()) { outSet(en, out); ch = true; SetEvent(g_sysEv); /* od razu odczyt glosnosci nowego urzadzenia */ } if (g_mixOn || !mc.empty()) { Mix m = mixRead(en, mc); std::lock_guard<std::mutex> l(g_mm); if (!(m == g_mix)) { g_mix = m; ch = true; } } }
        int bs = g_briSet.exchange(-1); if (n == 0 || bs >= 0 || (g_panelOpen && n % 5 == 0)) { if (!wm) wm.reset(new Wmi(L"ROOT\\WMI")); if (bs >= 0 && g_bri >= 0) { briWrite(*wm, bs); g_bri = bs; } else { int b = briRead(*wm); ch |= b != g_bri; g_bri = b; } }
        { Media m = mediaStep(rt, g_mediaCmd.exchange(0)); std::lock_guard<std::mutex> l(g_mm); if (!(m == g_media)) { g_media = m; ch = true; } }
        if (n % 2 == 0) {
            FILETIME a, b, c; if (GetSystemTimes(&a, &b, &c)) { auto q = [](FILETIME x) { return (ULONGLONG)x.dwHighDateTime << 32 | x.dwLowDateTime; }; ULONGLONG i = q(a), k = q(b), u = q(c), all = (k - lk) + (u - lu); if (li && all) { int p = (int)(100 - (i - li) * 100 / all); p = max(0, min(100, p)); ch |= p != g_cpu; g_cpu = p; } li = i; lk = k; lu = u; }
            MEMORYSTATUSEX m = { sizeof m }; if (GlobalMemoryStatusEx(&m)) { ch |= (int)m.dwMemoryLoad != g_ram; g_ram = (int)m.dwMemoryLoad; g_ramAll = m.ullTotalPhys / 1073741824.; g_ramUsed = (m.ullTotalPhys - m.ullAvailPhys) / 1073741824.; }
            int k = netKind(); ch |= k != g_net; g_net = k;
        }
        if (ch) PostMessageW(g_main, WM_SYS, 0, 0);
        WaitForSingleObject(g_sysEv, 1000);
    }
}

// ---------- stan sprzetu ----------
struct Hw { bool ready = false; double diskAll = 0, diskFree = 0; int diskHealth = -1, diskState = -1, diskTemp = -1, batHealth = -1; ws diskName; }; static Hw g_hw; static std::atomic<bool> g_hwBusy{ false };
static int batteryHealth() { // pojemnosc teraz / pojemnosc fabryczna
    static const GUID CB = { 0x72631e54, 0x78A4, 0x11d0, { 0xbc, 0xf7, 0x00, 0xaa, 0x00, 0xb7, 0xb3, 0x2a } };
    HDEVINFO di = SetupDiGetClassDevsW(&CB, 0, 0, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE); if (di == INVALID_HANDLE_VALUE) return -1; int r = -1;
    for (DWORD i = 0; i < 4 && r < 0; i++) {
        SP_DEVICE_INTERFACE_DATA d = { sizeof d, {}, 0, 0 }; if (!SetupDiEnumDeviceInterfaces(di, 0, &CB, i, &d)) break;
        DWORD z = 0; SetupDiGetDeviceInterfaceDetailW(di, &d, 0, 0, &z, 0); if (!z) continue;
        std::vector<BYTE> b(z); auto* p = (SP_DEVICE_INTERFACE_DETAIL_DATA_W*)b.data(); p->cbSize = sizeof *p; if (!SetupDiGetDeviceInterfaceDetailW(di, &d, p, z, 0, 0)) continue;
        HANDLE h = CreateFileW(p->DevicePath, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING, 0, 0); if (h == INVALID_HANDLE_VALUE) continue;
        BATTERY_QUERY_INFORMATION q = {}; BATTERY_INFORMATION bi = {}; DWORD w = 0, o = 0;
        if (DeviceIoControl(h, IOCTL_BATTERY_QUERY_TAG, &w, sizeof w, &q.BatteryTag, sizeof q.BatteryTag, &o, 0) && q.BatteryTag && DeviceIoControl(h, IOCTL_BATTERY_QUERY_INFORMATION, &q, sizeof q, &bi, sizeof bi, &o, 0) && bi.DesignedCapacity && bi.FullChargedCapacity) r = min(100, (int)(bi.FullChargedCapacity * 100. / bi.DesignedCapacity + .5));
        CloseHandle(h);
    } SetupDiDestroyDeviceInfoList(di); return r;
}
static void nvmeHealth(int disk, Hw& o) { // dziennik SMART dysku NVMe; nie wymaga administratora, tylko czyta
    wchar_t n[40]; swprintf(n, 40, L"\\\\.\\PhysicalDrive%d", disk); HANDLE h = CreateFileW(n, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING, 0, 0); if (h == INVALID_HANDLE_VALUE) return;
    const DWORD head = FIELD_OFFSET(STORAGE_PROPERTY_QUERY, AdditionalParameters), len = head + sizeof(STORAGE_PROTOCOL_SPECIFIC_DATA) + 512; std::vector<BYTE> b(len, 0);
    auto* q = (STORAGE_PROPERTY_QUERY*)b.data(); q->PropertyId = (STORAGE_PROPERTY_ID)50; q->QueryType = PropertyStandardQuery; auto* p = (STORAGE_PROTOCOL_SPECIFIC_DATA*)q->AdditionalParameters;
    p->ProtocolType = (STORAGE_PROTOCOL_TYPE)3; p->DataType = 2; p->ProtocolDataRequestValue = 2; p->ProtocolDataOffset = sizeof *p; p->ProtocolDataLength = 512; DWORD g = 0; // NVMe, strona dziennika 2
    if (DeviceIoControl(h, IOCTL_STORAGE_QUERY_PROPERTY, b.data(), len, b.data(), len, &g, 0) && g >= len) {
        auto* r = (STORAGE_PROTOCOL_SPECIFIC_DATA*)(b.data() + 8); const BYTE* s = (const BYTE*)r + r->ProtocolDataOffset;
        if (r->ProtocolDataOffset >= sizeof *r && r->ProtocolDataOffset + 512 <= len - 8) { int t = (s[1] | s[2] << 8) - 273; if (t > 0 && t < 120) { o.diskTemp = t; o.diskHealth = max(0, 100 - s[5]); if (s[0]) o.diskState = max(1, o.diskState); } }
    } CloseHandle(h);
}
static void loadHw() {
    if (g_hwBusy.exchange(true)) return;
    std::thread([] {
        CoInitializeEx(0, COINIT_MULTITHREADED); auto* o = new Hw; o->ready = true; wchar_t win[MAX_PATH] = L"C:\\"; GetWindowsDirectoryW(win, MAX_PATH); ws root = ws(win).substr(0, 2);
        ULARGE_INTEGER a, t; if (GetDiskFreeSpaceExW((root + L"\\").c_str(), &a, &t, 0)) { o->diskAll = t.QuadPart / 1073741824.; o->diskFree = a.QuadPart / 1073741824.; }
        int disk = -1; HANDLE h = CreateFileW((L"\\\\.\\" + root).c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING, 0, 0); if (h != INVALID_HANDLE_VALUE) { STORAGE_DEVICE_NUMBER n; DWORD g; if (DeviceIoControl(h, IOCTL_STORAGE_GET_DEVICE_NUMBER, 0, 0, &n, sizeof n, &g, 0)) disk = (int)n.DeviceNumber; CloseHandle(h); }
        { Wmi w(L"ROOT\\Microsoft\\Windows\\Storage"); w.each(L"SELECT DeviceId, FriendlyName, HealthStatus FROM MSFT_PhysicalDisk", [&](IWbemClassObject* q) { if (_wtoi(Wmi::str(q, L"DeviceId").c_str()) == disk) { o->diskState = Wmi::num(q, L"HealthStatus", -1); o->diskName = Wmi::str(q, L"FriendlyName"); } }); }
        if (o->diskState > 2) o->diskState = -1;
        if (disk >= 0) nvmeHealth(disk, *o);
        o->batHealth = batteryHealth(); CoUninitialize(); if (!PostMessageW(g_main, WM_HWINFO, 0, (LPARAM)o)) delete o; }).detach();
}

// ---------- pogoda: Open-Meteo, tylko gdy podano miasto ----------
struct Wea { int st = 0; double now = 0, lo = 0, hi = 0; int code = 0; bool day = true; struct H { int hour, code; double t; bool day; }; std::vector<H> h; ws city; std::string lat, lon; bool located = false; }; static Wea g_wea; static bool g_weaBusy, g_weaAgain; // st: 0 brak, 1 jest, 2 blad sieci, 3 nie ma takiego miasta
static bool parseWeather(const std::string& d, Wea& w) {
    JsP p(d); Js j = p.val(); auto c = j.get("current"), h = j.get("hourly"), y = j.get("daily"); if (!p.ok || !c || !h || !y) return false; auto t = c->get("temperature_2m"), k = c->get("weather_code"), dd = c->get("is_day"); if (!t || !k) return false;
    w.now = t->num(); w.code = (int)k->num(); w.day = !dd || dd->num() != 0; auto ht = h->get("time"), hv = h->get("temperature_2m"), hc = h->get("weather_code"), hd = h->get("is_day"); w.h.clear();
    if (ht && hv && hc) for (size_t i = 1; i < ht->a.size() && i < hv->a.size() && i < hc->a.size() && w.h.size() < 5; i++) { const std::string& q = ht->a[i].s; if (q.size() >= 13) w.h.push_back({ atoi(q.substr(11, 2).c_str()), (int)hc->a[i].num(), hv->a[i].num(), !hd || i >= hd->a.size() || hd->a[i].num() != 0 }); }
    auto lo = y->get("temperature_2m_min"), hi = y->get("temperature_2m_max"); if (lo && hi && !lo->a.empty() && !hi->a.empty()) { w.lo = lo->a[0].num(); w.hi = hi->a[0].num(); } w.st = 1; return true;
}
static std::string deg2(double v) { char b[24]; snprintf(b, 24, "%.2f", v); return b; } // dwa miejsca po przecinku, czyli okolo kilometra: dokladniejsze polozenie nie wychodzi z komputera
static ws placeName(const std::string& d) { JsP p(d); Js j = p.val(); if (p.ok) for (const char* k : { "city", "locality", "principalSubdivision" }) if (const Js* v = j.get(k)) if (v->t == 1 && !v->s.empty() && v->s.size() < 200) return u16(v->s); return L""; }
static bool weaOn() { return g_s.locAuto == 1 || !g_s.city.empty(); }
static void loadWeather(bool find) {
    if (g_weaBusy) { g_weaAgain |= find; return; }
    if (!weaOn()) return;
    g_weaBusy = true; ws city = g_s.city; std::string la = g_s.lat, lo = g_s.lon; ws lng = u16(LCODE[g_lang]), here = T(L"Twoja lokalizacja"); bool loc = g_s.locAuto == 1;
    std::thread([=] {
        auto* w = new Wea; w->city = city; w->lat = la; w->lon = lo; w->st = 2; std::string d;
        if (loc) { // miejsce z Windows; nazwe miasta pobieramy tylko, gdy miejsce sie zmienilo
            CoInitializeEx(0, COINIT_MULTITHREADED); WinRt rt; double x = 0, y = 0; w->located = true;
            if (!rt.place(x, y)) { std::string a = deg2(x), b = deg2(y); if (a != la || b != lo || city.empty() || city == here) { w->city = here; if (download(L"api.bigdatacloud.net", L"/data/reverse-geocode-client?latitude=" + u16(a) + L"&longitude=" + u16(b) + L"&localityLanguage=" + lng, 200000, d)) { ws n = placeName(d); if (!n.empty()) w->city = n; } } w->lat = a; w->lon = b; }
            CoUninitialize(); if (w->lat.empty()) w->st = 0; // nie wiadomo gdzie: zostaje pole na miasto
        } else if (find || la.empty()) {
            w->lat.clear(); if (download(L"geocoding-api.open-meteo.com", L"/v1/search?count=1&format=json&language=" + lng + L"&name=" + urlEnc(city), 200000, d)) { JsP p(d); Js j = p.val(); auto r = j.get("results"); w->st = p.ok ? 3 : 2; if (r && !r->a.empty()) { auto a = r->a[0].get("latitude"), b = r->a[0].get("longitude"), n = r->a[0].get("name"); if (a && b && numOk(a->s) && numOk(b->s)) { w->lat = a->s; w->lon = b->s; if (n && !n->s.empty()) w->city = u16(n->s); } } }
        }
        if (!w->lat.empty()) { w->st = 2; if (download(L"api.open-meteo.com", L"/v1/forecast?latitude=" + u16(w->lat) + L"&longitude=" + u16(w->lon) + L"&current=temperature_2m,weather_code,is_day&hourly=temperature_2m,weather_code,is_day&forecast_hours=6&daily=temperature_2m_min,temperature_2m_max&forecast_days=1&timezone=auto", 200000, d)) parseWeather(d, *w); }
        if (!PostMessageW(g_main, WM_WEATHER, 0, (LPARAM)w)) delete w; }).detach();
}
static const char* weaIcon(int c, bool day) { return c <= 1 ? day ? I_SUN : I_MOON : c <= 3 ? I_CLOUD : c <= 48 ? I_FOG : c >= 95 ? I_STORM : (c >= 71 && c <= 77) || c == 85 || c == 86 ? I_SNOW : I_RAIN; }
static const wchar_t* weaName(int c) { return c <= 1 ? T(L"Pogodnie") : c <= 3 ? T(L"Pochmurno") : c <= 48 ? T(L"Mgła") : c >= 95 ? T(L"Burza") : (c >= 71 && c <= 77) || c == 85 || c == 86 ? T(L"Śnieg") : T(L"Deszcz"); }
static ws deg(double t) { int v = (int)floor(t + .5); return (v < 0 ? L"−" + std::to_wstring(-v) : std::to_wstring(v)) + L"°"; }

// ---------- otwarte okna ----------
struct Task { ws key, launch, exe, name, icon, icon2; bool pin = false, flash = false, zestaw = false; std::vector<HWND> w; Bitmap* own = 0; };
static std::vector<Task> g_tasks;
struct WinId { DWORD pid; ws aumid, exe; }; static std::map<HWND, WinId> g_ids;
static ws exeOf(DWORD pid) { ws r; if (HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid)) { wchar_t b[1024]; DWORD n = 1024; if (QueryFullProcessImageNameW(h, 0, b, &n)) r = b; CloseHandle(h); } return r; }
static ws classOf(HWND h) { wchar_t c[128] = L""; GetClassNameW(h, c, 128); return c; }
static ws titleOf(HWND h) { wchar_t t[300] = L""; InternalGetWindowText(h, t, 300); return t; }
static bool isTask(HWND h) { // te same zasady co na zwyklym pasku
    if (!IsWindowVisible(h)) return false;
    LONG_PTR ex = GetWindowLongPtrW(h, GWL_EXSTYLE); DWORD pid = 0; GetWindowThreadProcessId(h, &pid); if (pid == GetCurrentProcessId()) return false;
    if (!(ex & WS_EX_APPWINDOW) && ((ex & (WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE)) || GetWindow(h, GW_OWNER))) return false;
    int cl = 0; if (SUCCEEDED(DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cl, sizeof cl)) && cl) return false;
    ws c = classOf(h); if (c == L"Progman" || c == L"WorkerW" || c == L"Shell_TrayWnd" || c == L"Shell_SecondaryTrayWnd" || c == L"Windows.UI.Core.CoreWindow" || c == L"XamlExplorerHostIslandWindow") return false;
    return !titleOf(h).empty() || (ex & WS_EX_APPWINDOW);
}
static const WinId& idOf(HWND h) {
    DWORD pid = 0; GetWindowThreadProcessId(h, &pid); auto i = g_ids.find(h); if (i != g_ids.end() && i->second.pid == pid) return i->second;
    WinId d = { pid, L"", exeOf(pid) }; IPropertyStore* s = 0; if (SUCCEEDED(SHGetPropertyStoreForWindow(h, IID_PPV_ARGS(&s)))) { d.aumid = propStr(s, PK_AUMID); s->Release(); } return g_ids[h] = d;
}
static ws exeName(const ws& exe) { // opis z pliku programu, a gdy go nie ma, nazwa pliku
    static std::map<ws, ws> m; auto i = m.find(exe); if (i != m.end()) return i->second;
    ws r = PathFindFileNameW(exe.c_str()); size_t q = r.rfind(L'.'); if (q != ws::npos) r.resize(q); DWORD z = GetFileVersionInfoSizeW(exe.c_str(), 0);
    if (z) { std::vector<BYTE> b(z); struct { WORD l, c; }* t = 0; UINT n = 0; if (GetFileVersionInfoW(exe.c_str(), 0, z, b.data()) && VerQueryValueW(b.data(), L"\\VarFileInfo\\Translation", (void**)&t, &n) && n >= 4) { wchar_t k[80]; swprintf(k, 80, L"\\StringFileInfo\\%04x%04x\\FileDescription", t->l, t->c); wchar_t* v = 0; if (VerQueryValueW(b.data(), k, (void**)&v, &n) && n > 1 && *v) r = v; } }
    return m[exe] = r;
}
static bool isAppId(const ws& p) { return p.find(L"shell:AppsFolder\\") == 0; }
static bool zestawCzesci(const ws& p, ws& a, ws& b) { if (p.compare(0, 7, L"zestaw:")) return false; size_t i = p.find(L'|'); if (i == ws::npos || i == 7 || i + 1 >= p.size()) return false; a = p.substr(7, i - 7); b = p.substr(i + 1); return true; }
static Task pinTask(const ws& p) {
    { ws a, b; if (zestawCzesci(p, a, b)) { Task x = pinTask(a), y = pinTask(b), z; z.pin = z.zestaw = true; z.launch = p; z.key = lower(p); z.name = x.name + L" + " + y.name; z.icon = x.icon; z.icon2 = y.icon; return z; } }
    Task t; t.pin = true; t.launch = t.icon = p; ws n = PathFindFileNameW(p.c_str()); size_t q = n.rfind(L'.'); if (q != ws::npos && !isAppId(p)) n.resize(q);
    t.name = n; Link l; if (lower(PathFindExtensionW(p.c_str())) == L".lnk" && readLink(p, l)) { t.exe = lower(l.target); t.key = lower(!l.aumid.empty() ? l.aumid : l.target); }
    else if (isAppId(p)) { t.key = lower(p.substr(17)); IShellItem* s = 0; if (SUCCEEDED(SHCreateItemFromParsingName(p.c_str(), 0, IID_PPV_ARGS(&s)))) { PWSTR w = 0; if (SUCCEEDED(s->GetDisplayName(SIGDN_NORMALDISPLAY, &w))) t.name = w; CoTaskMemFree(w); s->Release(); } }
    else { t.exe = t.key = lower(p); t.name = exeName(p); }
    if (t.key.empty()) t.key = lower(p);
    return t;
}
// ---------- Menedzer plikow by Paker pod ikona folderu i Win+E (do wlaczenia) ----------
static std::atomic<bool> g_plUse{ false };
static ws plExe() { // sciezka z instalatora Menedzera plikow; pusta = nie jest zainstalowany
    for (DWORD f : { 0x00010000, 0x00020000 }) { wchar_t b[MAX_PATH] = L""; DWORD z = sizeof b; if (RegGetValueW(HKEY_LOCAL_MACHINE, L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\PakerFileManager", L"InstallLocation", RRF_RT_REG_SZ | f, 0, b, &z)) continue; ws p = b; p.erase(std::remove(p.begin(), p.end(), L'"'), p.end()); while (!p.empty() && p.back() == L'\\') p.pop_back(); p += L"\\File Manager by Paker.exe"; if (moduly::jest(p)) return p; }
    return L"";
}
static bool isFolder(const Task& t) { return !t.zestaw && (ws(PathFindFileNameW((t.exe.empty() ? t.key : t.exe).c_str())) == L"explorer.exe" || t.key == L"microsoft.windows.explorer" || lower(t.launch).find(L"file explorer") != ws::npos); }
static bool plOpen() { ws p = g_s.pliki ? plExe() : L""; if (p.empty()) return false; run(p); return true; } // drugie uruchomienie wysuwa otwarte okno
static void importPins() { // pierwszy raz: to, co bylo przypiete do paska Windows
    ws d = known(FOLDERID_RoamingAppData) + L"\\Microsoft\\Internet Explorer\\Quick Launch\\User Pinned\\TaskBar\\"; WIN32_FIND_DATAW f; HANDLE h = FindFirstFileW((d + L"*.lnk").c_str(), &f);
    if (h != INVALID_HANDLE_VALUE) { do g_s.pins.push_back(d + f.cFileName); while (FindNextFileW(h, &f)); FindClose(h); }
    bool ex = false; for (auto& p : g_s.pins) ex |= lower(p).find(L"file explorer") != ws::npos; if (!ex) g_s.pins.insert(g_s.pins.begin(), known(FOLDERID_Windows) + L"\\explorer.exe");
    g_s.pinned = true; saveCfg();
}
static Bitmap* winIcon(HWND h) {
    HICON ic = 0; DWORD_PTR r = 0; if (SendMessageTimeoutW(h, WM_GETICON, ICON_BIG, 0, SMTO_ABORTIFHUNG | SMTO_BLOCK, 100, &r) && r) ic = (HICON)r;
    if (!ic) ic = (HICON)GetClassLongPtrW(h, GCLP_HICON);
    return ic ? bmpFromIcon(ic, iconPixels(ic)) : 0;
}
static BOOL CALLBACK enumTask(HWND h, LPARAM l) { if (isTask(h)) ((std::vector<HWND>*)l)->push_back(h); return TRUE; }
static bool match(const Task& t, const WinId& d) {
    if (t.zestaw) return false; // okna zostaja przy swoich programach
    ws a = lower(d.aumid), e = lower(d.exe); if (!a.empty() && a == t.key) return true;
    if (!a.empty() && t.key.find(L'\\') == ws::npos) return false; // rozne identyfikatory = rozne programy
    if (e.empty()) return false;
    if (e == t.key || e == t.exe) return true;
    return t.pin && t.exe.empty() && PathFindFileNameW(e.c_str()) == ws(L"explorer.exe") && lower(t.launch).find(L"file explorer") != ws::npos;
}
static bool rescan() { // true = cos sie zmienilo
    std::vector<HWND> v; EnumWindows(enumTask, (LPARAM)&v); std::vector<Task> old; old.swap(g_tasks); auto sig = [](const std::vector<Task>& q) { ws s; for (auto& t : q) { s += t.key + (t.pin ? L"+" : L"-") + (t.flash ? L"!" : L""); for (HWND h : t.w) s += std::to_wstring((ULONG_PTR)h) + L","; } return s; }; ws was = sig(old);
    static std::map<ws, Task> pins; for (auto& p : g_s.pins) { auto i = pins.find(p); if (i == pins.end()) i = pins.emplace(p, pinTask(p)).first; Task t = i->second; for (auto& o : old) if (o.key == t.key) t.flash = o.flash; bool dup = false; for (auto& o : g_tasks) dup |= o.key == t.key; if (!dup) g_tasks.push_back(t); }
    size_t np = g_tasks.size(); for (auto& o : old) if (!o.pin) { bool dup = false; for (auto& t : g_tasks) dup |= t.key == o.key; if (!dup) { Task t = o; t.w.clear(); g_tasks.push_back(t); } } // otwarte zostaja na swoich miejscach
    std::set<HWND> live(v.begin(), v.end()); for (auto i = g_ids.begin(); i != g_ids.end();) if (!IsWindow(i->first)) i = g_ids.erase(i); else ++i;
    auto put = [&](HWND h) {
        const WinId& d = idOf(h); for (auto& t : g_tasks) if (match(t, d)) { if (std::find(t.w.begin(), t.w.end(), h) == t.w.end()) t.w.push_back(h); return; }
        Task t; t.key = lower(!d.aumid.empty() ? d.aumid : d.exe); if (t.key.empty()) t.key = L"okno:" + std::to_wstring((ULONG_PTR)h); t.exe = lower(d.exe);
        if (d.aumid.find(L'!') != ws::npos) { t.launch = t.icon = L"shell:AppsFolder\\" + d.aumid; t.name = titleOf(h); } else { t.launch = t.icon = d.exe; t.name = d.exe.empty() ? titleOf(h) : exeName(d.exe); if (!d.aumid.empty() || d.exe.empty() || !ExtractIconExW(d.exe.c_str(), -1, 0, 0, 0)) t.own = winIcon(h); }
        t.w.push_back(h); g_tasks.push_back(t);
    };
    for (auto& o : old) for (HWND h : o.w) if (live.count(h)) put(h);
    for (size_t i = v.size(); i--;) put(v[i]);
    for (size_t i = np; i < g_tasks.size();) if (g_tasks[i].w.empty()) g_tasks.erase(g_tasks.begin() + i); else i++;
    for (auto& t : g_tasks) if (t.w.empty()) t.flash = false;
    return sig(g_tasks) != was;
}

#include "kolory.h"

// ---------- pasek Windows: chowanie i pewny powrot ----------
static HWND g_host, g_real; static HWINEVENTHOOK g_showHook;
static HWND realTray() { HWND h = 0; while ((h = FindWindowExW(0, h, L"Shell_TrayWnd", 0))) { DWORD p = 0; GetWindowThreadProcessId(h, &p); if (lower(PathFindFileNameW(exeOf(p).c_str())) == L"explorer.exe") return h; } return 0; }
static void secTrays(bool show) { // paski Windows na pozostalych ekranach
    HWND h = 0; while ((h = FindWindowExW(0, h, L"Shell_SecondaryTrayWnd", 0))) { if ((IsWindowVisible(h) != 0) == show) continue; DWORD p = 0; GetWindowThreadProcessId(h, &p); if (lower(PathFindFileNameW(exeOf(p).c_str())) == L"explorer.exe") ShowWindowAsync(h, show ? SW_SHOWNA : SW_HIDE); }
}
static UINT abm(HWND tray, DWORD msg, LPARAM l = 0) { APPBARDATA a = { sizeof a }; a.hWnd = tray; a.lParam = l; return (UINT)SHAppBarMessage(msg, &a); }
static void restoreTaskbar() { // dziala takze z procesu straznika
    HWND t = realTray(); if (t) { DWORD old = regDw(MYKEY, L"TrayState", 0); abm(t, ABM_SETSTATE, old == ABS_AUTOHIDE ? ABS_AUTOHIDE : ABS_ALWAYSONTOP); ShowWindowAsync(t, SW_SHOW); secTrays(true); regSet(MYKEY, L"Active", 0); } // bez Eksploratora zostaje Active = 1 i sprawe konczy straznik
}
static void CALLBACK onShow(HWINEVENTHOOK, DWORD, HWND h, LONG o, LONG, DWORD, DWORD) { if (o == OBJID_WINDOW && (h == g_real || (g_s.multi && classOf(h) == L"Shell_SecondaryTrayWnd"))) ShowWindowAsync(h, SW_HIDE); } // np. po klawiszu Windows
static void hideTaskbar() {
    HWND t = realTray(); if (!t) return;
    if (t != g_real) {
        g_real = t; if (!regDw(MYKEY, L"Active", 0)) { regSet(MYKEY, L"TrayState", abm(t, ABM_GETSTATE)); regSet(MYKEY, L"Active", 1); }
        abm(t, ABM_SETSTATE, ABS_AUTOHIDE); DWORD pid = 0; GetWindowThreadProcessId(t, &pid); if (g_showHook) UnhookWinEvent(g_showHook); g_showHook = SetWinEventHook(EVENT_OBJECT_SHOW, EVENT_OBJECT_SHOW, 0, onShow, pid, 0, WINEVENT_OUTOFCONTEXT);
    }
    if (IsWindowVisible(t)) ShowWindowAsync(t, SW_HIDE);
    secTrays(!g_s.multi);
}
static int guard(DWORD pid) { // osobny maly proces: gdy pasek zniknie albo sie zawiesi, wraca pasek Windows
    HANDLE m = CreateMutexW(0, TRUE, L"Local\\PakerTaskbarGuard"); if (GetLastError() == ERROR_ALREADY_EXISTS && WaitForSingleObject(m, 10000) == WAIT_TIMEOUT) return 0;
    HANDLE h = OpenProcess(SYNCHRONIZE | PROCESS_TERMINATE, FALSE, pid); int hung = 0;
    while (h && WaitForSingleObject(h, 4000) == WAIT_TIMEOUT) { HWND w = FindWindowW(L"PakerTaskbarBar", 0); hung = w && IsHungAppWindow(w) ? hung + 1 : 0; if (hung >= 3) { TerminateProcess(h, 3); WaitForSingleObject(h, 3000); break; } }
    if (!FindWindowW(L"PakerTaskbarMain", 0)) kolKoniec();
    if (regDw(MYKEY, L"Active", 0)) for (int i = 0; i < 40; i++) { if (realTray()) { Sleep(300); restoreTaskbar(); Sleep(1500); if (HWND t = realTray()) if (IsWindowVisible(t)) break; } else if (i == 10 && !GetShellWindow()) { ws e = known(FOLDERID_Windows) + L"\\explorer.exe"; ShellExecuteW(0, L"open", e.c_str(), 0, 0, SW_SHOWNORMAL); } Sleep(500); } // Eksplorator padl i Windows go nie podniosl: bez niego nie ma paska ani pulpitu
    return 0;
}
static void CALLBACK guardGone(void*, BOOLEAN) { PostMessageW(g_main, WM_GUARDGONE, 0, 0); }
static void startGuard() {
    ws c = L"\"" + myExe() + L"\" /guard " + std::to_wstring(GetCurrentProcessId()); STARTUPINFOW s = { sizeof s }; PROCESS_INFORMATION p; if (!CreateProcessW(0, &c[0], 0, 0, FALSE, DETACHED_PROCESS, 0, 0, &s, &p)) return;
    CloseHandle(p.hThread); HANDLE w; RegisterWaitForSingleObject(&w, p.hProcess, guardGone, 0, INFINITE, WT_EXECUTEONLYONCE);
}

// ---------- ikony przy zegarze ----------
// Programy zglaszaja ikony oknu klasy Shell_TrayWnd. Nasze ukryte okno o tej nazwie najpierw oddaje wszystko paskowi Windows, a potem zapamietuje ikone.
struct TIcon { HWND h; UINT id, cb = 0, ver = 0; GUID guid = {}; bool hasGuid = false, hidden = false, ours = false, known = false, verOk = false; ULONGLONG since = 0; int mono = 0; Bitmap* bmp = 0; ws tip; RECT at = {}; }; // known: widzielismy zgloszenie ikony albo jej wersje, wiec wiadomo, jakich zawiadomien oczekuje program
static bool g_hostLog; static std::vector<TIcon> g_tray; static bool g_trayDirty;
#pragma pack(push, 1)
struct NID32 { DWORD cb, hWnd, uID, uFlags, uCb, hIcon; wchar_t tip[128]; DWORD state, mask; wchar_t info[256]; DWORD ver; wchar_t title[64]; DWORD infoFlags; GUID guid; DWORD balloon; };
struct TrayMsg { DWORD sig, msg; NID32 n; };
struct RectMsg { DWORD sig, msg, cb, hWnd, uID; GUID guid; };
#pragma pack(pop)
static HWND h32(DWORD v) { return (HWND)(LONG_PTR)(LONG)v; }
static TIcon* findIcon(HWND h, UINT id, const GUID* g) { for (auto& t : g_tray) if (g && t.hasGuid ? IsEqualGUID(t.guid, *g) : t.h == h && t.id == id) return &t; return 0; }
static bool ownTwin(const TIcon& t) { // glosnosc, siec i bateria samego Windows: mamy wlasne przy zegarze, wiec drugich nie pokazujemy
    if (t.hasGuid && t.guid.Data1 >= 0x7820AE73 && t.guid.Data1 <= 0x7820AE75 && t.guid.Data2 == 0x23E3 && t.guid.Data3 == 0x4229) return true;
    wchar_t c[40] = L""; GetClassNameW(t.h, c, 40); return !lstrcmpiW(c, L"SystemTray_Main") && t.tip.find(L'%') != ws::npos; // bateria podaje procent
}
static bool trayApply(const TrayMsg& m, size_t len) { // len: tyle bajtow przyszlo; starsze programy wysylaja krotsza strukture
    const size_t base = FIELD_OFFSET(TrayMsg, n) + FIELD_OFFSET(NID32, tip); if (len < base || m.sig != 0x34753423) return false; const NID32& n = m.n; HWND h = h32(n.hWnd); bool hg = (n.uFlags & NIF_GUID) && len >= FIELD_OFFSET(TrayMsg, n) + FIELD_OFFSET(NID32, balloon);
    TIcon* t = findIcon(h, n.uID, hg ? &n.guid : 0); bool added = false;
    if (m.msg == NIM_DELETE) { if (t) { delete t->bmp; g_tray.erase(g_tray.begin() + (t - g_tray.data())); g_trayDirty = true; } return false; }
    if (m.msg == NIM_SETVERSION) { if (t && len >= FIELD_OFFSET(TrayMsg, n) + FIELD_OFFSET(NID32, title)) { t->ver = n.ver; t->known = t->verOk = true; } return false; }
    if (m.msg != NIM_ADD && m.msg != NIM_MODIFY) return false;
    if (!t) { if (!IsWindow(h)) return false; TIcon x; x.h = h; x.id = n.uID; x.since = GetTickCount64(); x.hasGuid = hg; if (hg) x.guid = n.guid; g_tray.push_back(x); t = &g_tray.back(); }
    if (m.msg == NIM_ADD) added = t->known = true; // takze ponowne zgloszenie: Eksplorator juz zna te ikone i odmawia, a program po odmowie nie podalby wersji i menu by nie dzialalo
    if (hg && !t->hasGuid) { t->hasGuid = true; t->guid = n.guid; }
    t->h = h; if (n.uFlags & NIF_MESSAGE) t->cb = n.uCb;
    if (n.uFlags & NIF_ICON) { delete t->bmp; HICON ic = (HICON)(LONG_PTR)(LONG)n.hIcon; t->bmp = bmpFromIcon(ic, iconPixels(ic)); t->mono = monoKind(t->bmp); }
    if ((n.uFlags & NIF_TIP) && len >= base + 2) { size_t c = min<size_t>(128, (len - base) / 2), i = 0; while (i < c && n.tip[i]) i++; t->tip.assign(n.tip, i); }
    if ((n.uFlags & NIF_STATE) && len >= FIELD_OFFSET(TrayMsg, n) + FIELD_OFFSET(NID32, info) && (n.mask & NIS_HIDDEN)) t->hidden = (n.state & NIS_HIDDEN) != 0;
    t->ours = ownTwin(*t); if (g_hostLog) { wchar_t gs[50] = L"-", c[60] = L""; if (t->hasGuid) StringFromGUID2(t->guid, gs, 50); GetClassNameW(t->h, c, 60); std::string o; readFile(dataDir() + L"\\zgloszenia.txt", o); o += "ikona " + u8(c) + " " + u8(gs) + " " + u8(t->tip.substr(0, 40)) + (t->ours ? " (wlasna)" : "") + "\n"; writeFile(dataDir() + L"\\zgloszenia.txt", o); } g_trayDirty = true; return added;
}
// W chwili startu wersja ikony potrafi trafic do ukrytego paska Windows zamiast do nas, a bez niej program nie otworzy menu. Taki program prosimy (najwyzej dwa razy) o ponowne zgloszenie, tak jak po restarcie Eksploratora.
static std::map<std::pair<HWND, UINT>, int> g_verAsk;
static std::vector<DWORD> trayUnsure(ULONGLONG now) { std::vector<DWORD> v; for (auto& t : g_tray) if (!t.verOk && !t.ours && now - t.since > 3000) { int& n = g_verAsk[{ t.h, t.id }]; if (n >= 2) continue; n++; t.since = now; DWORD p = 0; GetWindowThreadProcessId(t.h, &p); if (p && std::find(v.begin(), v.end(), p) == v.end()) v.push_back(p); } return v; }
struct AskEnum { const std::vector<DWORD>* pids; UINT msg; };
static BOOL CALLBACK askWin(HWND h, LPARAM l) { auto& a = *(AskEnum*)l; DWORD p = 0; GetWindowThreadProcessId(h, &p); if (std::find(a.pids->begin(), a.pids->end(), p) != a.pids->end()) SendNotifyMessageW(h, a.msg, 0, 0); return TRUE; }
static void trayAsk(UINT msg) { auto v = trayUnsure(GetTickCount64()); if (v.empty()) return; AskEnum a{ &v, msg }; EnumWindows(askWin, (LPARAM)&a); for (auto i = g_verAsk.begin(); i != g_verAsk.end();) if (!IsWindow(i->first.first)) i = g_verAsk.erase(i); else ++i; }
static void trayPrune() { for (size_t i = 0; i < g_tray.size();) if (!IsWindow(g_tray[i].h)) { delete g_tray[i].bmp; g_tray.erase(g_tray.begin() + i); g_trayDirty = true; } else i++; }
static void trayClick(const TIcon& t, UINT down, UINT up, POINT p) {
    AllowSetForegroundWindow(ASFW_ANY); /* menu moze pokazywac inny proces tego samego programu */ auto post = [&](UINT e, bool v4) { if (v4) PostMessageW(t.h, t.cb, MAKEWPARAM(p.x, p.y), MAKELPARAM(e, t.id)); else PostMessageW(t.h, t.cb, t.id, e); }; auto send = [&](UINT e) { post(e, t.ver >= 4); };
    if (!t.cb) return;
    send(WM_MOUSEMOVE); send(down); send(up); if (t.ver >= 3) send(up == WM_RBUTTONUP ? WM_CONTEXTMENU : NIN_SELECT);
    else if (!t.known) post(up == WM_RBUTTONUP ? WM_CONTEXTMENU : NIN_SELECT, true); // program zglosil sie przed startem paska i nie wiemy, ktorej wersji uzywa
}
static LRESULT CALLBACK hostProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_COPYDATA) {
        auto* c = (COPYDATASTRUCT*)l; LRESULT r = 0; HWND real = g_real && IsWindow(g_real) ? g_real : realTray(); DWORD_PTR x = 0; if (real && SendMessageTimeoutW(real, m, w, l, SMTO_ABORTIFHUNG, 3000, &x)) r = (LRESULT)x;
        if (g_hostLog && c && c->dwData == 0) { std::string o; readFile(dataDir() + L"\\zgloszenia.txt", o); DWORD msg = 0; if (c->cbData >= 44) memcpy(&msg, (BYTE*)c->lpData + (c->cbData >= 64 ? 48 : 40), 4); o += "dane " + std::to_string(c->cbData) + " polecenie " + std::to_string(msg) + " wynik " + std::to_string(r) + " blad " + std::to_string(GetLastError()) + "\n"; writeFile(dataDir() + L"\\zgloszenia.txt", o); }
        if (c && c->dwData == 1 && c->lpData) { TrayMsg t = {}; size_t n = min<size_t>(c->cbData, sizeof t); memcpy(&t, c->lpData, n); if (trayApply(t, n)) r = TRUE; if (g_trayDirty) PostMessageW(g_main, WM_SYS, 1, 0); }
        else if (c && c->dwData == 3 && c->lpData && c->cbData >= sizeof(RectMsg)) { RectMsg q; memcpy(&q, c->lpData, sizeof q); GUID z = {}; TIcon* t = findIcon(h32(q.hWnd), q.uID, IsEqualGUID(q.guid, z) ? 0 : &q.guid); if (t && t->at.right > t->at.left) return q.msg == 1 ? MAKELRESULT(t->at.left, t->at.top) : MAKELRESULT(t->at.right - t->at.left, t->at.bottom - t->at.top); }
        return r;
    }
    if (m == WM_COMMAND || (m >= WM_USER && m < 0xC000)) { if (g_real) PostMessageW(g_real, m, w, l); return 0; } // np. „pokaz pulpit” wysylane przez inne programy
    return DefWindowProcW(h, m, w, l);
}
