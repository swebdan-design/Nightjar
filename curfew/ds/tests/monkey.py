# Leans on the buttons at random and watches for a stall, a fall through the world or a freeze. python tests/monkey.py seed [picture]
import sys, random, math; from emu import *
r = random.Random(int(sys.argv[1])); d = DS(); d.tap('start', .3); k = int(sys.argv[1]) % 4; S = []; bad = 0; f0 = d.d(7); fr0 = 0; slow0 = d.d(31); t = 0
if k == 1: d.plane(r.randrange(12), 1090, 0, 120)
if k == 2: d.boat(r.randrange(5), 200, 430, 1.57)
if k == 3: d.foot(205, .2, 152, .7)
for i in range(60):
    was = d.d(7); keys = r.choice(['a', 'a', 'a up', 'a left', 'a right', 'up', 'a l', 'b down', 'a r left']); d.hold(keys, .5); t += .5; d.hold('', .05); t += .05
    if r.random() < .3: d.tap(r.choice(['x', 'y', 'r', 'a', 'select']), .1); t += .2
    if r.random() < .08: d.touch(r.randrange(256), r.randrange(17, 192)); t += .24
    if d.d(16) == -1 and r.random() < .02: d.tap('start', .3); d.tap('start', .1); t += .6
    s = d.state()
    if d.d(7) == was or not (-3000 < s['x'] < 1700 and -700 < s['z'] < 1500 and -6 < s['y'] < 420): bad += 1; print('odd', i, keys, s)
    if i % 12 == 5: S.append(d.shot())
n = d.d(7) - f0; print('seed', sys.argv[1], 'bad', bad, 'frames a second %.1f' % (n / t), 'late frames %d%%' % (100 * (d.d(31) - slow0) / n), 'detail', d.d(8), d.state()); 
if len(sys.argv) > 2: sheet(S, sys.argv[2], 5)
