// Pasek Zadan by Paker - upuszczanie plikow na ikony programow
// Plik upuszczony na ikonie otwiera sie w tym programie. Przytrzymanie nad ikona otwartego programu wysuwa jego okno, zeby upuscic plik w srodku.
// Zrodlo zawsze dowiaduje sie o skrocie albo kopii, nigdy o przeniesieniu, wiec plik zostaje na swoim miejscu.
#pragma once
#include <shobjidl.h>
static ws argQuote(const ws& s) { // jeden parametr dla programu, wedlug zasad CommandLineToArgvW
    ws r = L"\""; size_t b = 0; for (wchar_t c : s) { if (c == L'\\') { b++; continue; } r.append(c == L'"' ? b * 2 + 1 : b, L'\\'); b = 0; r += c; } r.append(b * 2, L'\\'); return r + L"\"";
}
static ws dropArgs(const std::vector<ws>& f) { ws r; for (auto& x : f) { ws a = argQuote(x); if (r.size() + a.size() > 30000) return L""; r += (r.empty() ? L"" : L" ") + a; } return r; }
static bool dropCan(const Task& t) { return !t.launch.empty() && !t.zestaw && !isFolder(t); } // na folderze plik nie ma czego otworzyc; mozna go upuscic w wysunietym oknie
static bool openPackaged(const ws& id, const std::vector<ws>& f) { // aplikacje ze Sklepu
    IApplicationActivationManager* m = 0; bool ok = false; if (FAILED(CoCreateInstance(CLSID_ApplicationActivationManager, 0, CLSCTX_ALL, IID_PPV_ARGS(&m)))) return false;
    std::vector<LPITEMIDLIST> v; for (auto& x : f) { LPITEMIDLIST p = 0; if (SUCCEEDED(SHParseDisplayName(x.c_str(), 0, &p, 0, 0)) && p) v.push_back(p); }
    IShellItemArray* a = 0; DWORD pid = 0; if (!v.empty() && SUCCEEDED(SHCreateShellItemArrayFromIDLists((UINT)v.size(), (LPCITEMIDLIST*)v.data(), &a))) { CoAllowSetForegroundWindow(m, 0); ok = SUCCEEDED(m->ActivateForFile(id.c_str(), a, L"open", &pid)); a->Release(); }
    for (auto p : v) CoTaskMemFree(p);
    m->Release(); return ok;
}
static void dropOpen(const Task& t, const std::vector<ws>& f) {
    if (f.empty() || !dropCan(t)) return;
    ws args = dropArgs(f); if (args.empty()) { MessageBeep(MB_ICONWARNING); return; }
    if (!isAppId(t.launch)) { run(t.launch, L"", args); return; }
    AllowSetForegroundWindow(ASFW_ANY); ws id = t.launch.substr(17), exe = t.exe; std::thread([=] { CoInitializeEx(0, COINIT_APARTMENTTHREADED); bool ok = openPackaged(id, f); CoUninitialize(); if (!ok) run(exe.empty() ? t.launch : exe, L"", args); }).detach();
}
static std::vector<ws> dropFiles(IDataObject* d) {
    std::vector<ws> v; FORMATETC f = { CF_HDROP, 0, DVASPECT_CONTENT, -1, TYMED_HGLOBAL }; STGMEDIUM m = {}; if (!d || FAILED(d->GetData(&f, &m))) return v;
    HDROP h = (HDROP)m.hGlobal; UINT n = DragQueryFileW(h, 0xFFFFFFFF, 0, 0); for (UINT i = 0; i < n && i < 1000; i++) { ws s(DragQueryFileW(h, i, 0, 0) + 1, 0); s.resize(DragQueryFileW(h, i, &s[0], (UINT)s.size())); if (!s.empty()) v.push_back(s); }
    ReleaseStgMedium(&m); return v;
}
static HWND g_dropW; static int g_dropAt = -1; // okno do wysuniecia i element pod mysza
static void dropRaise() { if (IsWindow(g_dropW)) swGo(g_dropW); g_dropW = 0; }
struct BarDrop : IDropTarget {
    HWND h; LONG n = 1; bool files = false; IDropTargetHelper* help = 0; explicit BarDrop(HWND w) : h(w) { CoCreateInstance(CLSID_DragDropHelper, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&help)); }
    virtual ~BarDrop() { if (help) help->Release(); }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID i, void** p) override { if (i == __uuidof(IUnknown) || i == __uuidof(IDropTarget)) { *p = static_cast<IDropTarget*>(this); AddRef(); return S_OK; } *p = 0; return E_NOINTERFACE; }
    ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&n); } ULONG STDMETHODCALLTYPE Release() override { LONG r = InterlockedDecrement(&n); if (!r) delete this; return r; }
    int task(POINTL p) { int i = itemAt((p.x - g_mon.left) / g_k); return i >= 0 && g_it[i].t == B_TASK && g_it[i].i < (int)g_tasks.size() ? i : -1; }
    DWORD over(POINTL p, DWORD can) { // can: na co pozwala zrodlo
        Na na(barOf(h)); int i = task(p); const Task* t = i < 0 ? 0 : &g_tasks[g_it[i].i]; bool ok = t && files && dropCan(*t);
        if (i != g_dropAt) { g_dropAt = i; g_dropI = ok ? g_it[i].i : -1; g_hot = i; tipHide(); KillTimer(h, 9); g_dropW = t && t->w.size() == 1 ? t->w[0] : 0; if (g_dropW) SetTimer(h, 9, 700, 0); barDraw(); if (ok) tipShow(); }
        return !ok ? DROPEFFECT_NONE : can & DROPEFFECT_LINK ? DROPEFFECT_LINK : can & DROPEFFECT_COPY ? DROPEFFECT_COPY : DROPEFFECT_NONE;
    }
    void end() { Na na(barOf(h)); KillTimer(h, 9); g_dropW = 0; g_dropAt = g_dropI = g_hot = -1; tipHide(); barDraw(); }
    HRESULT STDMETHODCALLTYPE DragEnter(IDataObject* d, DWORD, POINTL p, DWORD* e) override { FORMATETC f = { CF_HDROP, 0, DVASPECT_CONTENT, -1, TYMED_HGLOBAL }; files = d && d->QueryGetData(&f) == S_OK; if (g_panel) panelClose(); g_dropAt = -1; *e = over(p, *e); POINT q = { p.x, p.y }; if (help) help->DragEnter(h, d, &q, *e); return S_OK; }
    HRESULT STDMETHODCALLTYPE DragOver(DWORD, POINTL p, DWORD* e) override { *e = over(p, *e); POINT q = { p.x, p.y }; if (help) help->DragOver(&q, *e); return S_OK; }
    HRESULT STDMETHODCALLTYPE DragLeave() override { if (help) help->DragLeave(); end(); return S_OK; }
    HRESULT STDMETHODCALLTYPE Drop(IDataObject* d, DWORD, POINTL p, DWORD* e) override {
        *e = over(p, *e); POINT q = { p.x, p.y }; if (help) help->Drop(d, &q, *e); Task t; { Na na(barOf(h)); int i = task(p); if (i >= 0) t = g_tasks[g_it[i].i]; } end(); if (*e != DROPEFFECT_NONE) dropOpen(t, dropFiles(d)); return S_OK; }
};
static void dropOn(HWND h) { if (!h) return; auto* d = new BarDrop(h); RegisterDragDrop(h, d); d->Release(); }
