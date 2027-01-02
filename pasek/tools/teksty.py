#!/usr/bin/env python3
"""Generuje src/i18n.inc z tools/teksty.txt i pilnuje, zeby kazdy tekst programu mial 14 tlumaczen."""
import os, re, sys
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
R = [l.rstrip('\n').split('|') for l in open('tools/teksty.txt', encoding='utf-8') if l.strip() and l[0] != '#']
bad = [r[0] for r in R if len(r) != 14 or not all(x.strip() for x in r)]
if bad: sys.exit(f'Zla liczba tlumaczen: {bad}')
have = {r[0] for r in R}; used = set()
for f in ('main.cpp', 'sys.h', 'glosnik.h', 'alttab.h', 'upusc.h', 'schowek.h', 'ekrany.h', 'kolory.h', 'zestaw.h', 'base.h', 'test.h'): used |= set(re.findall(r'\bT\(L"((?:[^"\\]|\\.)*)"\)', open('src/' + f, encoding='utf-8').read()))
if used - have: sys.exit('Brak tlumaczen: ' + '; '.join(sorted(used - have)))
if have - used: print('Nieuzywane: ' + '; '.join(sorted(have - used)), file=sys.stderr)
print(f'{len(R)} tekstow x 14 jezykow', file=sys.stderr); print('// Plik generowany: tools/teksty.py')
for r in R: print('{ %s },' % ', '.join('L"%s"' % x for x in r))
