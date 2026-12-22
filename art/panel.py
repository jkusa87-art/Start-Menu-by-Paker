# Panele instalatora i animacja w stylu rodziny: 4 klatki, ikona lekko sie unosi.
import subprocess, re, os
os.chdir(os.path.dirname(os.path.abspath(__file__)) + '/..')
import base64
data = base64.b64encode(open('art/icon.png', 'rb').read()).decode()
def frame(f): # ikona wlasciciela bez retuszu, tylko lekko sie unosi
    return f'<image x="0" y="{(0, -4, -8, -4)[f] + 4}" width="256" height="256" href="data:image/png;base64,{data}"/>'
src = f'<image width="256" height="256" href="data:image/png;base64,{data}"/>'
def png(svg, out, w, h):
    open('/tmp/p.svg', 'w').write(svg); subprocess.check_call(['rsvg-convert', '-w', str(w), '-h', str(h), '/tmp/p.svg', '-o', out])
def bmp(svg, out, w, h):
    png(svg, '/tmp/p.png', w, h); subprocess.check_call(['convert', '/tmp/p.png', '-background', 'white', '-alpha', 'remove', '-type', 'TrueColor', 'BMP3:' + out])
H = '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 %d %d">'
for f in range(4):
    bmp(H % (328, 628) + f'''<defs><linearGradient id="bg" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#1a78ea"/><stop offset="1" stop-color="#082a86"/></linearGradient></defs>
<rect width="328" height="628" fill="url(#bg)"/><g transform="translate(46,86) scale(.92)">{frame(f)}</g>
<g fill="#fff" text-anchor="middle" font-family="DejaVu Sans"><text x="164" y="402" font-size="32" font-weight="bold">Start Menu</text><text x="164" y="443" font-size="25">by Paker</text><rect x="124" y="478" width="81" height="2"/><text x="164" y="522" font-size="20">everything opens</text><text x="164" y="549" font-size="20">the classic way</text></g></svg>''', f'installer/welcome-{f+1}.bmp', 328, 628)
    png(H % (256, 264) + frame(f) + '</svg>', f'/tmp/b{f}.png', 384, 396); subprocess.check_call(['convert', f'/tmp/b{f}.png', '-resize', '372x384', '-background', 'none', '-gravity', 'center', '-extent', '384x384', f'/tmp/a{f}.png'])
subprocess.check_call(['cp', 'installer/welcome-1.bmp', 'installer/welcome.bmp'])
bmp(H % (300, 114) + f'<rect width="300" height="114" fill="#fff"/><g transform="translate(194,10) scale(.37)">{src}</g></svg>', 'installer/header.bmp', 300, 114)
from PIL import Image
ico = Image.open('art/icon.png').convert('RGBA'); sizes = (16, 20, 24, 32, 40, 48, 64, 128, 256); fr = [ico.resize((z, z), Image.LANCZOS) for z in sizes]
for out in ('src/app.ico', 'installer/icon.ico'): fr[-1].save(out, format='ICO', sizes=[(z, z) for z in sizes], append_images=fr[:-1])
a = [Image.open(f'/tmp/a{i}.png').convert('RGBA') for i in (0, 1, 2, 3, 2, 1)]
ico.resize((384, 384), Image.LANCZOS).save('art/start-menu.png'); a[0].save('art/start-menu-anim.webp', save_all=True, append_images=a[1:], duration=250, loop=0, lossless=True, disposal=2)
