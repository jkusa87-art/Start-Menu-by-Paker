// Wybor glosnika Windows; wspolne dla paska i narzedzi (wymaga vcall, rel i propStr).
#pragma once
struct MixOut { ws id, name; bool def = false; bool operator==(const MixOut& o) const { return id == o.id && name == o.name && def == o.def; } };
static ws outDef(IMMDeviceEnumerator* en, ERole r = eConsole) { ws s; IMMDevice* d = 0; LPWSTR w = 0; if (SUCCEEDED(en->GetDefaultAudioEndpoint(eRender, r, &d)) && d && SUCCEEDED(d->GetId(&w))) s = w; CoTaskMemFree(w); if (d) d->Release(); return s; }
static void outSet(IMMDeviceEnumerator* en, const ws& id) { // to samo wywolanie, z ktorego korzystaja ustawienia dzwieku Windows; nie jest opisane w dokumentacji
    static const CLSID C = { 0x870af99c, 0x171d, 0x4f9e, { 0xaf, 0x0d, 0xe6, 0x3d, 0xf4, 0x0c, 0x2b, 0xc9 } }; static const IID I = { 0xf8679f50, 0x850a, 0x41cf, { 0x9c, 0x72, 0x43, 0x0f, 0x29, 0x02, 0x90, 0xc8 } };
    bool calls = outDef(en) == outDef(en, eCommunications); // osobne urzadzenie do rozmow zostaje bez zmian
    void* p = 0; if (FAILED(CoCreateInstance(C, 0, CLSCTX_ALL, I, &p)) || !p) return;
    typedef HRESULT(STDMETHODCALLTYPE FnD)(void*, PCWSTR, ERole); for (ERole r : { eConsole, eMultimedia, eCommunications }) if (r != eCommunications || calls) vcall<FnD>(p, 13, id.c_str(), r); rel(p);
}
static std::vector<MixOut> outList(IMMDeviceEnumerator* en, const ws& def) { // podlaczone glosniki i sluchawki
    std::vector<MixOut> v; IMMDeviceCollection* dc = 0; UINT k = 0; static const PROPERTYKEY NAME = { { 0xa45c254e, 0xdf1c, 0x4efd, { 0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0 } }, 14 };
    if (SUCCEEDED(en->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &dc)) && SUCCEEDED(dc->GetCount(&k))) for (UINT i = 0; i < k; i++) { MixOut o; IPropertyStore* s = 0; IMMDevice* d = 0; LPWSTR w = 0; if (SUCCEEDED(dc->Item(i, &d)) && SUCCEEDED(d->GetId(&w))) { o.id = w; o.def = o.id == def; if (SUCCEEDED(d->OpenPropertyStore(STGM_READ, &s))) { o.name = propStr(s, NAME); s->Release(); } if (!o.name.empty()) v.push_back(o); } CoTaskMemFree(w); if (d) d->Release(); }
    if (dc) dc->Release();
    return v;
}
