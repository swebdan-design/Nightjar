# Plays it: every mode, all 24 pages, all 8 rooms, a bell, a take-off and landing. python tests/tour.py part [picture]
import sys, math; from emu import *
part = sys.argv[1]; d = DS(); d.tap('start', .3); S = []; bad = []
def ok(n, c, extra=''): print(('ok   ' if c else 'FAIL ') + n, extra); None if c else bad.append(n)
import re
H = open(HERE + '/../arm9/world.h').read(); nums = lambda s: [float(x) for x in re.findall(r'-?\d+\.?\d*', s)]
def table(name): t = H[H.index(name + '[') :]; t = t[t.index('= {') + 3 : t.index('}};') + 1] if '}};' in t else ''; return t
P = [m for m in re.findall(r'\{(-?[\d.]+)f, (-?[\d.]+)f, (-?[\d.]+)f, ([\d.]+)f, ([\d.]+)f, (-?\d+), (-?\d+), (\d), \{', table('pages'))]
B = [m for m in re.findall(r'\{([\d.]+)f, ([\d.]+)f, ([\d.]+)f, (\d), "', table('bells'))]
if part == 'drive':
    d.car(0, 391.2, 24); d.hold('a', 4); s = d.state(); ok('car goes', s['v'] > 25, s['v']); S.append(d.shot()); d.hold('a left r', 1); d.hold('b', 2.5); ok('car stops', d.state()['v'] < 6, d.state()['v']); d.hold('', .1)
    for i in range(8): d.go(8, i=i); d.car(i, 1090, 100 + i * 60); d.hold('a', 1.2); v = d.state()['v']; d.hold('a x', .15); d.hold('a', .5); t = d.state(); ok('car %d and its trick' % i, v > 5, t); S.append(d.shot()); d.hold('', .1)
if part == 'air':
    for i in (0, 3, 9): d.plane(i, 1090, 0, 120, 0); d.hold('a up', 9); s = d.state(); ok('plane %d takes off from the runway' % i, not s['land'] and s['y'] > 4, s); S.append(d.shot())
    d.plane(0, 1000, 0, 194, 0); d.hold('a up', 5); ok('no take-off from grass', d.state()['land'], d.state()['v']); d.hold('', .1)
    d.plane(0, 1090, 25, 200, 0); d.hold('b down', 3); d.hold('b', 2); ok('lands on the field', d.state()['land'], d.state()); d.plane(4, 388, 40, 20, 0); d.hold('b down', 9); s = d.state(); ok('lands in the street', s['land'], s); d.hold('', .1); d.tap('y', 1); ok('gets out', d.state()['mode'] == 'foot'); S.append(d.shot())
    d.plane(0, 200, 150, 200, 0); d.hold('a l', 2); S.append(d.shot()); d.tap('y', .5); d.tap('a', 1); s = d.state(); ok('bails out and glides', s['state'] == 'glide', s); S.append(d.shot())
if part == 'boat':
    for i in range(5): d.boat(i, 200, 430, 1.571); d.hold('a', 5); s = d.state(); ok('boat %d moves' % i, s['x'] > 208 and s['mode'] == 'boat', s); d.hold('x', .2); d.hold('', .3); S.append(d.shot())
    d.boat(1, 340, 440, 1.571); d.tap('y', .5); s = d.state(); ok('steps ashore at the dock', s['mode'] == 'foot' and s['y'] > -3.2, s); d.tap('y', .6); s = d.state(); ok('goes back aboard', s['mode'] == 'boat', s); S.append(d.shot())
if part == 'foot':
    for i, b in enumerate(B[:2]): d.foot(float(b[0]), float(b[1]), float(b[2]) - 4, 0); d.run(.3); S.append(d.shot()); d.tap('y', .7); ok('bell %d rings' % i, d.state()['bells'] == i + 1, d.state()); S.append(d.shot())
    d.foot(205, .2, 152, .7); d.run(.6); S.append(d.shot()); d.tap('r', 2.5); s = d.state(); ok('line takes him up', s['y'] > 5, s); S.append(d.shot()); d.tap('a', .3); d.tap('a', .6); S.append(d.shot())
    d.go(8, i=3); d.run(.5); d.foot(391, .2, 200, 0); d.tap('y', .5); d.run(1); s = d.state(); ok('calls a car', s['park'], s); S.append(d.shot())
if part[:5] == 'pages':
    n = int(part[5:]); d.go(7, i=0)
    for i in range(n * 8, n * 8 + 8):
        x, y, z, size, rng, pl, room, fix = [float(v) for v in P[i]]; was = d.state()['pages']; got = 0
        for a in [k * math.pi / 4 for k in range(8)]:
            r = 5 if rng < 30 else 12
            if room >= 0: d.room(int(room), x - math.sin(a) * r, z - math.cos(a) * r, a)
            elif y < 0 or fix or rng > 30: d.boat(1, x - math.sin(a) * r, z - math.cos(a) * r, a)
            else: d.foot(x - math.sin(a) * 3, y + .3, z - math.cos(a) * 3, a)
            d.run(.35); q = d.shot(); d.tap('r' if d.state()['mode'] == 'boat' else 'x', .9)
            if d.state()['pages'] > was: got = 1; S.append(q); break
            d.run(.5)
        ok('page %d' % i, got, d.state()); d.go(9, i=1); d.run(.3); S.append(d.shot()); d.go(9, i=0)
if len(sys.argv) > 2 and S: sheet(S, sys.argv[2], 5)
print(part, 'FAILED ' + ', '.join(bad) if bad else 'all good')
