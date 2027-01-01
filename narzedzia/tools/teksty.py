#!/usr/bin/env python3
"""Generuje narzedzia/src/i18n.inc i pilnuje, zeby kazdy tekst mial 14 tlumaczen. Teksty wspolne bierze z paska."""
import os, re, sys
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
def czytaj(p): return [l.rstrip('\n').split('|') for l in open(p, encoding='utf-8') if l.strip() and l[0] != '#']
R = czytaj('tools/teksty.txt'); moje = {r[0] for r in R}; used = set()
for f in ('main.cpp', 'test.h'): used |= set(re.findall(r'\bT\(L"((?:[^"\\]|\\.)*)"\)', open('src/' + f, encoding='utf-8').read()))
R += [r for r in czytaj('../pasek/tools/teksty.txt') if r[0].lstrip('\ufeff') in used - moje]
bad = [r[0] for r in R if len(r) != 14 or not all(x.strip() for x in r)]
if bad: sys.exit(f'Zla liczba tlumaczen: {bad}')
brak = used - {r[0].lstrip('\ufeff') for r in R}
if brak: sys.exit('Brak tlumaczen: ' + '; '.join(sorted(brak)))
if moje - used: print('Nieuzywane: ' + '; '.join(sorted(moje - used)), file=sys.stderr)
print(f'{len(R)} tekstow x 14 jezykow', file=sys.stderr); print('// Plik generowany: tools/teksty.py')
for r in R: print('{ %s },' % ', '.join('L"%s"' % x.lstrip('\ufeff') for x in r))
