# Runs the test build in the DeSmuME emulator with no window. pip install py-desmume pillow
import os, re, sys
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy'); os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask
HERE = os.path.dirname(os.path.abspath(__file__))
ADDR = int(re.search(r'\.bss\.dbg\s+(0x[0-9a-f]+)', open(HERE + '/../build/arm9.map').read()).group(1), 16)
KEYS = dict(a='A', b='B', x='X', y='Y', l='L', r='R', up='UP', down='DOWN', left='LEFT', right='RIGHT', start='START', select='SELECT')
class DS:
    def __init__(s, rom=HERE + '/../nightjar-curfew-test.nds'): s.e = DeSmuME(); s.e.set_savetype(0); s.e.open(rom); s.held = []; s.run(1.2)
    def d(s, i): return s.e.memory.signed.read_long(ADDR + i * 4)
    def poke(s, i, v): s.e.memory.write_long(ADDR + i * 4, v)
    def run(s, sec, each=None):
        for i in range(max(1, int(sec * 60))):
            s.e.cycle(False)
            if each and i % 2 == 0: each(s)
    def hold(s, keys, sec, each=None):
        for k in s.held: s.e.input.keypad_rm_key(keymask(getattr(Keys, 'KEY_' + KEYS[k])))
        s.held = keys.split(); [s.e.input.keypad_add_key(keymask(getattr(Keys, 'KEY_' + KEYS[k]))) for k in s.held]; s.run(sec, each)
    def tap(s, k, sec=.1): s.hold(k, .1); s.hold('', sec)
    def touch(s, x, y): s.e.input.touch_set_pos(x, y); s.run(.12); s.e.input.touch_release(); s.run(.12)
    def go(s, k, x=0, y=0, z=0, yaw=0, i=0):
        for n, v in enumerate((x * 10, y * 10, z * 10, yaw * 1000, i)): s.poke(41 + n, int(v))
        s.poke(40, k); s.run(.12)
    def car(s, i, x, z, yaw=0): s.go(1, x, 0, z, yaw, i)
    def foot(s, x, y, z, yaw=0): s.go(2, x, y, z, yaw)
    def plane(s, i, x, y, z, yaw=0): s.go(3, x, y, z, yaw, i)
    def boat(s, i, x, z, yaw=0): s.go(4, x, -4, z, yaw, i)
    def room(s, i, x, z, yaw=0): s.go(5, x, .05, z, yaw, i)
    def shot(s): return s.e.screenshot()
    def state(s): return dict(mode='foot car plane boat'.split()[s.d(10)], state='walk air glide reel'.split()[s.d(11)], x=s.d(12) / 10, y=s.d(13) / 10, z=s.d(14) / 10, v=s.d(15) / 10, room=s.d(16), pages=bin(s.d(17)).count('1'), bells=s.d(18), yaw=s.d(19) / 1000, aim=s.d(20), land=s.d(21), hp=s.d(24), life=s.d(25), park=s.d(29))
    def cost(s): return dict(d=s.d(0), step=s.d(1), scene=s.d(2), hud=s.d(3), quads=s.d(4), polys=s.d(5), verts=s.d(6), detail=s.d(8), sort=s.d(50), moving=s.d(51) - s.d(50), cards=s.d(52) - s.d(51), city=s.d(53) - s.d(52), tried=s.d(54), groups=s.d(55), me=s.d(56), shots=s.d(57) - s.d(56), town=s.d(58) - s.d(57), slow=s.d(31), frames=s.d(7))
def sheet(shots, path, cols=4):
    from PIL import Image
    w, h = shots[0].size; im = Image.new('RGB', (cols * (w + 6), -(-len(shots) // cols) * (h + 6)), (90, 0, 0)); [im.paste(q, ((i % cols) * (w + 6), i // cols * (h + 6))) for i, q in enumerate(shots)]; im.save(path)
