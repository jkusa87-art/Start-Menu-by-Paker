# Panele instalatora i animacja w stylu rodziny: 4 klatki, podswietlenie przesuwa sie po pozycjach menu.
import subprocess, re, os
os.chdir(os.path.dirname(os.path.abspath(__file__)) + '/..')
src = re.sub(r'</?svg[^>]*>', '', open('art/icon.svg').read())
def frame(f):
    s = src.replace('y="52" width="72" height="16" rx="8" fill="#f2711c"', 'y="52" width="72" height="16" rx="8" fill="#ffc987"')
    y = (52, 80, 108, 142)[f]; return re.sub(r'(y="%d" width="72" height="16" rx="8" fill=")#\w+' % y, r'\g<1>#f2711c', s)
def png(svg, out, w, h):
    open('/tmp/p.svg', 'w').write(svg); subprocess.check_call(['rsvg-convert', '-w', str(w), '-h', str(h), '/tmp/p.svg', '-o', out])
def bmp(svg, out, w, h):
    png(svg, '/tmp/p.png', w, h); subprocess.check_call(['convert', '/tmp/p.png', '-background', 'white', '-alpha', 'remove', '-type', 'TrueColor', 'BMP3:' + out])
H = '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 %d %d">'
for f in range(4):
    bmp(H % (328, 628) + f'''<defs><linearGradient id="bg" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#1a78ea"/><stop offset="1" stop-color="#082a86"/></linearGradient></defs>
<rect width="328" height="628" fill="url(#bg)"/><g transform="translate(46,86) scale(.92)">{frame(f)}</g>
<g fill="#fff" text-anchor="middle" font-family="DejaVu Sans"><text x="164" y="402" font-size="32" font-weight="bold">Start Menu</text><text x="164" y="443" font-size="25">by Paker</text><rect x="124" y="478" width="81" height="2"/><text x="164" y="522" font-size="20">everything opens</text><text x="164" y="549" font-size="20">the classic way</text></g></svg>''', f'installer/welcome-{f+1}.bmp', 328, 628)
    png(H % (256, 256) + frame(f) + '</svg>', f'/tmp/a{f}.png', 384, 384)
subprocess.check_call(['cp', 'installer/welcome-1.bmp', 'installer/welcome.bmp'])
bmp(H % (300, 114) + f'<rect width="300" height="114" fill="#fff"/><g transform="translate(194,10) scale(.37)">{src}</g></svg>', 'installer/header.bmp', 300, 114)
from PIL import Image
a = [Image.open(f'/tmp/a{i}.png').convert('RGBA') for i in (0, 1, 2, 3, 2, 1)]
a[0].save('art/start-menu.png'); a[0].save('art/start-menu-anim.webp', save_all=True, append_images=a[1:], duration=250, loop=0, lossless=True, disposal=2)
