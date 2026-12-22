#!/usr/bin/env python3
"""Generuje src/i18n.inc z tools/teksty.txt i sprawdza, czy zaden tekst programu nie zostal bez tlumaczenia."""
import os, re, sys
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
ORDER = 'de fr es it pt nl cs sk uk ru tr zh'.split()
T = {l.split('=', 1)[0]: l.rstrip('\n').split('=', 1)[1].split('|') for l in open('tools/teksty.txt', encoding='utf-8') if '=' in l}
bad = [k for k in ORDER if len(T[k]) != len(T['en']) or not all(x.strip() for x in T[k])]
if bad: sys.exit(f"Zla liczba tekstow: {[(k, len(T[k]), len(T['en'])) for k in bad]}")
s = open('src/main.cpp', encoding='utf-8').read(); q = r'L"((?:[^"\\]|\\.)*)"'
used = {m[2] for m in re.finditer(r'T\(' + q + r',\s*' + q + r'\)', s)}
for a, b in (('PLACES[] = {', '// ---------- rysowanie'), ('opts() {', 'struct Ctl')):
    i = s.index(a); used |= {m[2] for m in re.finditer(r'\{ ' + q + r',\s*' + q, s[i:s.index(b, i)])}
miss = used - set(T['en'])
if miss: sys.exit(f'Brak tlumaczen: {miss}')
print(f"{len(T['en'])} tekstow x {len(ORDER) + 2} jezykow", file=sys.stderr)
print('// Plik generowany: tools/teksty.py')
for i, e in enumerate(T['en']): print('{ L"%s", { %s } },' % (e, ', '.join('L"%s"' % T[k][i] for k in ORDER)))
