#!/usr/bin/env python3
"""Rysuje 5 klatek ikony (art/ikona-1..5.webp, 512x512, przezroczyste tlo). Uzycie: ikona.py <ikona z ramieniem .webp>. Wymaga Pillow, scipy i Chrome (playwright)."""
import base64, io, sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageFilter
from scipy import ndimage
from playwright.sync_api import sync_playwright
R = Path(__file__).resolve().parents[1]
a = np.array(Image.open(sys.argv[1]).convert('RGBA').resize((512, 512))).astype(int); c = a[365:500, 340:470]
r, g, b = c[..., 0], c[..., 1], c[..., 2]; m = (r - b > 45) & (r > 70); lb, n = ndimage.label(m); big = lb == 1 + np.argmax(ndimage.sum(m, lb, range(1, n + 1))); big = ndimage.binary_fill_holes(ndimage.binary_closing(big, iterations=2))
arm = Image.fromarray(np.dstack([c[..., :3], big * 255]).astype('uint8')); arm = arm.resize((arm.width * 3, arm.height * 3), Image.LANCZOS); al = arm.getchannel('A').filter(ImageFilter.GaussianBlur(2)); arm.putalpha(al); arm = arm.crop(arm.getbbox()); f = io.BytesIO(); arm.save(f, 'PNG'); ARM = base64.b64encode(f.getvalue()).decode(); AR = arm.width / arm.height
T = [('#ff9a3d', '#e2600a'), ('#5fb4ff', '#1f63d0'), ('#ff7fae', '#c22a6b'), ('#5fe0c9', '#0f8f86')]
def svg(up, glow):
    t = ''
    for i, (p, q) in enumerate(T):
        x, y = 138 + i * 50, 304 - up[i]; t += f'<g transform="translate({x} {y})"><ellipse cx="19" cy="{44 + up[i]}" rx="15" ry="3" fill="#24344f" opacity=".25"/><rect width="38" height="38" rx="11" fill="url(#t{i})"/><rect x="2" y="2" width="34" height="16" rx="9" fill="#fff" opacity=".28"/>' + ['<g fill="#fff"><rect x="9" y="9" width="8.500" height="8.500" rx="2.500"/><rect x="20.500" y="9" width="8.500" height="8.500" rx="2.500"/><rect x="9" y="20.500" width="8.500" height="8.500" rx="2.500"/><rect x="20.500" y="20.500" width="8.500" height="8.500" rx="2.500"/></g>', '<path d="M8 14.500a3 3 0 0 1 3-3h5l2.500 3H27a3 3 0 0 1 3 3V25a3 3 0 0 1-3 3H11a3 3 0 0 1-3-3z" fill="#fff"/>', '<path d="M15 27V12l12-2.500V24" fill="none" stroke="#fff" stroke-width="3"/><circle cx="12.500" cy="27" r="3.800" fill="#fff"/><circle cx="24.500" cy="24.500" r="3.800" fill="#fff"/>', '<circle cx="19" cy="19" r="10" fill="none" stroke="#fff" stroke-width="3"/><path d="M19 13v6l4 3" fill="none" stroke="#fff" stroke-width="3" stroke-linecap="round"/>'][i] + '</g>'
    return f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 512 512"><defs>{''.join(f'<linearGradient id="t{i}" x2="0" y2="1"><stop stop-color="{p}"/><stop offset="1" stop-color="{q}"/></linearGradient>' for i, (p, q) in enumerate(T))}
<linearGradient id="fr" x2=".3" y2="1"><stop stop-color="#fdfefe"/><stop offset=".45" stop-color="#c4ccd6"/><stop offset=".55" stop-color="#eef2f6"/><stop offset="1" stop-color="#8f9aa8"/></linearGradient><linearGradient id="st" x2="1"><stop stop-color="#8b96a4"/><stop offset=".5" stop-color="#f4f7fa"/><stop offset="1" stop-color="#8b96a4"/></linearGradient><linearGradient id="sk" x2="0" y2="1"><stop stop-color="#7cc0f2"/><stop offset="1" stop-color="#ffe3c2"/></linearGradient><clipPath id="s"><rect x="56" y="70" width="400" height="290" rx="20"/></clipPath><filter id="g"><feGaussianBlur stdDeviation="5"/></filter></defs>
<path d="M216 384h80l14 60H202z" fill="url(#st)"/><rect x="146" y="438" width="220" height="24" rx="12" fill="url(#st)" stroke="#7d8896" stroke-width="2"/><rect x="34" y="48" width="444" height="340" rx="36" fill="#43d3ff" opacity="{glow}" filter="url(#g)"/><rect x="34" y="48" width="444" height="340" rx="36" fill="url(#fr)" stroke="#77828f" stroke-width="2.500"/><rect x="50" y="64" width="412" height="302" rx="25" fill="#5c6877"/>
<g clip-path="url(#s)"><rect x="56" y="70" width="400" height="290" fill="url(#sk)"/><circle cx="352" cy="140" r="54" fill="#fff6dc" opacity=".35"/><circle cx="352" cy="140" r="32" fill="#fff8e4"/><path d="M40 300 150 160l62 70 46-44 90 96 60-46 80 74v60H40z" fill="#9cbbdc"/><path d="M150 160l40 45-20-5-14 16-14-20-22 6z" fill="#fff"/><path d="M40 320c80-60 150-50 230-20s150-30 210-10v90H40z" fill="#5f86b5"/><path d="M56 70h170L120 360H56z" fill="#fff" opacity=".10"/></g>
<rect x="78" y="292" width="356" height="62" rx="24" fill="#f7faff" opacity=".93" stroke="#fff" stroke-width="2.500"/><g fill="url(#t0)"><rect x="92" y="308" width="14" height="14" rx="4"/><rect x="109" y="308" width="14" height="14" rx="4"/><rect x="92" y="325" width="14" height="14" rx="4"/></g><rect x="109" y="325" width="14" height="14" rx="4" fill="#28344a"/>{t}
<image href="data:image/png;base64,{ARM}" x="330" y="296" width="{int(158 * AR)}" height="158"/></svg>'''
UP = [((0, 0, 0, 0), .35), ((26, 8, 0, 0), .5), ((8, 26, 8, 0), .65), ((0, 8, 26, 8), .8), ((0, 0, 8, 26), .55)]
with sync_playwright() as p:
    b = p.chromium.launch(executable_path='/usr/bin/google-chrome', args=['--no-sandbox']); g = b.new_page(viewport={'width': 512, 'height': 512}, device_scale_factor=2)
    for i, (u, gl) in enumerate(UP, 1):
        g.set_content('<body style="margin:0;background:transparent">' + svg(u, gl)); s = g.screenshot(omit_background=True); Image.open(io.BytesIO(s)).convert('RGBA').resize((512, 512), Image.LANCZOS).save(R / f'art/ikona-{i}.webp', quality=95, method=6)
