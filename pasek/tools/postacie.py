#!/usr/bin/env python3
"""Sklada src/postacie.png z poz Wrozki i Pakera z gier Paker (jkusa87-art.github.io/gry/img). Uzycie: tools/postacie.py FOLDER"""
import os, sys
from PIL import Image, ImageFilter
W, H, B = 136, 120, 3  # pole jednej pozy i brzeg na jasna obwodke
P = [['paker-idle', 'paker-jump', 'paker-punch', 'paker-run'], ['wiedzma-joy', 'wiedzma-jump', 'wiedzma-cast', 'wiedzma-fly']]
out = Image.new('RGBA', (W * 4, H * 2))
for r, row in enumerate(P):
    for c, n in enumerate(row):
        a = Image.open(os.path.join(sys.argv[1], f'av-{n}.png')).convert('RGBA'); h = H - 2 * B; a = a.resize((round(a.width * h / a.height), h), Image.LANCZOS)
        t = Image.new('RGBA', (W, H)); t.paste(a, ((W - a.width) // 2, B)); m = t.getchannel('A').point(lambda v: 255 if v > 200 else 0).filter(ImageFilter.MinFilter(5)).filter(ImageFilter.MaxFilter(9)).filter(ImageFilter.GaussianBlur(.8)).point(lambda v: int(v * .8))
        o = Image.new('RGBA', (W, H), (255, 250, 242, 0)); o.putalpha(m); out.paste(Image.alpha_composite(o, t), (c * W, r * H))
out.save(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../src/postacie.png'), optimize=True)
