// Motywy i kolory wspolne dla Menu Start i Paska Zadan. Dolaczac po gdiplus.h.
#pragma once
#include <cmath>
#include <vector>
struct Skin { COLORREF d1, d2, l1, l2, ad, al; int hero; }; // motyw: tlo ciemne (dwa kolory przejscia), jasne, kolor wyrozniony w ciemnym i jasnym, postac
enum { SK_CLASSIC, SK_FAIRY, SK_PAKER, SK_OCEAN, SK_FOREST, SK_SUNSET, NSKIN };
static const Skin SKIN[NSKIN] = {
    { RGB(20, 27, 42), RGB(11, 16, 27), RGB(255, 255, 255), RGB(246, 247, 250), RGB(249, 115, 22), RGB(249, 115, 22), 0 }, // wspolna paleta: STANDARD.md na pakersoft.com
    { RGB(50, 26, 78), RGB(28, 22, 62), RGB(247, 238, 255), RGB(255, 243, 226), RGB(244, 180, 58), RGB(132, 56, 184), 1 },
    { RGB(40, 40, 43), RGB(24, 24, 26), RGB(243, 242, 240), RGB(229, 228, 226), RGB(247, 128, 24), RGB(190, 76, 8), 2 },
    { RGB(8, 50, 78), RGB(6, 34, 62), RGB(228, 244, 252), RGB(222, 238, 250), RGB(64, 200, 226), RGB(0, 104, 146), 0 },
    { RGB(20, 52, 38), RGB(14, 36, 32), RGB(236, 247, 235), RGB(226, 240, 230), RGB(134, 212, 100), RGB(36, 116, 48), 0 },
    { RGB(82, 28, 56), RGB(42, 24, 66), RGB(255, 238, 226), RGB(252, 230, 240), RGB(255, 136, 98), RGB(190, 54, 66), 0 } };
static const COLORREF ACC[] = { RGB(249, 115, 22), RGB(37, 99, 201), RGB(192, 42, 107), RGB(15, 124, 128), RGB(106, 75, 196) };
// delikatny wzor motywu w prostokacie x, y, w, h; W: szerokosc calego paska albo okna, zeby wzor byl wspolny; przyciecie ustawia wywolujacy
static void motywWzor(Gdiplus::Graphics& g, int skin, bool dark, double x, double y, double w, double h, double W, bool top) {
    using namespace Gdiplus; if (skin <= SK_CLASSIC || skin >= NSKIN || w <= 0) return;
    auto pas = [&](double X, double Y, double w2, double h2, Color c) { SolidBrush b(c); g.FillRectangle(&b, RectF((REAL)X, (REAL)Y, (REAL)w2, (REAL)h2)); };
    COLORREF a = dark ? SKIN[skin].ad : SKIN[skin].al; auto col = [&](int al) { return Color(al, GetRValue(a), GetGValue(a), GetBValue(a)); }; auto rnd = [](int i, int k) { unsigned v = (unsigned)(i * 7919 + k * 104729 + 13); v ^= v << 13; v ^= v >> 17; v ^= v << 5; return (v % 1000) / 1000.; };
    if (skin == SK_FAIRY) for (int i = (int)(x / 26) - 1; i * 26 < x + w + 26; i++) { // gwiazdki
        double s = 1.6 + 3.4 * rnd(i, 1), X = i * 26 + 20 * rnd(i, 2), Y = y + 4 + (h - 8) * rnd(i, 3), e = s * .24; PointF p[8]; for (int k = 0; k < 8; k++) { double z = k & 1 ? e * 1.42 : s, f = k * .7853981634; p[k] = PointF((REAL)(X + z * cos(f)), (REAL)(Y + z * sin(f))); } SolidBrush b(col((int)((dark ? 50 : 40) + 65 * rnd(i, 4)))); g.FillPolygon(&b, p, 8); }
    if (skin == SK_PAKER) { SolidBrush b(dark ? Color(13, 255, 255, 255) : Color(13, 0, 0, 0)); for (double X = floor((x - h) / 28) * 28; X < x + w; X += 28) { PointF p[] = { PointF((REAL)X, (REAL)(y + h)), PointF((REAL)(X + h), (REAL)y), PointF((REAL)(X + h + 14), (REAL)y), PointF((REAL)(X + 14), (REAL)(y + h)) }; g.FillPolygon(&b, p, 4); } pas(x, top ? y + h - 2 : y, w, 2, col(190)); } // ukosne pasy i krawedz jak na sztandze
    if (skin == SK_OCEAN) for (int n = 0; n < 2; n++) { GraphicsPath p; std::vector<PointF> v; for (double X = x; X < x + w + 4; X += 4) v.push_back(PointF((REAL)X, (REAL)(y + h * (n ? .72 : .54) + 4 * sin(X / (n ? 23. : 34.) + n * 2)))); if (v.size() < 2) break; p.AddCurve(v.data(), (INT)v.size()); p.AddLine(v.back(), PointF(v.back().X, (REAL)(y + h))); p.AddLine(PointF(v.back().X, (REAL)(y + h)), PointF((REAL)x, (REAL)(y + h))); p.CloseFigure(); SolidBrush b(col(dark ? 30 : 24)); g.FillPath(&b, &p); } // fale
    if (skin == SK_FOREST) for (int i = (int)(x / 17) - 1; i * 17 < x + w + 17; i++) { double t = h * (.3 + .4 * rnd(i, 1)), X = i * 17 + 8 * rnd(i, 2), Y = y + h; SolidBrush b(col(dark ? 34 : 28)); PointF p[] = { PointF((REAL)X, (REAL)(Y - t)), PointF((REAL)(X + t * .2), (REAL)(Y - t * .55)), PointF((REAL)(X + t * .11), (REAL)(Y - t * .55)), PointF((REAL)(X + t * .32), (REAL)Y), PointF((REAL)(X - t * .32), (REAL)Y), PointF((REAL)(X - t * .11), (REAL)(Y - t * .55)), PointF((REAL)(X - t * .2), (REAL)(Y - t * .55)) }; g.FillPolygon(&b, p, 7); } // swierki
    if (skin == SK_SUNSET) { for (int n = 0; n < 3; n++) { double R = h * (.75 + n * .75); SolidBrush b(col(dark ? 26 : 20)); g.FillEllipse(&b, RectF((REAL)(W * .5 - R * 1.6), (REAL)(y + h - R), (REAL)(R * 3.2), (REAL)(2 * R))); } for (int n = 0; n < 4; n++) pas(x, y + h * (.56 + n * .12), w, 1 + n * .4, col(dark ? 34 : 30)); } // slonce nad woda
}
